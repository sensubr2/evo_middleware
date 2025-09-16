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
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_fil.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "xtvfsapi.h" /* for EMAXPATH */
#include "meta_def.h"
#include "meta_def_nds.h" /* for error statuses - only for Fusion */
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_fil.h"		/* platform-independent include file for this module */
#include "meta_buf.h"
#include "meta_fs.h"

/******************** TYPE DEFINITIONS ****************************************/

/*
  Define the type used to save the directory used for a Context.
 */
typedef char				DIRECTORY_PATH[EMAXPATH];

typedef struct _FILES_MASTER_CONTEXT
{
	META_CONTEXT		masterConHandle;
	DIRECTORY_PATH		dirPath;		/* Context's files directory */
	FILE_HANDLE			fileWriteHandles[META_NUM_CONTEXT_FILES];
} FILES_MASTER_CONTEXT;

typedef struct _FILES_PLAY_CONTEXT
{
META_CONTEXT		playConHandle;
FILE_HANDLE	    	fileReadHandles[META_NUM_CONTEXT_FILES];
} FILES_PLAY_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS createDir (META_FILE_DIR			directoryHandle);

static META_STATUS openFile	(DIRECTORY_PATH				fileSpec,
							 META_ACCESS_MODE			accessModes,
							 FILE_HANDLE			   *pFileHandle);

static META_STATUS closeFile	(DIRECTORY_PATH				fileSpec,
								 FILE_HANDLE			   *pFileHandle);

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

static META_STATUS backupRestoreFile(char*				fileDir,
								     unsigned int		fromFile,
								     unsigned int		toFile);

static META_STATUS getFilePlayHandleSpec	(META_CONTEXT				playConHandle,
											 unsigned int				contextFile,
											 FILE_HANDLE			  **ppFileReadHandle,
											 DIRECTORY_PATH				fileSpec);

static META_STATUS getFileMasterHandleSpec	(META_CONTEXT				masterConHandle,
											 unsigned int				contextFile,
											 FILE_HANDLE			  **ppFileWriteHandle,
											 DIRECTORY_PATH				fileSpec);

static META_STATUS getFileType	(unsigned int			contextFile,
								 FILE_HANDLE		  **ppFileHandle,
								 char				   *dirPath,
								 char				   *fileType);

static META_STATUS validateDir(char			*dirPath,
							   XBOOL	    *pIsDirectory);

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
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

static const XULONG				CopyBufferLength = 0x2000;

static FILES_MASTER_CONTEXT		FilesMasterCon[META_MAX_CONTEXTS];
static FILES_PLAY_CONTEXT		FilesPlayCon[META_MAX_CONTEXTS];

/*
  Define the name of the standard Metadata file, and the length of the type
  (including the separating dot).
*/
static const char			   *FileNamePrefix = "\\meta_man";
#define FILE_TYPE_LENGTH		4

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaFilesInit	(void)
{
	int		i;

	META_PRINT_1  (moduleDebug, "%s", helloString);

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
/*===========================================================================*/
META_STATUS MetaFilesCreateNew	(META_CONTEXT			masterConHandle,
								 META_FILE_DIR			directoryHandle)
{
	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;

	metaStatus = createDir (directoryHandle);

	if (metaStatus == META_SUCCESS)
	{
		/* Initialize the Context, returning failure if the Handle is not valid. */
		metaStatus = initMasterContext(masterConHandle, (char*)directoryHandle, &pMasterContext);
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_1  (moduleDebug, "MetaFilesCreateNew created %s",
				  	   (char*)directoryHandle);
	}
	else
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaFilesCreateNew failed for %s status %d", 
					   (char*)directoryHandle,
					   metaStatus);
	}
	return(metaStatus);
}
#endif

/*===========================================================================*/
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

	META_PRINT_1  (moduleDebug, "MetaFilesMasterOpenOld opened %s",
				  dirPath);
	return(META_SUCCESS);
}

/*===========================================================================*/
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
/*===========================================================================*/
META_STATUS MetaCreateFileWrite	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile)
{
	META_STATUS				metaStatus;
	FILE_HANDLE	     	   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	META_PRINT_2  (moduleDebug, "MetaCreateFileWrite (con=%#x, file=%u) ...",
				  masterConHandle,
				  contextFile);

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, &pFileWriteHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(openFile(fileSpec, META_ACCESS_MODE_CREATE, pFileWriteHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaOpenFileWrite	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile)
{
	META_STATUS				metaStatus;
	FILE_HANDLE	    	   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	META_PRINT_2  (moduleDebug, "MetaOpenFileWrite (con=%#x, file=%u) ...",
				  masterConHandle,
				  contextFile);

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, &pFileWriteHandle, fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(openFile(fileSpec, META_ACCESS_MODE_APPEND, pFileWriteHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaOpenFileRead	(META_CONTEXT			playConHandle,
								 unsigned int			contextFile)
{
	META_STATUS					metaStatus;
	FILE_HANDLE				   *pFileReadHandle;
	DIRECTORY_PATH				fileSpec;
	PLAY_CONTEXT_INFO		    playConInfo;
	MASTER_CONTEXT_INFO		    masterConInfo;

	META_PRINT_2  (moduleDebug, "MetaOpenFileRead (con=%#x, file=%u) ...",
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

#ifdef META_REUSE_WRITE_HANDLES
	if(masterConInfo.playConHandle == playConHandle)
	{
		FILE_HANDLE				   *pFileWriteHandle;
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
			META_PRINT_3  (META_MESSAGE_FATAL, "MetaOpenFileRead(con=%#x,fil=%u) with play con. of master con.: %s isn't open!",
					  playConHandle,
					  contextFile,
					  fileSpec);

			return(META_FAIL_FILE_NOT_OPEN);
		}

		*pFileReadHandle = *pFileWriteHandle;
		return(META_SUCCESS);
	}
#endif
	return(openFile(fileSpec, META_ACCESS_MODE_READ, pFileReadHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaTruncateWriteFile	(META_CONTEXT			masterConHandle,
									 unsigned int			contextFile,
									 META_FILE_OFF			truncateOffset)
{
	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	META_PRINT_3  (moduleDebug, "MetaTruncateWriteFile (con=%#x, file=%u, trunc=%s) ...",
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
		META_PRINT_4  (META_MESSAGE_FATAL, "MetaTruncateWriteFile(con=%#x,fil=%u,tr=%s): %s isn't open for write!",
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
/*===========================================================================*/
META_STATUS MetaDivideFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 unsigned int			contextFile,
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
	META_ACCESS_MODE			openWriteMode;
	META_FILE_RW_LENGTH			copyTotal;
	META_FILE_RW_LENGTH			copyRemaining;
	META_FILE_RW_LENGTH			copyIncrement;
	XLONG						tmpHigh;
	XULONG						elapsedTimer;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	META_PRINT_5  (moduleDebug, "MetaDivideFile(con=%#x->%u,fil=%u,reqSrc=%s,dst=%s) ...",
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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaDivideFile(con=%#x, file=%u): Source File not opened!",
					  srcMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The destination file must not be opened for write
	 */
	if(*pDestWriteHandle != NULL_FILE_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaDivideFile(con=%#x, file=%u): Destination File already opened!",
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
		if ((metaStatus = openFile(sourceSpec, META_ACCESS_MODE_APPEND, pSrcWriteHandle)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		openWriteMode = META_ACCESS_MODE_APPEND;
	}
	else
	{
		openWriteMode = META_ACCESS_MODE_CREATE;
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
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaDivideFile: Can't copy %s bytes",
					  MetaUtlXi64ToHex(destLength, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}

	if ((metaStatus = MetaMemAlloc(CopyBufferLength, (void**)&copyBuffer)) != META_SUCCESS)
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

	META_PRINT_3  (moduleDebug, "MetaDivideFile: Copied 0x%04x bytes to %s in %u msec.",
				  copyTotal,
				  MetaUtlXi64ToHex(*pActualSourceCut, hex64Buffer),
				  MetaUtlMsecSinceLast(&elapsedTimer));

	if ((tempStatus = MetaMemFree((void**)&copyBuffer))	!= META_SUCCESS)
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
/*===========================================================================*/
META_STATUS MetaGetFileLength	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile,
								 XBOOL					bShouldPrint,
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
	return(MetaGetFileLengthByName(fileSpec, bShouldPrint, pFileLength));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetFileLengthByName (char				*fileSpec,
									 XBOOL				 bShouldPrint,
									 META_FILE_OFF		*pFileLength)
{
	META_STATUS 			metaStatus;
	XI64					fileLength;
	XBOOL					bIsDir;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
	/*
	  Initialize return value, in case of error return.
	 */
	XI64SetLong(pFileLength, 0, 0);

	/*
	  Get the file length, returning error status on failure.
	 */
	if(MetaFsIsDir((const char*)fileSpec,&bIsDir) == META_SUCCESS)
	{
		metaStatus = MetaFsStat(fileSpec, &fileLength, NULL);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_3  (META_MESSAGE_FATAL, "MetaFsStat failed for: %s. status = %s [%d]",
						  fileSpec,
						  MetaUtlStatusToString(metaStatus),
						  metaStatus);
			return metaStatus;
		}
	}
	else	/* the file doesn't exist */
	{
		return(META_FAIL_FILE_NOT_FOUND);
	}

	if(XI64Negative(&fileLength))
	{
		META_PRINT_2(META_MESSAGE_FATAL, "MetaFsStat (%s): returned file length %s!",
					  fileSpec,
					  MetaUtlXi64ToHex(fileLength, hex64Buffer));
		return(META_FAIL_FILE_SYSTEM);
	}
	*pFileLength = fileLength;

	if (bShouldPrint == XTRUE)
	{
		META_PRINT_2(moduleDebug, "file(%s): length %s",
					 fileSpec,
					 MetaUtlXi64ToHex(*pFileLength, hex64Buffer));
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetFileLengthByDir	(unsigned int			contextFile,
									 META_FILE_DIR			directoryHandle,
									 META_FILE_OFF		   *pFileLength)
{
	META_STATUS				metaStatus;
	DIRECTORY_PATH			fileSpec;
	DIRECTORY_PATH			updatedDirPath;
	char				   *dirPath;
	XBOOL					bIsDirectory;

	dirPath = (char *) directoryHandle;

      META_PRINT_1  (moduleDebug, "MetaGetFileLengthByDir:   calling validateDir for  ( file=%s) ...",
                     dirPath);
    if ((metaStatus = validateDir(dirPath, &bIsDirectory)) != META_SUCCESS)
	{

       META_PRINT_2  (moduleDebug, "MetaGetFileLengthByDir:   validateDir returned metaStatus=%d ( file=%s) ...",
                  metaStatus,
                  dirPath);


		return(metaStatus);
	}

      META_PRINT_2  (moduleDebug, "MetaGetFileLengthByDir:   validateDir returned metaStatus=%d ( file=%s) ...",
                  metaStatus,
                  dirPath);

	/*
      All of the parameters are OK, so now we can initialize the full directory
      name.
	  First copy the path to the updated directory name, appending the file name
	  if we've got a directory.
	 */
    strcpy(updatedDirPath, dirPath);
	if (bIsDirectory == XTRUE)
	{
        strcat(updatedDirPath, FileNamePrefix);
    }

      META_PRINT_1  (moduleDebug, "MetaGetFileLengthByDir:   calling validateDir for  ( file=%s) ...",
                     updatedDirPath);


	/*
	  Get File spec, returning failure status on error.
	*/
	if ((metaStatus = getFileType(contextFile, NULL, updatedDirPath, fileSpec)) != META_SUCCESS)
	{
              META_PRINT_2  (moduleDebug, "MetaGetFileLengthByDir:   getFileType returned %d  ( file=%s) ...",
                     metaStatus,
                     updatedDirPath);

		return(metaStatus);
	}

	strcat(updatedDirPath, fileSpec);

	/*
	  Get the file length, returning failure status on error.
	*/
	return(MetaGetFileLengthByName(updatedDirPath, XTRUE, pFileLength));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetFileMasterActiveModes   (META_CONTEXT		masterConHandle,
								            unsigned int		contextFile,
											META_FILE_MODES	   *pFileModes)
{
	META_STATUS				metaStatus;
	FILE_HANDLE	     	   *pFileWriteHandle;

	META_PRINT_2  (moduleDebug, "MetaGetFileMasterActiveModes (con=%#x, file=%u) ...",
				  masterConHandle,
				  contextFile);

	(*pFileModes) = META_FILE_MODE_NULL;

	/*
	  There is no secondary file for the descriptors file so returning 
	  META_SUCCESS with META_FILE_MODE_NULL.
	 */
	if(contextFile == META_BUFFER_FILE_NUM(META_DESC_FILE,0))
	{
		return(META_SUCCESS);
	}

	/*
	  Get File Handles, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle, contextFile, &pFileWriteHandle, NULL)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if((*pFileWriteHandle) != NULL_FILE_HANDLE)
	{
		(*pFileModes) = META_FILE_MODE_WRITE;
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetFilePlayActiveModes   (META_CONTEXT			playConHandle,
								          unsigned int			contextFile,
										  META_FILE_MODES	   *pFileModes)
{
	META_STATUS				metaStatus;
	FILE_HANDLE	     	   *pFileReadHandle;

	META_PRINT_2  (moduleDebug, "MetaGetFilePlayActiveModes (con=%#x, file=%u) ...",
				  playConHandle,
				  contextFile);

	(*pFileModes) = META_FILE_MODE_NULL;

	/*
	  There is no secondary file for the descriptors file so returning 
	  META_SUCCESS with META_FILE_MODE_NULL.
	 */
	if(contextFile == META_BUFFER_FILE_NUM(META_DESC_FILE,0))
	{
		return(META_SUCCESS);
	}

	/*
	  Get File Handles, returning failure status on error.
	 */
	if ((metaStatus = getFilePlayHandleSpec(playConHandle, contextFile, &pFileReadHandle, NULL)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if((*pFileReadHandle) != NULL_FILE_HANDLE)
	{
		(*pFileModes) = META_FILE_MODE_READ;
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaWriteFile	(META_CONTEXT			masterConHandle,
							 unsigned int			contextFile,
							 const void			   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	dataLength,
							 int					moreToCome)
{
	META_STATUS				metaStatus;
	FILE_HANDLE 		   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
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
		META_PRINT_3  (META_MESSAGE_FATAL, "MetaWriteFile(con=%#x,fil=%u): %s isn't open for write!",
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
	META_PRINT_6  (moduleDebug, "MetaWrFil(c=%#x,f=%u): 0x%04x at %s, %s%s",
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
		metaStatus = MetaFsFlush(*pFileWriteHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_4  (META_MESSAGE_FATAL, "MetaWriteFile(con=%#x,fil=%u): XTVFS_Flush %s failed, metaStatus = %s",
						  masterConHandle,
						  contextFile,
						  fileSpec,
						  metaStatus);
			return(metaStatus);
		}
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaReadFile	(META_CONTEXT			playConHandle,
							 unsigned int			contextFile,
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
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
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
				META_PRINT_3  (META_MESSAGE_FATAL, "MetaReadFile(con=%#x,fil=%u) with play con. of master con.: %s isn't open!",
						  playConHandle,
						  contextFile,
						  fileSpec);

				return(META_FAIL_FILE_NOT_OPEN);
			}

			fileReadHandle = *pFileWriteHandle;
		}
		else
		{
			META_PRINT_3  (META_MESSAGE_FATAL, "MetaReadFile(con=%#x,fil=%u): %s isn't open!",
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
		META_PRINT_6  (moduleDebug, "MetaPlRdFil(c=%#x,f=%u): 0x%04x/0x%04x at %s, %s",
					  playConHandle,
					  contextFile,
					  *pActualLength,
					  requestedLength,
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  fileSpec);
	}
	else
	{
		META_PRINT_5  (moduleDebug, "MetaPlRdFil(c=%#x,f=%u): 0x%04x        at %s, %s",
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
/*===========================================================================*/
META_STATUS MetaCloseWriteFile	(META_CONTEXT			masterConHandle,
								 unsigned int			contextFile)
{
	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	META_PRINT_2  (moduleDebug, "MetaCloseWriteFile(con=%#x, file=%u) ...",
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
/*===========================================================================*/
META_STATUS MetaCloseReadFile	(META_CONTEXT			playConHandle,
								 unsigned int			contextFile)
{
	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileReadHandle;
	DIRECTORY_PATH			fileSpec;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_PRINT_2  (moduleDebug, "MetaCloseReadFile(con=%#x, file=%u) ...",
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

#ifdef META_REUSE_WRITE_HANDLES

	if(masterConInfo.playConHandle == playConHandle)
	{
		*pFileReadHandle = NULL_FILE_HANDLE;
		return(META_SUCCESS);
	}
#endif

	return(closeFile(fileSpec, pFileReadHandle));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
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
			META_PRINT_2  (META_MESSAGE_FATAL, "MetaFilesRecordClose(con=%#x): File %u still open for w!",
						  masterConHandle,
						  (pFileWriteHandle - &pMasterContext->fileWriteHandles[0]));
			metaStatus = META_FAIL_FILE_ALREADY_OPEN;
		}
	}

	return(metaStatus);
}
#endif

/*===========================================================================*/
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

/*===========================================================================*/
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
			META_PRINT_2  (META_MESSAGE_FATAL, "MetaFilesPlayClose(con=%#x): File %u still open for r!",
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
/*===========================================================================*/
META_STATUS MetaDeleteFile	(META_CONTEXT			masterConHandle,
							 unsigned int			contextFile)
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
/*===========================================================================*/
META_STATUS MetaMoveFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 unsigned int			contextFile)
{
	META_STATUS					metaStatus;
	FILE_HANDLE				   *pSrcWriteHandle;
	FILE_HANDLE				   *pDestWriteHandle;
	DIRECTORY_PATH				sourceSpec;
	DIRECTORY_PATH				destSpec;

	META_PRINT_3  (moduleDebug, "MetaMoveFile (con=%#x->%u, file=%u) ...",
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
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaMoveFile(con=%#x, file=%u): Source File not opened!",
					  srcMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The destination file must not be opened for write
	 */
	if(*pDestWriteHandle != NULL_FILE_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaMoveFile(con=%#x, file=%u): Destination File already opened!",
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
	if ((metaStatus = openFile(destSpec, META_ACCESS_MODE_APPEND, pDestWriteHandle)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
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
				concatenated with FileNamePrefix.
		 */
		if ((pMasterContext->masterConHandle != META_NULL_HANDLE) &&
			((strcmp(dirPath, pMasterContext->dirPath) == 0) ||
			 ((strstr(pMasterContext->dirPath, dirPath) == pMasterContext->dirPath) &&
			  (strstr(pMasterContext->dirPath, FileNamePrefix) == (pMasterContext->dirPath + strlen(dirPath))))))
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

/*===========================================================================*/
META_STATUS MetaFilGetDirHandle	(META_CONTEXT		masterConHandle,
								 META_FILE_DIR		*pDirectoryHandle)
{
	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;

	/*
		Get the Context, returning failure if the Handle is not valid.
	*/
	metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus == META_SUCCESS)
	{
		*pDirectoryHandle = (META_FILE_DIR)pMasterContext->dirPath;
	}
	
	return(metaStatus);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetSegmentLength	(META_BUFFER_OFF		bufferWidth,
									 META_FILE_RW_LENGTH   *pSegmentLength)
{

	*pSegmentLength = DISK_SECTOR_UNIT;

	while (*pSegmentLength <= (bufferWidth / 4))
	{
		*pSegmentLength *= 2;
	}
	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaDeleteFileByDir(META_FILE_DIR        directoryHandle,
								unsigned int    contextFile)
{
	META_STATUS				metaStatus;
	DIRECTORY_PATH			fileSpec;
	DIRECTORY_PATH			updatedDirPath;
	char				   *dirPath;

	XBOOL					bIsDirectory;

	metaStatus = META_SUCCESS;
	dirPath = (char *) directoryHandle;

	META_PRINT_2  (moduleDebug, 
				  "calling MetaDeleteFileByDir(dir=%d, file=%u)",
				  directoryHandle, 
				  contextFile);

	metaStatus = validateDir(dirPath, &bIsDirectory);
	
	if(metaStatus == META_SUCCESS)
	{
		strcpy(updatedDirPath, dirPath);
		if (bIsDirectory == XTRUE)
		{
			strcat(updatedDirPath, FileNamePrefix);
		}

		/* Get File spec, returning failure status on error */
		metaStatus = getFileType(contextFile, NULL, updatedDirPath, fileSpec);
		if(metaStatus == META_SUCCESS)
		{
			strcat(updatedDirPath, fileSpec);

			metaStatus = deleteFile(updatedDirPath);
		}
		else if (metaStatus != META_FAIL_FILE_NOT_FOUND) /* getFileType failed */
		{
              META_PRINT_2  (META_MESSAGE_FATAL, 
							"Error in MetaDeleteFileByDir:  getFileType "
							"returned %d ( file=%s) ...",
							metaStatus,
							updatedDirPath);
		}
	}
	else /* validateDir failed */
	{
		  META_PRINT_2  (META_MESSAGE_FATAL, 
						"Error in MetaDeleteFileByDir:  validateDir returned "
						"%d ( file=%s) ...",
						metaStatus,
						dirPath);
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSeekFile(META_CONTEXT			playConHandle,
						 unsigned int			contextFile,
						 META_FILE_OFF			fileOffset)
{
	META_STATUS				metaStatus;
	FILE_HANDLE 		   *pFileReadHandle;
	FILE_HANDLE	     	   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	XBOOL					bShouldCallSeek;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif

	META_PRINT_2  (moduleDebug, "MetaSeekFile(con=%#x offset=%s)",
				  playConHandle,
				  MetaUtlXi64ToHex(fileOffset, hex64Buffer));

	bShouldCallSeek = XTRUE;

	metaStatus = getFilePlayHandleSpec(
									playConHandle, 
									contextFile, 
									&pFileReadHandle, 
									fileSpec);
	if (metaStatus == META_SUCCESS)
		{
		metaStatus = MetaUtlGetPlayContextInfo(
											playConHandle, 
										&playConInfo);
			}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(
											playConInfo.masterConHandle, 
											XFALSE, 
										&masterConInfo);
			}

			/*
			  If it is the play context of the master context 
			  (minimal play buffer) then it uses the handle of 
			  the master context.
			 */
	if (metaStatus == META_SUCCESS)
	{
			if(masterConInfo.playConHandle == playConHandle)
			{
			metaStatus = getFileMasterHandleSpec(playConInfo.masterConHandle,
												 contextFile, 
												 &pFileWriteHandle, 
												 NULL);
			
			if (   (metaStatus == META_SUCCESS)
				&& (   ((*pFileReadHandle) == NULL_FILE_HANDLE)
					|| ((*pFileReadHandle) == (*pFileWriteHandle))
				   )
			   )
			{
				META_PRINT_0  (
					moduleDebug, 
					"MetaSeekFile: minimal playback - no need to seek");
				bShouldCallSeek = XFALSE;
			}
		}
		else if ((*pFileReadHandle) == NULL_FILE_HANDLE)
			{
				META_PRINT_0  (
						META_MESSAGE_ERROR, 
						"MetaSeekFile: *pFileReadHandle = NULL though it is"
						" a real playback");

				metaStatus = META_FAILURE;
			}
		}

	if (   (metaStatus == META_SUCCESS)
		&& (bShouldCallSeek == XTRUE)
	   )
		{
			metaStatus = seekFile(*pFileReadHandle, fileOffset, fileSpec);
			META_PRINT_0  (
					moduleDebug, 
					"MetaSeekFile: seekFile was called ");
		}

	return(metaStatus);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaBackupFile(META_CONTEXT			masterConHandle,
						   META_CONTEXT_FILE	srcContextFile,
						   META_CONTEXT_FILE	backupContextFile)
{

	META_STATUS				metaStatus;
	FILE_HANDLE			   *pSrcWriteHandle;
	FILE_HANDLE			   *pDestWriteHandle;
	DIRECTORY_PATH			srcFileSpec;
	DIRECTORY_PATH			dstFileSpec;
	META_CONTEXT_FILE		tempContextFile;
	unsigned int			backupBufferFileNum;
	unsigned int	        tempContextFileNum;

	metaStatus = META_SUCCESS;

	if (   (srcContextFile != META_DESC_FILE)
		|| (backupContextFile != META_DESC2_FILE))
	{
		META_PRINT_4  (
			META_MESSAGE_ERROR, 
			"MetaBackupFile src=%d, dest=%d, expected src=%d, dest=%d",
			srcContextFile,
			backupContextFile,
			META_DESC_FILE,
			META_DESC2_FILE);
		return (META_FAILURE);
	}

	backupBufferFileNum = META_BUFFER_FILE_NUM(backupContextFile,1);

	tempContextFile = META_DESC3_FILE;
	tempContextFileNum = META_BUFFER_FILE_NUM(META_DESC3_FILE,1);

	/* Copy source file to temporary destination file */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaBufBackupFile (masterConHandle, srcContextFile, tempContextFile);
	}


	/*
	  Get File specs to get ready for renaming file
	 */
	if (metaStatus == META_SUCCESS)
	{
	   metaStatus = getFileMasterHandleSpec(masterConHandle, tempContextFileNum, &pSrcWriteHandle, srcFileSpec);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getFileMasterHandleSpec(masterConHandle, backupBufferFileNum, &pDestWriteHandle, dstFileSpec);
	}


	/*
	  The source and destination files must not be opened for write
	 */
	if (metaStatus == META_SUCCESS)
	{
		if((*pSrcWriteHandle != NULL_FILE_HANDLE) || (*pDestWriteHandle != NULL_FILE_HANDLE))
		{
			META_PRINT_2  (META_MESSAGE_ERROR, "MetaBackupFile(con=%#x): %s File already opened!",
						masterConHandle, 
						((*pSrcWriteHandle != NULL_FILE_HANDLE)	? "  Source" : "Destination"));
			metaStatus = META_FAIL_FILE_ALREADY_OPEN;
		}
	}
	/*
	 Rename the temporary file to destination file , returning failure status and deleting on error.
	 */

	if (metaStatus == META_SUCCESS)
	{
	   /* delete the destination file, can fail, ignore errors*/
	   deleteFile(dstFileSpec);

		/* rename the old file to new file */
	    if ((metaStatus = renameFile(srcFileSpec, dstFileSpec)) != META_SUCCESS)
		{
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
	}

	META_PRINT_4  (moduleDebug, "MetaBackupFile(con=%d), src=%d, dest=%d, status=%d\n",
				masterConHandle, srcContextFile, backupContextFile, metaStatus);

    return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaRecoverFileByDir(META_FILE_DIR		directoryHandle,
								 unsigned int		backupContextFile,
								 unsigned int		origContextFile)
{
    META_STATUS         metaStatus;
    char               *dirPath;
    DIRECTORY_PATH      updatedDirPath;
    XBOOL				bIsDirectory;

	dirPath = (char *) directoryHandle;
	metaStatus = META_SUCCESS;

	META_PRINT_3  (moduleDebug, "MetaRecoverFileByDir(dir=%s, src=%d, dest=%d",
				  dirPath, backupContextFile, origContextFile);

	if (   (origContextFile != META_BUFFER_FILE_NUM(META_DESC_FILE,1))
		|| (backupContextFile != META_BUFFER_FILE_NUM(META_DESC2_FILE,1)))
	{
		META_PRINT_4  (META_MESSAGE_FATAL, "MetaRecoverFileByDir src=%d, dest=%d, expected src=%d, dest=%d",
			backupContextFile,
			origContextFile,
			META_BUFFER_FILE_NUM(META_DESC2_FILE,1),
			META_BUFFER_FILE_NUM(META_DESC_FILE,1));
		return (META_FAILURE);
	}

    if ((metaStatus = validateDir (dirPath, &bIsDirectory)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
      All of the parameters are OK, so now we can initialize the full directory
      name.
	  First copy the path to the updated directory name, appending the file name
	  if we've got a directory.
	 */
    strcpy(updatedDirPath, dirPath);
	if (bIsDirectory == XTRUE)
	{
        strcat(updatedDirPath, FileNamePrefix);
    }

	/* backup files */
    if ((metaStatus = backupRestoreFile(updatedDirPath, backupContextFile, origContextFile)) != META_SUCCESS)
	{
		return (metaStatus);
	}

	return (metaStatus);
}
#endif

/******************** LOCAL FUNCTIONS *****************************************/

static META_STATUS createDir (META_FILE_DIR			directoryHandle)
{
	META_STATUS			metaStatus;
	char			   *dirPath;
	XBOOL				bDirExist;

	metaStatus = META_SUCCESS;
	/*
	  Check whether the file/directory exists; if not, create it as a directory.
	 */
	dirPath = (char *) directoryHandle;
	metaStatus = MetaFsIsDir(dirPath, &bDirExist);
	if (metaStatus != META_SUCCESS)
	{
		metaStatus = MetaFsMkDir(dirPath);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_3(META_MESSAGE_FATAL, "MetaFsMkDir %s failed, return statut = %s [%d]",
						  dirPath,
						  MetaUtlStatusToString(metaStatus),
						  metaStatus);
		}
	}
	else
	{
		META_PRINT_1 (moduleDebug, "dir %s already exist", dirPath);
		metaStatus = META_SUCCESS;
	}
	return metaStatus;
}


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
 *		accessModes			types of access, to be passed to MetaFsOpen
 *
 * OUTPUTS
 *		returns			META_SUCCESS if file opened and other Outputs supplied,
 *						failure status if not
 *		pFileHandle			-> File Handle for reading and/or writing
 *
 ******************************************************************************/
static META_STATUS openFile	(DIRECTORY_PATH				fileSpec,
							 META_ACCESS_MODE					accessModes,
							 FILE_HANDLE			   *pFileHandle)
{
	META_STATUS				metaStatus;
	XI64					fileLength64;

	/*
	  If the file's already open, report an error and return.
	 */
	if (*pFileHandle != NULL_FILE_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_fil openFile(%s, modes 0x%08x): File already open!",
					  fileSpec,
					  accessModes);
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	/*
	  Open the file, returning error status on failure..
	 */
	XI64SetLong(&fileLength64, 0, 0);
	metaStatus = MetaFsOpen(fileSpec, accessModes, &fileLength64, pFileHandle);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "meta_fil openFile(%s, modes 0x%08x) failed status=%s",
					  fileSpec,
					  accessModes,
					  MetaUtlStatusToString(metaStatus));
		return(metaStatus);
	}

	META_PRINT_2  (moduleDebug, "meta_fil openFile(%s, modes 0x%08x): File opened.",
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

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fileSpec);
#endif
	
	/*
	  If the file isn't open, report an error and return.
	 */
	if (*pFileHandle == NULL_FILE_HANDLE)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_fil closeFile(%s): File isn't open!",
					  fileSpec);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The file is open, so try to close it.
	 */
	metaStatus = MetaFsClose(*pFileHandle);
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_1  (moduleDebug, "meta_fil closeFile(%s): File closed.",
					  fileSpec);
	}
	else
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_fil closeFile(%s) status=%s",
					  fileSpec,
					  MetaUtlStatusToString(metaStatus));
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
 * truncateWriteFile -- truncate file open for writing
 *
 * This function sets the length of a file, using an FS function.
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
	META_STATUS					metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fileSpec);
#endif

	/*
	  Set the file length, returning error status on failure.
	 */
	metaStatus= MetaFsSetSize(fileWriteHandle, &fileLength);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "truncateWriteFile(%s): MetaFsSetSize to %s failed, metaStatus = %s",
					  fileSpec,
					  MetaUtlXi64ToHex(fileLength, hex64Buffer),
					  MetaUtlStatusToString(metaStatus));
	}
	else
	{
		META_PRINT_2  (moduleDebug, "truncateWriteFile(%s): Size now %s.",
				  		fileSpec,
				  		MetaUtlXi64ToHex(fileLength, hex64Buffer));
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * divideWriteFile -- divide file open for writing
 *
 * This function splits a file in two, using an FS function.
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
	META_STATUS					metaStatus;
	XLONG						clusterSize;
	XI64						clusterSize64;
	XULONG						cutSector;
	XLONG						tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif
	/*
	  Get the source file statistics and check that the cluster size is valid,
	  returning error status on failure.
	 */
	metaStatus = MetaFsStat(sourceSpec, NULL, &clusterSize);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "divideWriteFile: XTVFS_stat %s failed, metaStatus = %s",
					  sourceSpec,
					  MetaUtlStatusToString(metaStatus));
		return(metaStatus);
	}
	if (clusterSize <= 0)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "divideWriteFile: %s cluster = 0x%08x!",
					  sourceSpec,
					  clusterSize);
		return(META_FAIL_FILE_SYSTEM);
	}

	/*
	  Round the Divide Point down to a cluster boundary, where we'll actually
	  Divide, and return that value.
	 */
	XI64SetLong(&clusterSize64, 0, (XULONG) clusterSize);
	XI64Div(&requestSourceCut, &requestSourceCut, &clusterSize64);
	XI64Mul(&requestSourceCut, &requestSourceCut, &clusterSize64);
	*pActualSourceCut = requestSourceCut;

	/*
	  If the Divide Point is within the first cluster, just return.
	 */
	if (XI64Equal0(&requestSourceCut))
	{
		META_PRINT_2  (moduleDebug, "divideWriteFile: %s cluster 0x%08x, so no cut.",
					  sourceSpec,
					  clusterSize);
		return(META_SUCCESS);
	}

	/*
	  If the Divide Point is beyond the first cluster, convert it to a disk
	  sector offset and Divide!.
	 */
	META_PRINT_3  (moduleDebug, "divideWriteFile: %s clst 0x%08x, cut %s.",
				  sourceSpec,
				  clusterSize,
				  MetaUtlXi64ToHex(requestSourceCut, hex64Buffer));
	XI64ShiftR(&requestSourceCut, &requestSourceCut, 9);
	XI64GetLong(&requestSourceCut, &tmpHigh, &cutSector);
	if (tmpHigh != 0)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "cutSector: Invalid sector count %s!",
					  MetaUtlXi64ToHex(requestSourceCut, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}
	metaStatus = MetaFsFileDivide(sourceWriteHandle, cutSector, destSpec);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "divideWriteFile: MetaFsFileDivide %s -> %s failed, metaStatus = %s",
					  sourceSpec,
					  destSpec,
					  MetaUtlStatusToString(metaStatus));
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * deleteFile -- delete a file
 *
 * This function deletes a file, if it exists.  If FS returns a valid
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
	META_STATUS			metaStatus;
	XBOOL				bIsDir;

	/*
	  Delete the file if it is exist, returning the appropriate status.
	 */
	if(MetaFsIsDir((const char*)fileSpec,&bIsDir) == META_SUCCESS)
	{
		metaStatus = MetaFsDelete(fileSpec);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_2  (META_MESSAGE_FATAL,
						  "meta_fil deleteFile: File %s failed, metaStatus = %s",
						  fileSpec,
						  MetaUtlStatusToString(metaStatus));
			
			return(metaStatus);
		}
	}
	else	/* the file doesn't exist */
	{
		return(META_FAIL_FILE_NOT_FOUND);
	}

	META_PRINT_1  (moduleDebug, "meta_fil deleteFile: Deleted %s.",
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
	META_STATUS				metaStatus;

	metaStatus = MetaFsRename(oldSpec, newSpec);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "meta_fil renameFile(%s -> %s): Failed, metaStatus = %s",
					  oldSpec,
					  newSpec,
					  MetaUtlStatusToString(metaStatus));
		return(metaStatus);
	}

	META_PRINT_2  (moduleDebug, "meta_fil renameFile: Renamed %s -> %s.",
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
	META_STATUS					metaStatus;
	int							bytesWritten;

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fileSpec);
#endif

	metaStatus = MetaFsWrite(fileWriteHandle, (char *) pData, (int) dataLength, &bytesWritten);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "writeFile: MetaFsWrite 0x%04x bytes to %s failed, metaStatus = %s",
					  dataLength,
					  fileSpec,
					  MetaUtlStatusToString(metaStatus));
		return(metaStatus);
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
	META_STATUS					metaStatus;
	int							bytesRead;

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fileSpec);
#endif
	
	/*
	  Read the data.
	 */
	metaStatus = MetaFsRead(fileHandle,	(char *) pData,	(int) requestedLength, &bytesRead);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "readFile: MetaFsRead 0x%04x from %s failed, metaStatus = %s",
					  requestedLength,
					  fileSpec,
					  MetaUtlStatusToString(metaStatus));
		return(metaStatus);
	}

	/*
	  If we were expecting to read the maximum, return an error if we didn't.
	 */
	if (pActualLength == NULL)
	{
		if (bytesRead < (int) requestedLength)
		{
			META_PRINT_3  (META_MESSAGE_FATAL, "readFile: only 0x%04x/0x%04x from %s!",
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
	META_STATUS				metaStatus;
	META_SEEK_MODE			seekOrigin;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#endif
	XI64					newOffset;

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fileSpec);
#endif	
	
	/*
	  First convert fileOffset to origin and relative offset.
	 */
	if (MetaUtlTestInvalidUI64(&fileOffset))
	{
		seekOrigin	= META_SEEK_MODE_END;
		XI64SetLong(&fileOffset, 0, 0);
	}
	else
	{
		seekOrigin	= META_SEEK_MODE_SET;
	}

	/*
	  Go to the requested position in the file, returning failure on error.
	 */
	metaStatus = MetaFsSeek(fileHandle, &fileOffset, seekOrigin, &newOffset);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_4  (META_MESSAGE_FATAL, "seekFile: MetaFsSeek to %s(%u) of file %s failed, metaStatus = %s",
	                  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
	   				  seekOrigin,
					  fileSpec,
					  MetaUtlStatusToString(metaStatus));
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * backupRestoreFile -- recover a file
 *
 * This function performs exchange of the given file, into given file of
 * different type.
 * This function performs generic backup/restore functionality.
 *
 * ** It is assumed that the source file is closed and that the destination
 *    file doesn't exist
 *
 * INPUTS
 *	fileDIr 	: The directory of the recording.
 *	fromFile	: File to back up /restore from.
 *	toFile		: File to back up to/restore to.
 *
 * OUTPUTS
 *	Returns:
 *		META_SUCCESS on success,
 *		META_FAILURE if fromFile equals toFile
 *		META_FAIL_FILE_SYSTEM if cannot create a main or backup file	,
 *
 ******************************************************************************/
static META_STATUS backupRestoreFile(char*				fileDir,
								     unsigned int		fromFile,
								     unsigned int		toFile)
{
	META_STATUS			metaStatus;
	DIRECTORY_PATH		srcFileName;
	DIRECTORY_PATH		destFileName;


    DIRECTORY_PATH      srcFileFullName;
    DIRECTORY_PATH      destFileFullName;

	metaStatus = META_SUCCESS;

	META_PRINT_3  (moduleDebug, "backupRestoreFile(dir=%s, src=%d, dest=%d",
		fileDir, fromFile, toFile);

	if (fromFile == toFile)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "backupRestoreFile from==to");
		return (META_FAILURE);
	}

	/* get the old and new file names */
	if ((metaStatus = getFileType(fromFile, NULL, fileDir, srcFileName))!= META_SUCCESS)
	{
		return (metaStatus);
	}

	if ((metaStatus = getFileType(toFile, NULL, fileDir, destFileName))!= META_SUCCESS)
	{
		return (metaStatus);
	}

    strcpy(srcFileFullName, fileDir);
    strcat(srcFileFullName, srcFileName);
    strcpy(destFileFullName, fileDir);
    strcat(destFileFullName, destFileName);

    META_PRINT_2  (moduleDebug, "backupRestoreFile src %s dest %s", srcFileFullName, destFileFullName);


	/* delete the old new file, can fail, ignore errors*/
    deleteFile(destFileFullName);

	/* rename the old file to new file */
    if ((metaStatus = renameFile(srcFileFullName, destFileFullName)) != META_SUCCESS)
	{
		return (META_FAIL_FILE_SYSTEM);
	}

	META_PRINT_2  (moduleDebug, "backupRestoreFile renamed %s to %s", srcFileName, destFileName);
	return (metaStatus);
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
											 unsigned int				contextFile,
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
											 unsigned int				contextFile,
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
static META_STATUS getFileType	(unsigned int		contextFile,
								 FILE_HANDLE		  **ppFileHandle,
								 char				   *dirPath,
								 char				    fileType[])
{
#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(dirPath);
#endif	
	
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
		case META_BUFFER_FILE_NUM(META_DESC2_FILE,1):
			strcpy(fileType, ".xme");
			break;
		case META_BUFFER_FILE_NUM(META_DESC3_FILE,1):
			strcpy(fileType, ".xmz");
			break;

		/*
		  Files of the following types are never created.
		 */
		case META_BUFFER_FILE_NUM(META_DESC_FILE,0):
		case META_BUFFER_FILE_NUM(META_DESC2_FILE,0):
		case META_BUFFER_FILE_NUM(META_DESC3_FILE,0):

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
			META_PRINT_2  (META_MESSAGE_FATAL, "getFileType: Invalid file %u for %s!",
						  contextFile,
						  dirPath);
			return(META_FAIL_INVALID_BUFFER_TYPE);
	}
	return(META_SUCCESS);
}
#endif

/******************************************************************************
 *
 * validateDir -- validates the given directory
 *
 * INPUTS
 *		dirPath				path of the stream file, or a directory that will
 *							contain the stream and Metadata files
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pIsDirectory	->  XTRUE if the given path is valid if successful
 *
 ******************************************************************************/
static META_STATUS validateDir (char			*dirPath,
							    XBOOL			*pIsDirectory)
{
    META_STATUS         metaStatus;
    XBOOL            	bIsDirectory;
    unsigned int        maxLength;

	*pIsDirectory = XFALSE;

	/*
	  Make sure that the file exists, and check whether or not it's a directory.
	 */
	metaStatus = MetaFsIsDir(dirPath, &bIsDirectory);
	if (metaStatus != META_SUCCESS)
	{
        META_PRINT_2  (META_MESSAGE_ERROR, "validateDir: MetaFsIsDir %s failed, metaStatus = %s",
					  dirPath,
					  MetaUtlStatusToString(metaStatus));
		return(metaStatus);
	}

	/*
	  Check whether the path is too long.  We'll need room for the file type,
	  and also the file name if we've got a directory.
	 */
	maxLength = sizeof(DIRECTORY_PATH);
	if (bIsDirectory)
	{
		maxLength -= strlen(FileNamePrefix);
	}
	if ((strlen(dirPath) + FILE_TYPE_LENGTH) >= maxLength)
	{
        META_PRINT_1  (META_MESSAGE_ERROR, "validateDir: File name %s too long!",
					  dirPath);
		return(META_FAIL_NAME_TOO_LONG);
	}

	if(bIsDirectory)
	{
		*pIsDirectory = XTRUE;
	}

	return(META_SUCCESS);
}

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
	FILES_MASTER_CONTEXT   *pMstrContext;
	FILE_HANDLE			   *pFileWriteHandle;
	META_CONTEXT_OFF		contextOff;
	XBOOL					bIsDirectory;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_fil initMasterContext: MetaUtlGetMasterContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it's already in use.
	 */
	pMstrContext = &FilesMasterCon[contextOff];
	if (pMstrContext->masterConHandle != META_NULL_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_fil initMasterContext(con=%#x): Descriptor used for context %#x!",
					  masterConHandle,
					  pMstrContext->masterConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

#ifdef META_BUILD_HN_CLIENT
    bIsDirectory = XFALSE;
#else
	if ((metaStatus = validateDir (dirPath, &bIsDirectory)) != META_SUCCESS)
	{
		return(metaStatus);
	}

#endif
	/*
	  All of the parameters are OK, so now we can initialize the Descriptor.
	  First copy the path to the Context Descriptor, appending the file name if
	  we've got a directory.
	 */
	strcpy(pMstrContext->dirPath, dirPath);
	if (bIsDirectory == XTRUE)
	{
		strcat(pMstrContext->dirPath, FileNamePrefix);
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
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_fil initPlayContext: MetaUtlGetPlayContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it's already in use.
	 */
	pPlayContext = &FilesPlayCon[contextOff];
	if (pPlayContext->playConHandle != META_NULL_HANDLE)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_fil initPlayContext(con=%#x): Descriptor used for context %#x!",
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
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_fil getMasterContext: MetaUtlGetMasterContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it isn't for this Context.
	 */
	pMasterContext = &FilesMasterCon[contextOff];
	if (pMasterContext->masterConHandle != masterConHandle)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_fil getMasterContext(con=%#x): Descriptor used for context %#x!",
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
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_fil getPlayContext: MetaUtlGetPlayContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it isn't for this Context.
	 */
	pPlayContext = &FilesPlayCon[contextOff];
	if (pPlayContext->playConHandle != playConHandle)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_fil getPlayContext(con=%#x): Descriptor used for context %#x!",
					  playConHandle,
					  pPlayContext->playConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	*ppPlayContext = pPlayContext;
	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaFilRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
#ifndef META_NON_DEBUG
	FILE_HANDLE	    	   *pFileWriteHandle;
	char				   *fileNameType;
#endif
	unsigned int			contextBuffer;
	MASTER_CONTEXT_INFO	    masterConInfo;

	META_PRINT_1  (moduleDebug, "%s", helloString);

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
	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	META_PRINT_3  (moduleDebug, "Master Context %#x Minimal Play context %#x path <%s>",
				  masterConHandle,
				  masterConInfo.playConHandle,
				  pMasterContext->dirPath);
	for (contextBuffer = 0; contextBuffer < META_NUM_CONTEXT_BUFFERS; contextBuffer++)
	{
#ifndef META_NON_DEBUG
		switch (contextBuffer)
		{
		case META_ASSIGNMENTS_FILE:
			fileNameType = " Assignments";
			break;
		case META_ASSIGNMENTS2_FILE:
			fileNameType = "Assignments2";
			break;
		case META_VALUES_FILE:
			fileNameType = "      Values";
			break;
		case META_VALUES2_FILE:
			fileNameType = "     Values2";
			break;
		case META_INDEX_FILE:
			fileNameType = "       Index";
			break;
		case META_DESC_FILE:
			fileNameType = " Descriptors";
			break;
		default:
			fileNameType = "???";
			break;
		}
		pFileWriteHandle = &pMasterContext->fileWriteHandles[META_BUFFER_FILE_NUM(contextBuffer,1)];
#endif
		META_PRINT_2  (moduleDebug,          "    %s Primary: Write %s",
					  fileNameType,
					  ((*pFileWriteHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
#ifndef META_NON_DEBUG
		pFileWriteHandle = &pMasterContext->fileWriteHandles[META_BUFFER_FILE_NUM(contextBuffer,0)];
#endif
		META_PRINT_1  (moduleDebug, "               Secondary: Write %s",
					  ((*pFileWriteHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
	}

	/*
	  Printing the play context of the master context (MPB)
     */
	MetaFilPlayContextStat(masterConInfo.playConHandle, fullStat);

	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
META_STATUS MetaFilPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT     *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	FILES_MASTER_CONTEXT   *pMasterContext;
#ifndef META_NON_DEBUG
	FILE_HANDLE	    	   *pFileReadHandle;
	char				   *fileNameType;
#endif
	unsigned int			contextBuffer;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fullStat);

	META_PRINT_1  (moduleDebug, "%s", helloString);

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

	META_PRINT_3  (moduleDebug, "Play Context %#x Master Context %#x path <%s>",
				  playConHandle,
				  playConInfo.masterConHandle,
				  pMasterContext->dirPath);
	for (contextBuffer = 0; contextBuffer < META_NUM_CONTEXT_BUFFERS; contextBuffer++)
	{
#ifndef META_NON_DEBUG
		switch (contextBuffer)
		{
		case META_ASSIGNMENTS_FILE:
			fileNameType = " Assignments";
			break;
		case META_ASSIGNMENTS2_FILE:
			fileNameType = "Assignments2";
			break;
		case META_VALUES_FILE:
			fileNameType = "      Values";
			break;
		case META_VALUES2_FILE:
			fileNameType = "     Values2";
			break;
		case META_INDEX_FILE:
			fileNameType = "       Index";
			break;
		case META_DESC_FILE:
			fileNameType = " Descriptors";
			break;
		default:
			fileNameType = "???";
			break;
		}
		pFileReadHandle = &pPlayContext->fileReadHandles[META_BUFFER_FILE_NUM(contextBuffer,1)];
#endif
		META_PRINT_2  (moduleDebug,          "    %s Primary: Read %s",
					  fileNameType,
					  ((*pFileReadHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
#ifndef META_NON_DEBUG
		pFileReadHandle = &pPlayContext->fileReadHandles[META_BUFFER_FILE_NUM(contextBuffer,0)];
#endif
		META_PRINT_1  (moduleDebug, "               Secondary: Read %s",
					  ((*pFileReadHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
	}

	return(META_SUCCESS);
}


