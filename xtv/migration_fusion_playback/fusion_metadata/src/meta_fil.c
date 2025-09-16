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

#define XTV_STANDARD		/* required by (some versions of) xtvfsapi.h */

#include "xtvfsapi.h"
#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_fil.h"		/* platform-independent include file for this module */
#include "meta_buf.h"
#include "meta_params.h"
#include "xdebug.h"
#include "meta_fs.h"
#include "meta_params.h"
#include "meta_mem.h"


XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_FIL_FILE_ID, "META_FIL");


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

#define FILE_TYPE_LENGTH		4
#define FILE_NAME_LENGTH		12

#define IS_NO_SECONDARY_FILE(contextFile) \
	(   (contextFile == META_BUFFER_FILE_NUM(META_DESC_FILE,0)) \
	 || (contextFile == META_BUFFER_FILE_NUM(META_DESC2_FILE,0)) \
	 || (contextFile == META_BUFFER_FILE_NUM(META_DESC3_FILE,0)) \
	 || (contextFile == META_BUFFER_FILE_NUM(META_MIT_INDEX_FILE,0)) \
	 || (contextFile == META_BUFFER_FILE_NUM(META_MIT_ASSIGN_FILE,0)) \
	)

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
	FILE_HANDLE			auxFileWriteHandles[META_NUM_CONTEXT_BUFFERS]; /* For writing outside
																		  the current/previous
																		  files */
} FILES_MASTER_CONTEXT;

typedef struct _FILES_PLAY_CONTEXT
{
	META_CONTEXT	playConHandle;
	FILE_HANDLE	    fileReadHandles[META_NUM_CONTEXT_FILES];
	FILE_HANDLE		auxFileReadHandles[META_NUM_CONTEXT_BUFFERS]; /* For reading outside
																     the current/previous
																     files */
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

#ifdef META_BUILD_LEGACY
static META_STATUS divideWriteFile	(FILE_HANDLE				sourceWriteHandle,
									 DIRECTORY_PATH				sourceSpec,
									 DIRECTORY_PATH				destSpec,
									 META_FILE_OFF				requestSourceCut,
									 META_FILE_OFF			   *pActualSourceCut);
#endif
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

static META_STATUS getFilePlayHandleSpec	(META_CONTEXT		playConHandle,
											 META_CONTEXT_FILE  contextBuffer,
											 unsigned int		contextFile,
											 XBOOL				bIsAux,
											 FILE_HANDLE	  **ppFileReadHandle,
											 DIRECTORY_PATH		fileSpec);

static META_STATUS getFileMasterHandleSpec	(META_CONTEXT		masterConHandle,
											 META_CONTEXT_FILE  contextBuffer,
											 unsigned int		contextFile,
											 XBOOL				bIsAux,
											 FILE_HANDLE	  **ppFileWriteHandle,
											 DIRECTORY_PATH		fileSpec);

static META_STATUS getFileName	(FILES_MASTER_CONTEXT  *pMasterContext,
								 META_CONTEXT_FILE		contextBuffer,
								 unsigned int			contextFile,
								 FILE_HANDLE		  **ppFileHandle,
								 char				   *pFileType,
								 char				   *pFileName);

static META_STATUS getOldFileType	(unsigned int			contextFile,
									 FILE_HANDLE		  **ppFileHandle,
									 char				   *pDirPath,
									 char				   *pFileType);

static META_STATUS getFileTypeByConBuffer (META_CONTEXT_FILE   contextBuffer,
										   char				  *pFileType);

static void getNewFileName	(META_CONTEXT_FILE		contextBuffer,
							 unsigned int			contextFile,
							 char				   *pFileType,
							 char				   *pFileName);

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

static int fnDeleteFileNotify(char*					path,
							  char*				fileName);
/******************** MODULE-LEVEL DATA ***************************************/
#ifdef META_BUILD_LEGACY
static const XULONG				CopyBufferLength = 0x2000;
#endif

static FILES_MASTER_CONTEXT			*FilesMasterCon;
static FILES_PLAY_CONTEXT			*FilesPlayCon;
static XULONG						*PMaxContexts;

/*
  Define the name of the standard Metadata file, and the length of the type
  (including the separating dot).
*/
static const char				*Slash = "\\";
static const char				*OldPrefixFileName = "META_MAN";

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaFilesInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaFilesInit");

	META_STATUS		metaStatus;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);

	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(FILES_MASTER_CONTEXT)));

	META_PRINT_DEBUG_2(	"sizeof(FILES_MASTER_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(FILES_MASTER_CONTEXT), (*PMaxContexts * sizeof(FILES_MASTER_CONTEXT)));

	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(FILES_PLAY_CONTEXT)));

	META_PRINT_DEBUG_2(	"sizeof(FILES_PLAY_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(FILES_PLAY_CONTEXT), (*PMaxContexts * sizeof(FILES_PLAY_CONTEXT)));

	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

META_EXIT_POINT:
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaFilesSecondInit(void)
{
	META_DEBUG_DEFINE_FUNC("MetaFilesSecondInit");

	int				i;
	META_STATUS		metaStatus;

	/*	  Allocate and initialize the DetectContext.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(FILES_MASTER_CONTEXT)), META_NULL_HANDLE, (void **) &FilesMasterCon);

	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(FILES_PLAY_CONTEXT)), META_NULL_HANDLE, (void **) &FilesPlayCon);

	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for (i = 0; i < *PMaxContexts; i++)
	{
		FilesMasterCon[i].masterConHandle = META_NULL_HANDLE;
		FilesPlayCon[i].playConHandle	  = META_NULL_HANDLE;
	}

META_EXIT_POINT:
	return(metaStatus);
}


#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaFilesCreateNew	(META_CONTEXT			masterConHandle,
								 META_FILE_DIR			directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaFilesCreateNew");

	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;

	metaStatus = createDir (directoryHandle);

	if (	(metaStatus == META_SUCCESS)
		||	(metaStatus == META_FAIL_ALREADY_EXIST))
	{
		/* Initialize the Context, returning failure if the Handle is not valid. */
		metaStatus = initMasterContext(masterConHandle, (char*)directoryHandle, &pMasterContext);
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_1( "MetaFilesCreateNew created %s", (char*)directoryHandle);
	}
	else
	{
		META_PRINT_ERROR_1( "MetaFilesCreateNew failed for %s", (char*)directoryHandle);
	}
	return metaStatus;
}
#endif

/*===========================================================================*/
META_STATUS MetaFileCreateDir	(META_FILE_DIR			directoryHandle)
{
	return createDir (directoryHandle);
}

/*===========================================================================*/
META_STATUS MetaFileRemoveDir	(META_FILE_DIR			directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaFileRemoveDir");

	META_STATUS				metaStatus;

	META_PRINT_DEBUG_1 ( "removing directory %s", (char*)directoryHandle);

	metaStatus = MetaFsRmDir((char*)directoryHandle);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3( "MetaFsRmDir %s failed, return statut = %s [%d] (legitimate for PFR of shared planner)",
					  (char*)directoryHandle,
					  MetaUtlStatusToString(metaStatus),
					  metaStatus);
	}
	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaFilesMasterOpenOld	(META_CONTEXT			masterConHandle,
									 META_FILE_DIR			directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaFilesMasterOpenOld");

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

	META_PRINT_DEBUG_1( "MetaFilesMasterOpenOld opened %s", dirPath);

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
META_STATUS MetaCreateFileWrite	(META_CONTEXT		  masterConHandle,
								 META_CONTEXT_FILE    contextBuffer,
								 unsigned int		  contextFile)
{
	META_DEBUG_DEFINE_FUNC("MetaCreateFileWrite");

	META_STATUS				metaStatus;
	FILE_HANDLE	     	   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	META_PRINT_DEBUG_3( "MetaCreateFileWrite (con=0x%lx, buf=%d, file=%u) ...",
				  masterConHandle,
				  contextBuffer,
				  contextFile);

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle,
											  contextBuffer,
											  contextFile,
											  XFALSE,
											  &pFileWriteHandle,
											  fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	metaStatus = openFile(fileSpec, META_ACCESS_MODE_CREATE, pFileWriteHandle);

	if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
	{
		metaStatus = META_FAIL_DISK_WRITE;
	}

	return(metaStatus);

}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaOpenFileWrite	(META_CONTEXT		  masterConHandle,
								 META_CONTEXT_FILE    contextBuffer,
								 unsigned int		  contextFile,
								 XBOOL				  bIsAux)
{
	META_DEBUG_DEFINE_FUNC("MetaOpenFileWrite");

	META_STATUS				metaStatus;
	FILE_HANDLE	    	   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	META_PRINT_DEBUG_4(
				  "MetaOpenFileWrite (con=0x%lx, buf=%d, file=%u, isAux=%s) ...",
				  masterConHandle,
				  contextBuffer,
				  contextFile,
				  (bIsAux == XTRUE)?"XTRUE":"XFALSE");

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle,
											  contextBuffer,
											  contextFile,
											  bIsAux,
											  &pFileWriteHandle,
											  fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	metaStatus = openFile(fileSpec, META_ACCESS_MODE_APPEND, pFileWriteHandle);

	if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
	{
		metaStatus = META_FAIL_DISK_WRITE;
	}

	return(metaStatus);

}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaOpenFileRead	(META_CONTEXT		  playConHandle,
								 META_CONTEXT_FILE    contextBuffer,
								 unsigned int		  contextFile,
								 XBOOL				  bIsAux)
{
	META_DEBUG_DEFINE_FUNC("MetaOpenFileRead");

	META_STATUS					metaStatus;
	FILE_HANDLE				   *pFileReadHandle;
	DIRECTORY_PATH				fileSpec;
	PLAY_CONTEXT_INFO		    playConInfo;
	MASTER_CONTEXT_INFO		    masterConInfo;

	META_PRINT_DEBUG_4(
				  "MetaOpenFileRead (con=0x%lx, buf=%d, file=%u, isAux=%s) ...",
				  playConHandle,
				  contextBuffer,
				  contextFile,
				  (bIsAux == XTRUE)?"XTRUE":"XFALSE");

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFilePlayHandleSpec(playConHandle,
										    contextBuffer,
											contextFile,
											bIsAux,
											&pFileReadHandle,
											fileSpec)) != META_SUCCESS)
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
												  contextBuffer,
												  contextFile,
												  XFALSE,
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
			META_PRINT_FATAL_4(
				"MetaOpenFileRead(con=0x%lx,buf=%u, fil=%u) with play con. of master con.: %s isn't open!",
				playConHandle,
				contextBuffer,
				contextFile,
				fileSpec);

			return(META_FAIL_FILE_NOT_OPEN);
		}

		*pFileReadHandle = *pFileWriteHandle;
		return(META_SUCCESS);
	}
#endif
	metaStatus = openFile(fileSpec, META_ACCESS_MODE_READ, pFileReadHandle);

	if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
	{
		metaStatus = META_FAIL_DISK_READ;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaTruncateWriteFile	(META_CONTEXT		  masterConHandle,
								     META_CONTEXT_FILE    contextBuffer,
									 unsigned int		  contextFile,
									 META_FILE_OFF		  truncateOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaTruncateWriteFile");

	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_4(
				  "MetaTruncateWriteFile (con=0x%lx, buf=%u, file=%u, trunc=%s) ...",
				  masterConHandle,
				  contextBuffer,
				  contextFile,
				  MetaUtlXi64ToHex(truncateOffset, hex64Buffer));

	/*
	  Get File Handles and spec, returning failure status on error or if the
	  file isn't open for writing.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle,
											  contextBuffer,
											  contextFile,
											  XFALSE,
											  &pFileWriteHandle,
											  fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((*pFileWriteHandle) == NULL_FILE_HANDLE)
	{
		META_PRINT_FATAL_5(
					  "MetaTruncateWriteFile(con=0x%lx,buf=%u, fil=%u,tr=%s): %s isn't open for write!",
					  masterConHandle,
					  contextBuffer,
					  contextFile,
					  MetaUtlXi64ToHex(truncateOffset, hex64Buffer),
					  fileSpec);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	return(truncateWriteFile(*pFileWriteHandle, truncateOffset, fileSpec));
}
#endif

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaDivideFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 unsigned int			contextFile,
							 META_FILE_OFF			requestSourceCut,
							 META_FILE_OFF			destLength,
							 META_FILE_OFF		   *pActualSourceCut)
{
	META_DEBUG_DEFINE_FUNC("MetaDivideFile");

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
	META_PRINT_DEBUG_5( "MetaDivideFile(con=0x%lx->%u,fil=%u,reqSrc=%s,dst=%s) ...",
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
		META_PRINT_FATAL_2( "MetaDivideFile(con=0x%lx, file=%u): Source File not opened!",
					  srcMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The destination file must not be opened for write
	 */
	if(*pDestWriteHandle != NULL_FILE_HANDLE)
	{
		META_PRINT_FATAL_2( "MetaDivideFile(con=0x%lx, file=%u): Destination File already opened!",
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
			if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
			{
				metaStatus = META_FAIL_DISK_WRITE;
			}
		}
		if ((metaStatus = openFile(sourceSpec, META_ACCESS_MODE_APPEND, pSrcWriteHandle)) != META_SUCCESS)
		{
			if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
			{
				metaStatus = META_FAIL_DISK_WRITE;
			}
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
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_WRITE;
		}
	}

	/*
	  Move to the beginning of the source file and the end of the destination
	  file, in preparation for the copy.
	 */
	XI64SetLong(&copyOffset, 0, 0);
	if ((metaStatus = seekFile(*pSrcWriteHandle, copyOffset, sourceSpec)) != META_SUCCESS)
	{
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_WRITE;
		}
		return(metaStatus);
	}
	if ((metaStatus = seekFile(*pDestWriteHandle, *pActualSourceCut, destSpec)) != META_SUCCESS)
	{
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_WRITE;
		}
		return(metaStatus);
	}

	/*
	  Get the number of bytes to copy.
	 */
	XI64Sub(&destLength, &destLength, pActualSourceCut);
	XI64GetLong(&destLength, &tmpHigh, &copyTotal);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_1( "MetaDivideFile: Can't copy %s bytes",
					  MetaUtlXi64ToHex(destLength, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}

	if ((metaStatus = META_MEM_ALLOC(CopyBufferLength, srcMstrConHandle, (void**)&copyBuffer)) != META_SUCCESS)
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

	META_PRINT_DEBUG_3( "MetaDivideFile: Copied 0x%04x bytes to %s in %u msec.",
				  copyTotal,
				  MetaUtlXi64ToHex(*pActualSourceCut, hex64Buffer),
				  MetaUtlMsecSinceLast(&elapsedTimer));

	if ((tempStatus = META_MEM_FREE(srcMstrConHandle, (void**)&copyBuffer))	!= META_SUCCESS)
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
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetFileLength	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 unsigned int			contextFile,
								 META_FILE_OFF	       *pFileLength)
{
	META_STATUS				metaStatus;
	DIRECTORY_PATH			fileSpec;

	/*
	  Get File spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle,
											  contextBuffer,
											  contextFile,
											  XFALSE,
											  NULL,
											  fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the file length, returning failure status on error.
	 */
	return(MetaGetFileLengthByName(fileSpec, pFileLength));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetFileLengthByName (char				*fileSpec,
									 META_FILE_OFF		*pFileLength)
{
	META_DEBUG_DEFINE_FUNC("MetaGetFileLengthByName");

	META_STATUS 				metaStatus;
	XI64						fileLength;
	int							bIsDir;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif
	/*
	  Initialize return value, in case of error return.
	 */
	XI64SetLong(pFileLength, 0, 0);

	metaStatus = MetaFsIsDir((const char*)fileSpec, &bIsDir);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "MetaFsIsDir failed for: %s. status = %s [%d]",
					  fileSpec,
					  MetaUtlStatusToString(metaStatus),
					  metaStatus);
		return metaStatus;
	}

	/* Get the file length, returning error status on failure. */
	metaStatus = MetaFsStat(fileSpec, &fileLength, NULL);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_WARN_3( "MetaFsStat failed for: %s. status = %s [%d]",
					  fileSpec,
					  MetaUtlStatusToString(metaStatus),
					  metaStatus);
		return metaStatus;
	}

	if(XI64Negative(&fileLength))
	{
		META_PRINT_FATAL_2( "MetaFsStat (%s): returned file length %s!",
					  fileSpec,
					  MetaUtlXi64ToHex(fileLength, hex64Buffer));
		return(META_FAIL_FILE_SYSTEM);
	}
	*pFileLength = fileLength;

	META_PRINT_DEBUG_2( "file(%s): length %s",
				  fileSpec,
				  MetaUtlXi64ToHex(*pFileLength, hex64Buffer));

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetFileLengthByDir	(META_FILE_DIR		  directoryHandle,
									 META_CONTEXT_FILE    contextBuffer,
									 unsigned int		  contextFile,
									 META_FILE_OFF		 *pFileLength)
{
	META_DEBUG_DEFINE_FUNC("MetaGetFileLengthByDir");

	META_STATUS				metaStatus;
	DIRECTORY_PATH			updatedDirPath;
	char				   *dirPath;
	XBOOL					bIsDirectory;
	char				    fileType[FILE_TYPE_LENGTH+1];
	char					fileName[FILE_NAME_LENGTH+1];

	dirPath = (char *) directoryHandle;

    META_PRINT_DEBUG_1(
		  "MetaGetFileLengthByDir: calling validateDir for dir=%s",
          dirPath);

	if ((metaStatus = validateDir(dirPath, &bIsDirectory)) != META_SUCCESS)
	{
       META_PRINT_DEBUG_2(
		   "MetaGetFileLengthByDir: validateDir returned metaStatus=%d (file=%s)",
           metaStatus,
           dirPath);

		return(metaStatus);
	}

	/************** CURRENTLY WE DON'T ASSUME FLAT FS ***************/
	if (bIsDirectory == XFALSE)
	{
		META_PRINT_FATAL_1(
			"initMasterContext: given dir=%s is not directory",
			dirPath);

		return(META_FAILURE);
	}

	/*
	  All of the parameters are OK, so now we can initialize the Descriptor.
	 */
	memset(fileType, 0, FILE_TYPE_LENGTH+1);
	memset(fileName, 0, FILE_NAME_LENGTH+1);

    strcpy(updatedDirPath, dirPath);
	strcat(updatedDirPath, Slash);

	/************* We assume this is NEW format!!!!! *****************/
	getFileTypeByConBuffer(contextBuffer, fileType);
	getNewFileName(contextBuffer, contextFile, fileType, fileName);
	strcat(updatedDirPath, fileName);

	META_PRINT_DEBUG_1(
	  "MetaGetFileLengthByDir: file=%s",
      updatedDirPath);

	/*
	  Get the file length, returning failure status on error.
	*/
	return(MetaGetFileLengthByName(updatedDirPath, pFileLength));
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaGetFileMasterActiveModes   (META_CONTEXT		masterConHandle,
											META_CONTEXT_FILE   contextBuffer,
								            unsigned int		contextFile,
											META_FILE_MODES	   *pFileModes)
{
	META_DEBUG_DEFINE_FUNC("MetaGetFileMasterActiveModes");

	META_STATUS				metaStatus;
	FILE_HANDLE	     	   *pFileWriteHandle;
	MASTER_CONTEXT_INFO			masterConInfo;


	META_PRINT_DEBUG_3(
				  "MetaGetFileMasterActiveModes (con=%lu, buf=%u, file=%u) ...",
				  masterConHandle,
				  contextBuffer,
				  contextFile);

	(*pFileModes) = META_FILE_MODE_NULL;

	/* Get the Master Context Info, returning failure on error. */
	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		return metaStatus;
	}
	/*
	  There is no secondary file for some of the files buffers
	  Or it is a new format file, and the mblock is invalid
	  so returning META_SUCCESS with META_FILE_MODE_NULL.
	 */
	if	(	(	(	IS_BUFFER_OLD_FORMAT(contextBuffer))
				&&	(IS_NO_SECONDARY_FILE(contextFile)))
			||	(	(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
				&&	(!IS_BUFFER_OLD_FORMAT(contextBuffer))
				&&	(contextFile == META_INVALID_MBLOCK_NUM)))
	{
		return(META_SUCCESS);
	}

	/*
	  Get File Handles, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle,
											  contextBuffer,
											  contextFile,
											  XFALSE,
											  &pFileWriteHandle,
											  NULL)) != META_SUCCESS)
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
										  META_CONTEXT_FILE     contextBuffer,
								          unsigned int			contextFile,
										  META_FILE_MODES	   *pFileModes)
{
	META_DEBUG_DEFINE_FUNC("MetaGetFilePlayActiveModes");

	META_STATUS				metaStatus;
	FILE_HANDLE	     	   *pFileReadHandle;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_PRINT_DEBUG_3( "MetaGetFilePlayActiveModes (con=0x%lx, buf=%u, file=%u) ...",
				  playConHandle,
				  contextBuffer,
				  contextFile);

	(*pFileModes) = META_FILE_MODE_NULL;

	/* Get the Play Context Info, returning failure on error. */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* Get the Master Context Info, returning failure on error.	*/
	metaStatus = MetaUtlGetMasterContextInfo(	playConInfo.masterConHandle,
												XFALSE,
												&masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
		There is no secondary file for some of the files buffers
		Or it is a new format file, and the mblock is invalid
		so returning META_SUCCESS with META_FILE_MODE_NULL.
	*/
	if	(	(	(IS_BUFFER_OLD_FORMAT(contextBuffer))
			&&	(IS_NO_SECONDARY_FILE(contextFile)))
		||	(	(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			&&	(!IS_BUFFER_OLD_FORMAT(contextBuffer))
			&&	(contextFile == META_INVALID_MBLOCK_NUM)))
	{
		return(META_SUCCESS);
	}

	/*
	  Get File Handles, returning failure status on error.
	 */
	if ((metaStatus = getFilePlayHandleSpec(playConHandle,
										    contextBuffer,
											contextFile,
											XFALSE,
											&pFileReadHandle,
											NULL)) != META_SUCCESS)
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
							 META_CONTEXT_FILE      contextBuffer,
							 unsigned int			contextFile,
							 XBOOL					bIsAux,
							 const void			   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	dataLength,
							 int					moreToCome)
{
	META_DEBUG_DEFINE_FUNC("MetaWriteFile");

	META_STATUS				metaStatus;
	FILE_HANDLE 		   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#ifdef META_ALIGN_TEST
	XI64					segment64;
	XI64					temp64;
	uint32_t				*pRecordSegmentSize;
#endif
	UNUSED_ARGUMENT(hex64Buffer);
#endif
	/*
	  Get File Handles and spec, returning failure status on error or if the
	  file isn't open for writing.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle,
											  contextBuffer,
											  contextFile,
											  bIsAux,
											  &pFileWriteHandle,
											  fileSpec)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3(
			"MetaWriteFile: getFileMasterHandleSpec failed. masterConHandle: 0x%lx, "
			"contextBuffer: %d, contextFile: %u",
			masterConHandle,
			contextBuffer,
			contextFile);
		META_ASSERT;
		return(metaStatus);
	}
	if ((*pFileWriteHandle) == NULL_FILE_HANDLE)
	{
		META_PRINT_FATAL_4(
					  "MetaWriteFile(con=0x%lx,buf=%u, fil=%u): %s isn't open for write!",
					  masterConHandle,
					  contextBuffer,
					  contextFile,
					  fileSpec);
		META_ASSERT;
		return(META_FAIL_FILE_NOT_OPEN);
	}

#if (!defined META_NON_DEBUG) && (defined META_ALIGN_TEST)

	if (bIsAux == XFALSE)
	{
		metaStatus = MetaParGetParameter (META_PARAMS_TYPE_RECORD_SEGMENT_SIZE, (void**)&pRecordSegmentSize);
		if (metaStatus != META_SUCCESS)
		{
			return (metaStatus);
		}

		/* in order to check if modulo (%) == 0, we divide by segment
			and multiply by segemnt and expect to receive the same size */
		XI64SetLong(&segment64, 0, *pRecordSegmentSize);
		XI64Div(&temp64, &fileOffset, &segment64);
		XI64Mul(&temp64, &temp64, &segment64);

		if (!XI64Equal(&temp64, &fileOffset))
		{
			META_PRINT_ERROR_5(
				"Trying to write at %s, which is not segment aligned [%d] (masterConHandle: 0x%lx, "
				"contextBuffer: %d, contextFile: %u)",
				MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				*pRecordSegmentSize,
				masterConHandle,
				contextBuffer,
				contextFile);
		}
	}
#endif

	/* Go to the requested position in the file. */
	if ((metaStatus = seekFile(*pFileWriteHandle, fileOffset, fileSpec)) != META_SUCCESS)
	{
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_WRITE;
		}

		META_PRINT_FATAL_3(
			"MetaWriteFile: seekFile failed. masterConHandle: 0x%lx, "
			"contextBuffer: %d, contextFile: %u",
			masterConHandle,
			contextBuffer,
			contextFile);
		META_ASSERT;

		return(metaStatus);
	}

	/*
	  Write the data.
	 */
	if ((metaStatus = writeFile(*pFileWriteHandle, fileSpec, pData, dataLength)) != META_SUCCESS)
	{
		META_PRINT_FATAL_3(
			"MetaWriteFile: writeFile failed. masterConHandle: 0x%lx, "
			"contextBuffer: %d, contextFile: %u",
			masterConHandle,
			contextBuffer,
			contextFile);
		META_ASSERT;

		return(metaStatus);
	}
	META_PRINT_DEBUG_8(
				  "MetaWrFil(c=0x%lx,b=%u, f=%u, isAux=%s): 0x%04lx at %s, %s%s",
				  masterConHandle,
				  contextBuffer,
				  contextFile,
				  (bIsAux == XTRUE)?"XTRUE":"XFALSE",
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
			META_PRINT_FATAL_6(
						  "MetaWriteFile(con=0x%lx, buf=%u, fil=%u): MetaFsFlush %s failed, status = %s [%d]",
						  masterConHandle,
						  contextBuffer,
						  contextFile,
						  fileSpec,
						  MetaUtlStatusToString(metaStatus),
						  metaStatus);
			return metaStatus;
		}
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaReadFile	(META_CONTEXT			playConHandle,
							 META_CONTEXT_FILE      contextBuffer,
							 unsigned int			contextFile,
							 XBOOL					bIsAux,
							 void				   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	requestedLength,
							 META_FILE_RW_LENGTH   *pActualLength)
{
	META_DEBUG_DEFINE_FUNC("MetaReadFile");

	META_STATUS				metaStatus;
	FILE_HANDLE 		   *pFileReadHandle;
	FILE_HANDLE				fileReadHandle;
	FILE_HANDLE 		   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
#endif
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;


	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFilePlayHandleSpec(playConHandle,
											contextBuffer,
											contextFile,
											bIsAux,
											&pFileReadHandle,
											fileSpec)) != META_SUCCESS)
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
													  contextBuffer,
													  contextFile,
													  bIsAux,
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
				META_PRINT_FATAL_5(
					"MetaReadFile(con=0x%lx,buf=%u, fil=%u, isAux=%s) with play con. of master con.: %s isn't open!",
					playConHandle,
					contextBuffer,
					contextFile,
					(bIsAux == XTRUE)?"XTRUE":"XFALSE",
					fileSpec);

				META_ASSERT;

				return(META_FAIL_FILE_NOT_OPEN);
			}

			fileReadHandle = *pFileWriteHandle;
		}
		else
		{
			META_PRINT_FATAL_4(
						  "MetaReadFile(con=0x%lx,buf=%u,fil=%u): %s isn't open!",
						  playConHandle,
						  contextBuffer,
						  contextFile,
						  fileSpec);
			META_ASSERT;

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
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_READ;
		}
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
		META_PRINT_TRACE_8(
					  "MetaPlRdFil(c=0x%lx,b=%u,f=%u,aux=%s): 0x%04x/0x%04x at %s, %s",
					  playConHandle,
					  contextBuffer,
					  contextFile,
					  (bIsAux == XTRUE)?"XTRUE":"XFALSE",
					  *pActualLength,
					  requestedLength,
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  fileSpec);
	}
	else
	{
		META_PRINT_TRACE_7(
					  "MetaPlRdFil(c=0x%lx,b=%u,f=%u,aux=%s): 0x%04x        at %s, %s",
					  playConHandle,
					  contextBuffer,
					  contextFile,
					  (bIsAux == XTRUE)?"XTRUE":"XFALSE",
					  requestedLength,
					  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
					  fileSpec);
	}

	return(META_SUCCESS);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaCloseWriteFile	(META_CONTEXT		  masterConHandle,
								 META_CONTEXT_FILE    contextBuffer,
								 unsigned int		  contextFile,
								 XBOOL				  bIsAux)
{
	META_DEBUG_DEFINE_FUNC("MetaCloseWriteFile");

	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;

	META_PRINT_DEBUG_4(
				  "MetaCloseWriteFile(con=0x%lx, buf=%u, file=%u, isAux=%s) ...",
				  masterConHandle,
				  contextBuffer,
				  contextFile,
				  (bIsAux == XTRUE)?"XTRUE":"XFALSE");

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle,
											  contextBuffer,
											  contextFile,
											  bIsAux,
											  &pFileWriteHandle,
											  fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	metaStatus = closeFile(fileSpec, pFileWriteHandle);

	if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
	{
		metaStatus = META_FAIL_DISK_WRITE;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaCloseReadFile	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextBuffer,
								 unsigned int			contextFile,
								 XBOOL					bIsAux)
{
	META_DEBUG_DEFINE_FUNC("MetaCloseReadFile");

	META_STATUS				metaStatus;
	FILE_HANDLE			   *pFileReadHandle;
	DIRECTORY_PATH			fileSpec;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_PRINT_DEBUG_4(
				  "MetaCloseReadFile(con=0x%lx, buf=%u, file=%u, isAux=%s) ...",
				  playConHandle,
				  contextBuffer,
				  contextFile,
				  (bIsAux == XTRUE)?"XTRUE":"XFALSE");

	/*
	  Get File Handles and spec, returning failure status on error.
	 */
	if ((metaStatus = getFilePlayHandleSpec(playConHandle,
										    contextBuffer,
											contextFile,
											bIsAux,
											&pFileReadHandle,
											fileSpec)) != META_SUCCESS)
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
	metaStatus = closeFile(fileSpec, pFileReadHandle);

	if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
	{
		metaStatus = META_FAIL_DISK_READ;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaFilesRecordClose	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaFilesRecordClose");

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
			META_PRINT_FATAL_3(
				"MetaFilesRecordClose(con=0x%lx): File [pfHandle= 0x%p] %u still open for w!",
				masterConHandle,
				pFileWriteHandle,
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
	META_DEBUG_DEFINE_FUNC("MetaFilesPlayClose");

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
			META_PRINT_FATAL_2( "MetaFilesPlayClose(con=0x%lx): File %u still open for r!",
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
							 META_CONTEXT_FILE		contextBuffer,
							 unsigned int			contextFile)
{
	META_STATUS				metaStatus;
	DIRECTORY_PATH			fileSpec;

	/*
	  Get File spec, returning failure status on error.
	 */
	if ((metaStatus = getFileMasterHandleSpec(masterConHandle,
											  contextBuffer,
											  contextFile,
											  XFALSE,
											  NULL,
											  fileSpec)) != META_SUCCESS)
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
#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaMoveFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 unsigned int			contextFile)
{
	META_DEBUG_DEFINE_FUNC("MetaMoveFile");

	META_STATUS					metaStatus;
	FILE_HANDLE				   *pSrcWriteHandle;
	FILE_HANDLE				   *pDestWriteHandle;
	DIRECTORY_PATH				sourceSpec;
	DIRECTORY_PATH				destSpec;

	META_PRINT_DEBUG_3( "MetaMoveFile (con=0x%lx->%u, file=%u) ...",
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
		META_PRINT_FATAL_2( "MetaMoveFile(con=0x%lx, file=%u): Source File not opened!",
					  srcMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The destination file must not be opened for write
	 */
	if(*pDestWriteHandle != NULL_FILE_HANDLE)
	{
		META_PRINT_FATAL_2( "MetaMoveFile(con=0x%lx, file=%u): Destination File already opened!",
					  dstMstrConHandle,
					  contextFile);
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	/*
	  Closing the File for writing
	 */
	if ((metaStatus = closeFile(sourceSpec, pSrcWriteHandle)) != META_SUCCESS)
	{
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_WRITE;
		}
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
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_WRITE;
		}
		return(metaStatus);
	}

	/*
	  Open the Destination File for writing.
	 */
	if ((metaStatus = openFile(destSpec, META_ACCESS_MODE_APPEND, pDestWriteHandle)) != META_SUCCESS)
	{
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_WRITE;
		}
	}

	return(META_SUCCESS);
}
#endif
#endif

/*===========================================================================*/
META_STATUS MetaFilesGetMasterContext	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT		   *pMasterConHandle)
{
	FILES_MASTER_CONTEXT   *pMasterContext;
	char				   *dirPath;

	dirPath = (char *) directoryHandle;

	for (pMasterContext = &FilesMasterCon[0];
		 pMasterContext < &FilesMasterCon[*PMaxContexts];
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
			  (strstr(pMasterContext->dirPath, Slash) == (pMasterContext->dirPath + strlen(dirPath))))))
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
META_STATUS MetaDeleteNewFileByDir(META_FILE_DIR   directoryHandle,
								   unsigned int    contextBuffer)
{
	char				match_pattern[FILE_TYPE_LENGTH + 1 + 1]; /* "*" = 1. '/0' = 1 */

	/* The match_pattern should be "*.etn" */
	match_pattern[0] = '*';
	getFileTypeByConBuffer(contextBuffer, &(match_pattern[1]));
	match_pattern[5] = '\0';

	return MetaFsEnumerate(
		(char *) directoryHandle,
		META_FS_MATCH_FILES,
		match_pattern,
		1,
		fnDeleteFileNotify);
}
/*===========================================================================*/
META_STATUS MetaDeleteFileByDir(META_FILE_DIR			directoryHandle,
								META_CONTEXT_FILE		contextBuffer,
								unsigned int			contextFile)
{
	META_DEBUG_DEFINE_FUNC("MetaDeleteFileByDir");

	META_STATUS				metaStatus;
	DIRECTORY_PATH			updatedDirPath;
	char				   *dirPath;
	XBOOL					bIsDirectory;
	char				    fileType[FILE_TYPE_LENGTH+1];
	char					fileName[FILE_NAME_LENGTH+1];

	metaStatus = META_SUCCESS;
	dirPath = (char *) directoryHandle;

	META_PRINT_DEBUG_2(
				  "calling MetaDeleteFileByDir(dir=%s, file=%u)",
				  (char*)directoryHandle,
				  contextFile);

	metaStatus = validateDir(dirPath, &bIsDirectory);

	if(metaStatus == META_SUCCESS)
	{
		/************** CURRENTLY WE DON'T ASSUME FLAT FS ****************/
		if (   (metaStatus == META_SUCCESS)
			&& (bIsDirectory == XFALSE)
			)
		{
			META_PRINT_FATAL_1(
				"MetaDeleteFileByDir: given dir=%s is not directory",
				dirPath);

			metaStatus = META_FAILURE;
		}
	}
	else /* validateDir failed */
	{
		  META_PRINT_ERROR_2(
						"Error in MetaDeleteFileByDir:  validateDir returned "
						"%d (dir=%s) ...",
						metaStatus,
						dirPath);
	}

	if (metaStatus == META_SUCCESS)
	{
		memset(fileType, 0, FILE_TYPE_LENGTH+1);
		memset(fileName, 0, FILE_NAME_LENGTH+1);

		strcpy(updatedDirPath, dirPath);
		strcat(updatedDirPath, Slash);

		/************* We assume this is NEW format!!!!! *****************/
		getFileTypeByConBuffer(contextBuffer, fileType);
		getNewFileName(contextBuffer, contextFile, fileType, fileName);
		strcat(updatedDirPath, fileName);

		metaStatus = deleteFile(updatedDirPath);
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaSeekFile(META_CONTEXT			playConHandle,
						 META_CONTEXT_FILE		contextBuffer,
						 unsigned int			contextFile,
						 META_FILE_OFF			fileOffset,
						 XBOOL					bIsAux)
{
	META_DEBUG_DEFINE_FUNC("MetaSeekFile");

	META_STATUS				metaStatus;
	FILE_HANDLE 		   *pFileReadHandle;
	FILE_HANDLE	     	   *pFileWriteHandle;
	DIRECTORY_PATH			fileSpec;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	XBOOL					bShouldCallSeek;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_3( "MetaSeekFile(con=0x%lx offset=%s, isAux=%s)",
				  playConHandle,
				  MetaUtlXi64ToHex(fileOffset, hex64Buffer),
				  (bIsAux == XTRUE)?"XTRUE":"XFALSE");

	bShouldCallSeek = XTRUE;

	metaStatus = getFilePlayHandleSpec(playConHandle,
									   contextBuffer,
									   contextFile,
									   bIsAux,
									   &pFileReadHandle,
									   fileSpec);
	if (metaStatus == META_SUCCESS)
		{
		metaStatus = MetaUtlGetPlayContextInfo(playConHandle,
											   &playConInfo);
			}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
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
												 contextBuffer,
												 contextFile,
												 bIsAux,
												 &pFileWriteHandle,
												 NULL);

			if (   (metaStatus == META_SUCCESS)
				&& (   ((*pFileReadHandle) == NULL_FILE_HANDLE)
					|| ((*pFileReadHandle) == (*pFileWriteHandle))
				   )
			   )
			{
				META_PRINT_DEBUG_0(
					"MetaSeekFile: minimal playback - no need to seek");
				bShouldCallSeek = XFALSE;
			}
		}
		else if ((*pFileReadHandle) == NULL_FILE_HANDLE)
		{
			META_PRINT_ERROR_0(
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
		META_PRINT_DEBUG_0(
				"MetaSeekFile: seekFile was called ");

		/* this function is only called from updatePlayBuffersBeforeTruncate
		so if there is a disk error, it is a read error */
		if (metaStatus == META_FAIL_FS_HARDWARE_ERROR)
		{
			metaStatus = META_FAIL_DISK_READ;
		}
	}

	return(metaStatus);
}

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaBackupFile(META_CONTEXT			masterConHandle,
						   META_CONTEXT_FILE    srcContextBuffer,
						   unsigned int			srcContextFile,
						   META_CONTEXT_FILE    dstContextBuffer,
						   unsigned int			dstContextFile)
{
	META_DEBUG_DEFINE_FUNC("MetaBackupFile");


	META_STATUS				metaStatus;
	FILE_HANDLE			   *pSrcWriteHandle;
	FILE_HANDLE			   *pDestWriteHandle;
	DIRECTORY_PATH			srcFileSpec;
	DIRECTORY_PATH			dstFileSpec;


	META_PRINT_DEBUG_5(
		         "MetaBackupFile(con=%lu, src=(%d, %d) dest=(%d %d)",
				 masterConHandle,
				 srcContextBuffer,
				 srcContextFile,
				 dstContextBuffer,
				 dstContextFile);

	metaStatus = META_SUCCESS;

	/*
	  Get File specs to get ready for renaming file
	 */
	if (metaStatus == META_SUCCESS)
	{
	   metaStatus = getFileMasterHandleSpec(masterConHandle,
											srcContextBuffer,
											srcContextFile,
											XFALSE,
											&pSrcWriteHandle,
											srcFileSpec);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getFileMasterHandleSpec(masterConHandle,
											 dstContextBuffer,
											 dstContextFile,
											 XFALSE,
											 &pDestWriteHandle,
											 dstFileSpec);
	}


	/*
	  The source and destination files must not be opened for write
	 */
	if (metaStatus == META_SUCCESS)
	{
		if((*pSrcWriteHandle != NULL_FILE_HANDLE) || (*pDestWriteHandle != NULL_FILE_HANDLE))
		{
			META_PRINT_ERROR_2( "MetaBackupFile(con=%lx): %s File already opened!",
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
		/*
		  delete the destination file, can fail, ignore errors
		  To prevent noise in log, deleteFile routine deletes the destination file if it exists.
		*/
		deleteFile(dstFileSpec);

		/* rename the old file to new file */
	    if ((metaStatus = renameFile(srcFileSpec, dstFileSpec)) != META_SUCCESS)
		{
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
	}

	META_PRINT_DEBUG_2( "MetaBackupFile(con=%lu), status=%d\n",
				masterConHandle, metaStatus);

    return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaRecoverFileByDir(META_FILE_DIR			directoryHandle,
								 META_CONTEXT_FILE		srcContextBuffer,
							     unsigned int			srcContextFile,
							     META_CONTEXT_FILE		dstContextBuffer,
							     unsigned int			dstContextFile)
{
	META_DEBUG_DEFINE_FUNC("MetaRecoverFileByDir");

    META_STATUS         metaStatus;
    char               *dirPath;
	DIRECTORY_PATH      srcFileFullName;
    DIRECTORY_PATH      destFileFullName;
    XBOOL				bIsDirectory;
	char				srcFileType[FILE_TYPE_LENGTH+1];
	char				srcFileName[FILE_NAME_LENGTH+1];
	char				dstFileType[FILE_TYPE_LENGTH+1];
	char				dstFileName[FILE_NAME_LENGTH+1];

	dirPath = (char *) directoryHandle;
	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_5(
		"MetaRecoverFileByDir: dir=%s, src=(%u %u), dest=(%u %u)",
		dirPath,
		srcContextBuffer,
		srcContextFile,
		dstContextBuffer,
		dstContextFile);

    metaStatus = validateDir (dirPath, &bIsDirectory);

	/************** CURRENTLY WE DON'T ASSUME FLAT FS ****************/
	if (   (metaStatus == META_SUCCESS)
		&& (bIsDirectory == XFALSE)
		)
	{
		META_PRINT_FATAL_1(
			"MetaRecoverFileByDir: given dir=%s is not directory",
			dirPath);

		metaStatus = META_FAILURE;
	}

	if (metaStatus == META_SUCCESS)
	{
		memset(srcFileType, 0, FILE_TYPE_LENGTH+1);
		memset(srcFileName, 0, FILE_NAME_LENGTH+1);
		memset(dstFileType, 0, FILE_TYPE_LENGTH+1);
		memset(dstFileName, 0, FILE_NAME_LENGTH+1);

		strcpy(srcFileFullName, dirPath);
		strcat(srcFileFullName, Slash);

		strcpy(destFileFullName, srcFileFullName);

		/************* We assume this is NEW format!!!!! *****************/
		getFileTypeByConBuffer(srcContextBuffer, srcFileType);
		getNewFileName(srcContextBuffer, srcContextFile, srcFileType, srcFileName);
		strcat(srcFileFullName, srcFileName);

		getFileTypeByConBuffer(dstContextBuffer, dstFileType);
		getNewFileName(dstContextBuffer, dstContextFile, dstFileType, dstFileName);
		strcat(destFileFullName, dstFileName);

		/* delete the old new file, can fail, ignore errors*/
		deleteFile(destFileFullName);

		/* rename the old file to new file */
		metaStatus = renameFile(srcFileFullName, destFileFullName);

		if (metaStatus != META_SUCCESS)
		{
			metaStatus = META_FAIL_FILE_SYSTEM;
		}
		else
		{
			META_PRINT_DEBUG_2(
						 "MetaRecoverFileByDir renamed %s to %s",
						 srcFileName,
						 dstFileName);
		}
	}

	return (metaStatus);
}
#endif
/*===========================================================================*/
META_STATUS MetaValidateFile(	META_CONTEXT			masterConHandle,
							 	META_CONTEXT_FILE		contextBuffer,
							 	unsigned int			contextFile,
								XBOOL					*pbFileExists)
{
	Nboolean		bIsDir;
	DIRECTORY_PATH	fileSpec;
	META_STATUS		metaStatus;

	metaStatus = getFileMasterHandleSpec(masterConHandle,
												  contextBuffer,
												  contextFile,
												  XFALSE,
												  NULL,
												  fileSpec);

	if(metaStatus == META_SUCCESS)
	{
		if (MetaFsIsDir((const char*)fileSpec,&bIsDir) == META_SUCCESS)
		{
			*pbFileExists = XTRUE;
		}
		else
		{
			*pbFileExists = XFALSE;
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaGetShrecPath(META_CONTEXT			masterConHandle,
							 	 char					*shrecPath)
{
	META_STATUS		metaStatus;
	FILES_MASTER_CONTEXT	  *pMasterContext;

	metaStatus = getMasterContext(masterConHandle,
								  &pMasterContext);

	if(META_SUCCESS == metaStatus)
	{
		strcpy(shrecPath, pMasterContext->dirPath);
	}

	return metaStatus;
}
/*===========================================================================*/
META_STATUS MetaFilIsMultipleFileFormat(META_CONTEXT			masterConHandle,
								        XBOOL				   *bIsMultipleFileFormat)
{
	META_DEBUG_DEFINE_FUNC("MetaFilIsMultipleFileFormat");

	FILES_MASTER_CONTEXT   *pMasterContext;
	DIRECTORY_PATH			fileSpec;
	META_STATUS				metaStatus;
	char				    fileType[FILE_TYPE_LENGTH+1];

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (metaStatus == META_SUCCESS)
	{
        /* We check if the primary index file in old format exist */
		strcpy(fileSpec, pMasterContext->dirPath);
		strcat(fileSpec, OldPrefixFileName);

		metaStatus = getOldFileType	(META_BUFFER_FILE_NUM(META_INDEX_FILE,1),
									 NULL,
								     pMasterContext->dirPath,
									 fileType);
		strcat(fileSpec,fileType);


		metaStatus = MetaFsStat(fileSpec, NULL, NULL);
		if (metaStatus == META_SUCCESS)
		{
			*bIsMultipleFileFormat = XFALSE;
		}
		else if(metaStatus == META_FAIL_FILE_NOT_FOUND)
		{
			*bIsMultipleFileFormat = XTRUE;
			metaStatus = META_SUCCESS;
		}
	}

	META_PRINT_DEBUG_3(
		"MetaFilIsMultipleFileFormat masterConHandle =  0x%lx bIsMultipleFileFormat = %s "
		"metaStatus = %s",
		masterConHandle,
		(*bIsMultipleFileFormat==XTRUE)? "TRUE" : "XFALSE",
		MetaUtlStatusToString(metaStatus));


	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaGetFileName(META_CONTEXT		masterConHandle,
							META_CONTEXT_FILE	contextBuffer,
							unsigned int		contextFile,
							char				*pFileName)
{
	META_DEBUG_DEFINE_FUNC("MetaGetFileName");

	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT	*pMasterContext;
	char					fileType[FILE_TYPE_LENGTH+1];

	META_PRINT_DEBUG_3( "(con=0x%lx, buf=%d, file=%u)",
						masterConHandle,
						contextBuffer,
						contextFile);

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (metaStatus == META_SUCCESS)
	{
		memset(fileType, 0, FILE_TYPE_LENGTH+1);
		memset(pFileName, 0, FILE_NAME_LENGTH+1);

		metaStatus = getFileName(pMasterContext,
							 contextBuffer,
							 contextFile,
							 NULL,
							 fileType,
							 pFileName);
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaFileCopyFile(
					char		*srcFilePathAndName,
					char		*destFilePathAndName,
					void		*pCopyBuffer,
					XULONG		bufferLen)
{

	META_DEBUG_DEFINE_FUNC("MetaFileCopyFile");

	FILE_HANDLE					fileReadHandle;
	FILE_HANDLE					fileWriteHandle;
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	META_FILE_OFF				fileLength64;
	XULONG						srcFileLength;
	XLONG						tmpHigh;
	XULONG						bytesToRead;
	XULONG						readBytes;
	XULONG						maxReadLen;
	XBOOL						bReadFileOpen;
	XBOOL						bWriteFileOpen;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	fileReadHandle	= NULL_FILE_HANDLE;
	fileWriteHandle	= NULL_FILE_HANDLE;
	bReadFileOpen	= XFALSE;
	bWriteFileOpen	= XFALSE;

	META_PRINT_DEBUG_3 ("src file = %s, dest file = %s, buffer length = %lu",
		srcFilePathAndName,
		destFilePathAndName,
		bufferLen);


	metaStatus = openFile(srcFilePathAndName, META_ACCESS_MODE_READ, &fileReadHandle);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3 ("openFile of src file failed. src file = %s, dest file = %s, buffer length = %lu",
			srcFilePathAndName,
			destFilePathAndName,
			bufferLen);
	}

	if (metaStatus == META_SUCCESS)
	{
		bReadFileOpen	= XTRUE;
		metaStatus = openFile(destFilePathAndName, META_ACCESS_MODE_CREATE, &fileWriteHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_3 ("openFile of dest file failed. src file = %s, dest file = %s, buffer length = %lu",
				srcFilePathAndName,
				destFilePathAndName,
				bufferLen);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		bWriteFileOpen	= XTRUE;
		metaStatus = MetaGetFileLengthByName(srcFilePathAndName, &fileLength64);

		if (metaStatus == META_SUCCESS)
		{
			XI64GetLong(&fileLength64, &tmpHigh, &srcFileLength);
			/* don't try to write to the backup if the src is an empty file */
			if (srcFileLength == 0)
			{
				META_PRINT_WARN_1(
					"Src file [%s] is empty",
					srcFilePathAndName);
			}
			if (tmpHigh != 0)
			{
				META_PRINT_ERROR_2(
					"Bad file, invalide File Length=%s. (file=%s)",
					  MetaUtlXi64ToHex(fileLength64, hex64Buffer),
					  srcFilePathAndName);

				metaStatus = META_FAILURE;
			}
		}
		else
		{
			META_PRINT_ERROR_3(
				"MetaGetFileLengthByName failed, file %s, status %s [%d]",
				  srcFilePathAndName,
				  MetaUtlStatusToString(metaStatus),
				  metaStatus);
		}
	}

	bytesToRead = srcFileLength;
	while	(	(metaStatus == META_SUCCESS)
			&&	(bytesToRead > 0))
	{
		if (bytesToRead > bufferLen)
		{
			maxReadLen = bufferLen;
		}
		else
		{
			maxReadLen = bytesToRead;
		}

		metaStatus = readFile(fileReadHandle, srcFilePathAndName, pCopyBuffer, maxReadLen, &readBytes);

		if (metaStatus == META_SUCCESS)
		{
			bytesToRead -= readBytes;
			metaStatus = writeFile(fileWriteHandle, destFilePathAndName, pCopyBuffer, readBytes);
		}
	}

	if (bReadFileOpen == XTRUE)
	{
		tempStatus = closeFile(srcFilePathAndName, &fileReadHandle);
		if ((tempStatus != META_SUCCESS) && (metaStatus == META_SUCCESS))
		{
			metaStatus = tempStatus;

			META_PRINT_ERROR_3(
				"closeFile failed, file %s, status %s [%d]",
				  srcFilePathAndName,
				  MetaUtlStatusToString(metaStatus),
				  metaStatus);
		}
	}

	if (bWriteFileOpen == XTRUE)
	{
		tempStatus = closeFile(destFilePathAndName, &fileWriteHandle);
		if ((tempStatus != META_SUCCESS) && (metaStatus == META_SUCCESS))
		{
			metaStatus = tempStatus;

			META_PRINT_ERROR_3(
				"closeFile failed, file %s, status %s [%d]",
				  destFilePathAndName,
				  MetaUtlStatusToString(metaStatus),
				  metaStatus);
		}
	}

	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaFileGetLegacyFileName(	char				*pDirPath,
									unsigned int		contextFile,
									char				*pFileName)
{
	META_DEBUG_DEFINE_FUNC("MetaFileGetLegacyFileName");

	META_STATUS				metaStatus;
	char					fileType[FILE_TYPE_LENGTH+1];
	DIRECTORY_PATH			fileSpec;

	memset(fileType, 0, FILE_TYPE_LENGTH+1);
	memset(pFileName, 0, FILE_NAME_LENGTH+1);

	metaStatus = getOldFileType(contextFile,
								NULL,
								pDirPath, /* for debug only */
								fileType);
	META_GO(metaStatus == META_SUCCESS);

	strcpy(pFileName, OldPrefixFileName);
	strcat(pFileName, fileType);

	/* check if the file exist */
	strcpy(fileSpec, pDirPath);
	strcat(fileSpec, pFileName);
	metaStatus = MetaFsStat(fileSpec, NULL, NULL);

META_EXIT_POINT:
	META_PRINT_DEBUG_5( "fileName =%s, status=%s [%d], (dir=%s, file=%u)",
						fileSpec,
						MetaUtlStatusToString(metaStatus),
						metaStatus,
						pDirPath,
						contextFile);

	if ((metaStatus != META_SUCCESS) && (metaStatus != META_FAIL_FILE_NOT_FOUND))
	{
		META_PRINT_ERROR_4(	"failed. dir=%s, file=%u. status=%s [%u]",
							pDirPath,
							contextFile,
							MetaUtlStatusToString(metaStatus),
							metaStatus);
	}
	return(metaStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/

static META_STATUS createDir (META_FILE_DIR			directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("createDir");

	META_STATUS				metaStatus;
	char				   *dirPath;
	Nboolean				dirExist;

	metaStatus = META_SUCCESS;
	/*
	  Check whether the file/directory exists; if not, create it as a directory.
	 */
	dirPath = (char *) directoryHandle;
	metaStatus = MetaFsIsDir(dirPath, &dirExist);
	if (metaStatus != META_SUCCESS)
	{
		metaStatus = MetaFsMkDir(dirPath);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_3( "MetaFsMkDir %s failed, return statut = %s [%d]",
						  dirPath,
						  MetaUtlStatusToString(metaStatus),
						  metaStatus);
		}
	}
	else
	{
		META_PRINT_DEBUG_1 ("dir %s already exist", dirPath);
		metaStatus = META_FAIL_ALREADY_EXIST;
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
 * The file is opened using the caller-specified FS flags ("access modes").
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
							 META_ACCESS_MODE			accessModes,
							 FILE_HANDLE			   *pFileHandle)
{
	META_DEBUG_DEFINE_FUNC("openFile");

	META_STATUS				metaStatus;
	XI64					fileLength64;

	/*
	  If the file's already open, report an error and return.
	 */
	if (*pFileHandle != NULL_FILE_HANDLE)
	{
		META_PRINT_FATAL_3(
					   "meta_fil openFile(%s, modes 0x%08x, pfHandle[0x%p]):"
					   " File already open!",
					  fileSpec,
					  accessModes,
					  pFileHandle);

		META_ASSERT;
		return(META_FAIL_FILE_ALREADY_OPEN);
	}

	/*
	  Open the file, returning error status on failure..
	 */
	XI64SetLong(&fileLength64, 0, 0);
	metaStatus = MetaFsOpen(fileSpec, accessModes, &fileLength64, pFileHandle);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_4( "MetaFsOpen(%s, modes 0x%08x) failed. stsus= %s [%d]",
					  fileSpec,
					  accessModes,
					  MetaUtlStatusToString(metaStatus),
					  metaStatus);

		return metaStatus;
	}

	META_PRINT_DEBUG_3(
				   "MetaFsOpen(%s, modes 0x%08x, pfHandle[0x%p]): File opened.",
				  fileSpec,
				  accessModes,
				  pFileHandle);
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
	META_DEBUG_DEFINE_FUNC("closeFile");

	META_STATUS				metaStatus;

	/*
	  If the file isn't open, report an error and return.
	 */
	if (*pFileHandle == NULL_FILE_HANDLE)
	{
		META_PRINT_FATAL_2(
					   "meta_fil closeFile(  Name[%s] , pfHandle[0x%p]  ): File isn't open!",
					   fileSpec,
					   pFileHandle);
		META_ASSERT;
		return(META_FAIL_FILE_NOT_OPEN);
	}

	/*
	  The file is open, so try to close it.
	 */
	metaStatus = MetaFsClose(*pFileHandle);
	if (metaStatus == META_SUCCESS)
	{
	 	META_PRINT_DEBUG_2(
					 "MetaFsClose(%s , pfHandle[0x%p])",
			 		 fileSpec,
			 		 pFileHandle);
	}
	else
	{
		META_PRINT_FATAL_3( "MetaFsClose(%s) failed: stsus= %s [%d]",
						fileSpec,
						MetaUtlStatusToString(metaStatus),
						metaStatus);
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
	META_DEBUG_DEFINE_FUNC("truncateWriteFile");

	META_STATUS 				metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	/*
	  Set the file length, returning error status on failure.
	 */
	metaStatus= MetaFsSetSize(fileWriteHandle, &fileLength);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_4( "truncateWriteFile (%s): MetaFsSetSize to %s failed, status = %s [%d]",
					 fileSpec,
					 MetaUtlXi64ToHex(fileLength, hex64Buffer),
					 MetaUtlStatusToString(metaStatus),
					 metaStatus);
	}
	else
	{
		META_PRINT_DEBUG_2( "truncateWriteFile(%s): Size now %s.",
				  fileSpec,
				  MetaUtlXi64ToHex(fileLength, hex64Buffer));
	}

	return metaStatus;
}
#endif

#ifndef META_BUILD_HN_CLIENT
#ifdef META_BUILD_LEGACY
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
	META_DEBUG_DEFINE_FUNC("divideWriteFile");

	META_STATUS					metaStatus;
	long						clusterSize;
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
		META_PRINT_FATAL_3( "MetaFsStat (%s) failed, status = %s [%d]",
					  sourceSpec,
					  MetaUtlStatusToString(metaStatus),
					  metaStatus);

		return metaStatus;
	}
	if (clusterSize <= 0)
	{
		META_PRINT_FATAL_2( "divideWriteFile: %s cluster = 0x%08x!",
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
		META_PRINT_DEBUG_2( "divideWriteFile: %s cluster 0x%08x, so no cut.",
					  sourceSpec,
					  clusterSize);
		return(META_SUCCESS);
	}

	/*
	  If the Divide Point is beyond the first cluster, convert it to a disk
	  sector offset and Divide!.
	 */
	META_PRINT_DEBUG_3( "divideWriteFile: %s clst 0x%08x, cut %s.",
				  sourceSpec,
				  clusterSize,
				  MetaUtlXi64ToHex(requestSourceCut, hex64Buffer));
	XI64ShiftR(&requestSourceCut, &requestSourceCut, 9);
	XI64GetLong(&requestSourceCut, &tmpHigh, &cutSector);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_1( "cutSector: Invalid sector count %s!",
					  MetaUtlXi64ToHex(requestSourceCut, hex64Buffer));
		return(META_FAIL_INTERNAL);
	}
	metaStatus = MetaFsFileDivide(sourceWriteHandle, cutSector, destSpec);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_4( "divideWriteFile: MetaFsFileDivide %s -> %s failed, status = %s [%d]",
						sourceSpec,
						destSpec,
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		return metaStatus;
	}

	return(META_SUCCESS);
}
#endif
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
	META_DEBUG_DEFINE_FUNC("deleteFile");

	META_STATUS				metaStatus;
	Nboolean				bIsDir;

	/*
	  Delete the file if it is exist, returning the appropriate status.
	 */
	if(MetaFsIsDir((const char*)fileSpec,&bIsDir) == META_SUCCESS)
	{
		metaStatus = MetaFsDelete(fileSpec);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_3(
							"meta_fil MetaFsDelete: File %s failed, , status = %s [%d]",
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

	META_PRINT_DEBUG_1( "meta_fil deleteFile: Deleted %s.",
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
	META_DEBUG_DEFINE_FUNC("renameFile");

	META_STATUS			metaStatus;

	metaStatus = MetaFsRename(oldSpec, newSpec);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_4( "meta_fil renameFile(%s -> %s): Failed, status = %s [%d]",
						oldSpec,
						newSpec,
						MetaUtlStatusToString(metaStatus),
						metaStatus);
		return metaStatus;
	}

	META_PRINT_DEBUG_2( "meta_fil renameFile: Renamed %s -> %s.",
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
	META_DEBUG_DEFINE_FUNC("writeFile");

	META_STATUS			metaStatus;
	int					bytesWritten;

	META_PRINT_TRACE_3 ( "MetaFsWrite [fileWriteHandle=0x%lx] 0x%04x bytes to %s",
					  fileWriteHandle,
					  dataLength,
					  fileSpec);

	metaStatus = MetaFsWrite(fileWriteHandle, (char *) pData, (int) dataLength, &bytesWritten);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_4( "writeFile: MetaFsWrite 0x%04lx bytes to %s failed, status = %s [%d]",
						dataLength,
						fileSpec,
						MetaUtlStatusToString(metaStatus),
						metaStatus);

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
	META_DEBUG_DEFINE_FUNC("readFile");

	META_STATUS			metaStatus;
	int					bytesRead;

	META_PRINT_TRACE_3 ( "MetaFsRead [fileWriteHandle=0x%lx] 0x%04x bytes from %s",
					  fileHandle,
					  requestedLength,
					  fileSpec);

	/* Read the data. */
	metaStatus = MetaFsRead(fileHandle,	(char *) pData,	(int) requestedLength, &bytesRead);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_4( "readFile: MetaFsRead 0x%04lx from %s failed, status = %s [%d]",
						requestedLength,
						fileSpec,
						MetaUtlStatusToString(metaStatus),
						metaStatus);
		return(metaStatus);
	}

	/*
	  If we were expecting to read the maximum, return an error if we didn't.
	 */
	if (pActualLength == NULL)
	{
		if (bytesRead < (int) requestedLength)
		{
			META_PRINT_FATAL_3( "readFile: only 0x%04x/0x%04lx from %s!",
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
	META_DEBUG_DEFINE_FUNC("seekFile");

	META_STATUS				metaStatus;
	META_SEEK_MODE			seekOrigin;
	XI64					newOffset;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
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
		META_PRINT_FATAL_5( "seekFile: MetaFsSeek to %s(%u) of file %s failed, status = %s [%d]",
	                	MetaUtlXi64ToHex(fileOffset, hex64Buffer),
	   					seekOrigin,
						fileSpec,
						MetaUtlStatusToString(metaStatus),
						metaStatus);
		return metaStatus;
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
 * INPUTS
 *		playConHandle		Play Context number
 *		contextBuffer		type of Context Buffer
 *		contextFile			type of Context File
 *		bIsAux				whether it is an auxiliary file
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
static META_STATUS getFilePlayHandleSpec	(META_CONTEXT		playConHandle,
											 META_CONTEXT_FILE  contextBuffer,
											 unsigned int		contextFile,
											 XBOOL				bIsAux,
											 FILE_HANDLE	  **ppFileReadHandle,
											 DIRECTORY_PATH		fileSpec)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("getFilePlayHandleSpec");
#endif
	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT     *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	FILE_HANDLE			  **ppTempFileHandle;
	int						handleOffset;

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
											  contextBuffer,
											  contextFile,
											  bIsAux,
											  ppTempFileHandle,
											  fileSpec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Return a pointer to the appropriate Handles, if requested.
	  We assume there is odd and even files.
	  For legacy files this is true, primary and secondary file.
	  For new files, we assume that two mblocks are consecutive.
	  If it is an auxiliary file then we allow only one open auxiliary
	  file per context buffer.
	 */
	if (ppFileReadHandle != NULL)
	{
		if (bIsAux == XFALSE)
		{
			handleOffset = META_BUFFER_FILE_NUM(contextBuffer,
												contextFile & 0x1);
			*ppFileReadHandle = &pPlayContext->fileReadHandles[handleOffset];
		}
		else
		{
			*ppFileReadHandle = &pPlayContext->auxFileReadHandles[contextBuffer];
		}
	}

	META_PRINT_TRACE_5(
				 "getFilePlayHandleSpec con=0x%lx, contextBuffer=%d,"
 				 " contextFile=%d, bIsAux=%s, *ppFileReadHandle=0x%lx",
				 playConHandle,
				 contextBuffer,
				 contextFile,
				 (bIsAux== XTRUE?"XTRUE":"XFALSE"),
				 ((ppFileReadHandle == NULL) ? 0 : *ppFileReadHandle));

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
 * INPUTS
 *		masterConHandle		Master Context number
 *		contextBuffer		type of Context Buffer
 *		contextFile			type of Context File
 *		bIsAux				whether it is an auxiliary file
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
static META_STATUS getFileMasterHandleSpec	(META_CONTEXT		masterConHandle,
											 META_CONTEXT_FILE  contextBuffer,
											 unsigned int		contextFile,
											 XBOOL				bIsAux,
											 FILE_HANDLE	  **ppFileWriteHandle,
											 DIRECTORY_PATH		fileSpec)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("getFileMasterHandleSpec");
#endif

	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	char				    fileType[FILE_TYPE_LENGTH+1];
	char					fileName[FILE_NAME_LENGTH+1];
	int						handleOffset;

	/*
	  Get the Master Context, returning failure if the Handle is not valid.
	 */

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (metaStatus == META_SUCCESS)
	{
		memset(fileType, 0, FILE_TYPE_LENGTH+1);
		memset(fileName, 0, FILE_NAME_LENGTH+1);

		metaStatus = getFileName(pMasterContext,
								 contextBuffer,
								 contextFile,
								 ppFileWriteHandle,
								 fileType,
								 fileName);

	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Generate the file spec, if requested.  Take the Context's directory,
		  and concatenate the Context File's name
		 */
		if (fileSpec != NULL)
		{
			strcpy(fileSpec, pMasterContext->dirPath);
			strcat(fileSpec, fileName);
		}

		/*
		  Return a pointer to the appropriate Handles, if requested.
		  We assume there is odd and even files.
		  For legacy files this is true, primary and secondary file.
		  For new files, we assume that two mblocks are consecutive.
		  If it is an auxiliary file then we allow only one open auxiliary
		  file per context buffer.
		 */
		if (ppFileWriteHandle != NULL)
		{
			if (bIsAux == XFALSE)
			{
				handleOffset = META_BUFFER_FILE_NUM(contextBuffer,
													contextFile & 0x1);
				*ppFileWriteHandle = &pMasterContext->fileWriteHandles[handleOffset];
				META_PRINT_TRACE_3(
							 "getFileMasterHandleSpec: buf=%d,"
							 " file=%d, handleOffset=%d",
							 contextBuffer,
							 contextFile,
							 handleOffset);
			}
			else
			{
				*ppFileWriteHandle = &pMasterContext->auxFileWriteHandles[contextBuffer];
			}
		}
	}

	META_PRINT_TRACE_5(
				 "getFileMasterHandleSpec con=0x%lx, contextBuffer=%d,"
 				 " contextFile=%d, bIsAux=%s, *ppFileWriteHandle=0x%lx",
				 masterConHandle,
				 contextBuffer,
				 contextFile,
				 (bIsAux== XTRUE?"XTRUE":"XFALSE"),
				 ((ppFileWriteHandle == NULL) ? 0 : *ppFileWriteHandle));


	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * getFileName -- get the File's name
 *
 * If the specified file type never exists and File Handle were *not*
 * requested, the function returns META_FAIL_FILE_NOT_FOUND without printing an
 * error message.  For any other error, it returns an error status and prints a
 * message.
 *
 *
 * INPUTS
 *		pMasterContext
 *		contextBuffer		type of Context Buffer
 *		contextFile			type of Context File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if information is returned,
 *						META_FAIL_FILE_NOT_FOUND if file never exists and
 *							handles were not requested,
 *						other failure status otherwise
 *		ppFileHandle
 *		fileType		if not NULL, the file type
 *		pFileName
 *
 ******************************************************************************/
static META_STATUS getFileName	(FILES_MASTER_CONTEXT  *pMasterContext,
								 META_CONTEXT_FILE		contextBuffer,
								 unsigned int			contextFile,
								 FILE_HANDLE		  **ppFileHandle,
								 char				   *pFileType,
								 char				   *pFileName)
{
	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO		masterConInfo;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
											 XFALSE,
											 &masterConInfo);

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Either this is an old recording or this is new recording but the file
		  names are with old format
		*/
		if (   (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
		    || (   (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
			    && (IS_BUFFER_OLD_FORMAT(contextBuffer))
			   )
		   )
		{
			metaStatus = getOldFileType(contextFile,
										ppFileHandle,
										pMasterContext->dirPath,
										pFileType);

			if (metaStatus == META_SUCCESS)
			{
				strcpy(pFileName, OldPrefixFileName);
				strcat(pFileName, pFileType);
			}
		}
		else
		{
			/* The contextFile is the mblock number */
			getFileTypeByConBuffer(contextBuffer, pFileType);
			getNewFileName(contextBuffer, contextFile, pFileType, pFileName);
		}
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * getOldFileType -- get the File's type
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
static META_STATUS getOldFileType	(unsigned int			contextFile,
									 FILE_HANDLE		  **ppFileHandle,
									 char				   *pDirPath,
									 char				   *pFileType)
{
	META_DEBUG_DEFINE_FUNC("getOldFileType");

	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

	/*
	  Get the type string, which must be <= FILE_TYPE_LENGTH characters, or
	  return error if the type is invalid.
	 */
	switch (contextFile)
	{
		case META_BUFFER_FILE_NUM(META_INDEX_FILE,1):
			strcpy(pFileType, ".XMI");
			break;
		case META_BUFFER_FILE_NUM(META_INDEX_FILE,0):
			strcpy(pFileType, ".XMJ");
			break;
		case META_BUFFER_FILE_NUM(META_VALUES_FILE,1):
			strcpy(pFileType, ".XMV");
			break;
		case META_BUFFER_FILE_NUM(META_VALUES_FILE,0):
			strcpy(pFileType, ".XMW");
			break;
		case META_BUFFER_FILE_NUM(META_VALUES2_FILE,1):
			strcpy(pFileType, ".XMX");
			break;
		case META_BUFFER_FILE_NUM(META_VALUES2_FILE,0):
			strcpy(pFileType, ".XMY");
			break;
		case META_BUFFER_FILE_NUM(META_ASSIGNMENTS_FILE,1):
			strcpy(pFileType, ".XMA");
			break;
		case META_BUFFER_FILE_NUM(META_ASSIGNMENTS_FILE,0):
			strcpy(pFileType, ".XMB");
			break;
		case META_BUFFER_FILE_NUM(META_ASSIGNMENTS2_FILE,1):
			strcpy(pFileType, ".XMF");
			break;
		case META_BUFFER_FILE_NUM(META_ASSIGNMENTS2_FILE,0):
			strcpy(pFileType, ".XMG");
			break;
		case META_BUFFER_FILE_NUM(META_DESC_FILE,1):
			strcpy(pFileType, ".XMD");
			break;
		case META_BUFFER_FILE_NUM(META_DESC2_FILE,1):
			strcpy(pFileType, ".XME");
			break;
		case META_BUFFER_FILE_NUM(META_DESC3_FILE,1):
			strcpy(pFileType, ".XMZ");
			break;

		/*
		  MIT file types
		*/
		case META_BUFFER_FILE_NUM(META_MIT_INDEX_FILE,1):
			strcpy(pFileType, ".MTI");
			break;
		case META_BUFFER_FILE_NUM(META_MIT_ASSIGN_FILE,1):
			strcpy(pFileType, ".MTA");
			break;
		case META_BUFFER_FILE_NUM(META_MIT_INDEX2_FILE,1):
			strcpy(pFileType, ".MTJ");
			break;
		case META_BUFFER_FILE_NUM(META_MIT_INDEX3_FILE,1):
			strcpy(pFileType, ".MTK");
			break;
		case META_BUFFER_FILE_NUM(META_MIT_ASSIGN2_FILE,1):
			strcpy(pFileType, ".MTB");
			break;
		case META_BUFFER_FILE_NUM(META_MIT_ASSIGN3_FILE,1):
			strcpy(pFileType, ".MTC");
			break;

		/*
		  Files of the following types are never created.
		 */
		case META_BUFFER_FILE_NUM(META_DESC_FILE,0):
		case META_BUFFER_FILE_NUM(META_DESC2_FILE,0):
		case META_BUFFER_FILE_NUM(META_DESC3_FILE,0):
		case META_BUFFER_FILE_NUM(META_MIT_INDEX_FILE,0):
		case META_BUFFER_FILE_NUM(META_MIT_ASSIGN_FILE,0):
		case META_BUFFER_FILE_NUM(META_MIT_INDEX2_FILE,0):
		case META_BUFFER_FILE_NUM(META_MIT_INDEX3_FILE,0):
		case META_BUFFER_FILE_NUM(META_MIT_ASSIGN2_FILE,0):
		case META_BUFFER_FILE_NUM(META_MIT_ASSIGN3_FILE,0):
			/*
			  When the handles are not asked the return status is
			  META_FAIL_FILE_NOT_FOUND.
			  This status is not treated as an error, see openOldFiles in meta_buf.c
			  which calls MetaGetFileLength.
			 */
			if (ppFileHandle == NULL)
			{
				metaStatus = META_FAIL_FILE_NOT_FOUND;
			}
			else
			{
				META_PRINT_FATAL_2( "getOldFileType: Invalid file %u for %s!",
							  contextFile,
							  pDirPath);
				metaStatus = META_FAIL_INVALID_BUFFER_TYPE;
			}
			break;

		default:
			META_PRINT_FATAL_2( "getOldFileType: Invalid file %u for %s!",
						  contextFile,
						  pDirPath);
			metaStatus = META_FAIL_INVALID_BUFFER_TYPE;
	}
	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * getFileTypeByConBuffer -- get the File's type
 *
 * INPUTS
 *		contextBuffer		type of Context Buffer
 *
 * OUTPUTS
 *		returns			META_SUCCESS if information is returned,
 *						error status otherwise
 *		pFileType			the file type
 *
 ******************************************************************************/
static META_STATUS getFileTypeByConBuffer (META_CONTEXT_FILE   contextBuffer,
										   char				  *pFileType)
{
	META_DEBUG_DEFINE_FUNC("getFileTypeByConBuffer");

	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

	/*
	  Get the type string, which must be <= FILE_TYPE_LENGTH characters, or
	  return error if the type is invalid.

	  Currently only META_INDEX_FILE, META_VALUES_FILE, META_ASSIGNMENTS_FILE
	  META_VALUES2_FILE and META_ASSIGNMENTS2_FILE are expected
	*/
	switch (contextBuffer)
	{
		case META_INDEX_FILE:
			strcpy(pFileType, ".XMI");
			break;
		case META_VALUES_FILE:
			strcpy(pFileType, ".XMV");
			break;
		case META_ASSIGNMENTS_FILE:
			strcpy(pFileType, ".XMA");
			break;
		case META_VALUES2_FILE:
			strcpy(pFileType, ".XMX");
			break;
		case META_ASSIGNMENTS2_FILE:
			strcpy(pFileType, ".XMF");
			break;
		case META_DESC_FILE:
			strcpy(pFileType, ".XMD");
			break;
		case META_DESC2_FILE:
			strcpy(pFileType, ".XME");
			break;
		case META_DESC3_FILE:
			strcpy(pFileType, ".XMZ");
			break;
		case META_MIT_INDEX_FILE:
			strcpy(pFileType, ".MTI");
			break;
		case META_MIT_ASSIGN_FILE:
			strcpy(pFileType, ".MTA");
			break;
		case META_MIT_INDEX2_FILE:
			strcpy(pFileType, ".MTJ");
			break;
		case META_MIT_INDEX3_FILE:
			strcpy(pFileType, ".MTK");
			break;
		case META_MIT_ASSIGN2_FILE:
			strcpy(pFileType, ".MTB");
			break;
		case META_MIT_ASSIGN3_FILE:
			strcpy(pFileType, ".MTC");
			break;
		default:
			META_PRINT_FATAL_1( "getFileTypeByConBuffer: Invalid buffer %u",
						  contextBuffer);
			metaStatus = META_FAIL_INVALID_BUFFER_TYPE;
	}

	return(metaStatus);
}
#endif

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * getNewFileName -- get the new File's name
 *
 * INPUTS
 *		contextBuffer	type of Context Buffer
 *		contextFile		type of Context File
 *		pFileType		the file type
 *
 * OUTPUTS
 *		pFileName		the file name
 *
 ******************************************************************************/
static void getNewFileName	(META_CONTEXT_FILE		contextBuffer,
							 unsigned int			contextFile,
							 char				   *pFileType,
							 char				   *pFileName)
{

	META_STATUS		metaStatus;
	int				i;

	metaStatus = META_SUCCESS;

	/*
	  Get the name string, which must be <= FILE_NAME_LENGTH characters
	 */
	if (IS_BUFFER_OLD_FORMAT(contextBuffer))
	{
		strcpy(pFileName, OldPrefixFileName);
	}
	else
	{
		for (i = FILE_NAME_LENGTH - FILE_TYPE_LENGTH - 1; i >= 0; i--)
		{
			pFileName[i]	= '0' + (char) (contextFile % 10);
			contextFile	   /= 10;
		}
		pFileName[FILE_NAME_LENGTH - FILE_TYPE_LENGTH] = (char)0;
	}

	strcat(pFileName, pFileType);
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
	META_DEBUG_DEFINE_FUNC("validateDir");

    int		            isDirectory;
    unsigned int        maxLength;
	META_STATUS			metaStatus;

	*pIsDirectory = XFALSE;

	/*  Make sure that the file exists, and check whether or not it's a directory. */
	metaStatus = MetaFsIsDir(dirPath, &isDirectory);
	if (metaStatus != META_SUCCESS)
	{
        META_PRINT_DEBUG_3( "MetaFsIsDir %s failed, metaStatus = %s [0x%x]",
					  dirPath,
					  MetaUtlStatusToString(metaStatus),
					  metaStatus);

		return(metaStatus);
	}

	/*
	  Check whether the path is too long.  We'll need room for the file type,
	  and also the file name if we've got a directory.
	 */
	maxLength = sizeof(DIRECTORY_PATH);
	if (isDirectory)
	{
		if ((strlen(dirPath) + FILE_NAME_LENGTH) >= maxLength)
		{
			META_PRINT_ERROR_1( "validateDir: File name %s too long!",
						  dirPath);
			return(META_FAIL_NAME_TOO_LONG);
		}
	}
	else
	{
		if ((strlen(dirPath) + FILE_TYPE_LENGTH) >= maxLength)
		{
			META_PRINT_ERROR_1( "validateDir: File name %s too long!",
						  dirPath);
			return(META_FAIL_NAME_TOO_LONG);
		}
	}

	if(isDirectory)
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
	META_DEBUG_DEFINE_FUNC("initMasterContext");

	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMstrContext;
	FILE_HANDLE			   *pFileWriteHandle;
	FILE_HANDLE			   *pAuxFileWriteHandle;
	META_CONTEXT_OFF		contextOff;
	XBOOL					bIsDirectory;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "meta_fil initMasterContext: MetaUtlGetMasterContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it's already in use.
	 */
	pMstrContext = &FilesMasterCon[contextOff];
	if (pMstrContext->masterConHandle != META_NULL_HANDLE)
	{
		META_PRINT_FATAL_2( "meta_fil initMasterContext(con=0x%lx): Descriptor used for Context %lu!",
					  masterConHandle,
					  pMstrContext->masterConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

#ifdef META_BUILD_HN_CLIENT
    isDirectory = XFALSE;
#else
	if ((metaStatus = validateDir (dirPath, &bIsDirectory)) != META_SUCCESS)
	{
		return(metaStatus);
	}

#endif

	/************** CURRENTLY WE DON'T ASSUME FLAT FS ****************/
	if (bIsDirectory == XFALSE)
	{
		META_PRINT_FATAL_1(
			"initMasterContext: given dir=%s is not directory",
			dirPath);

		return(META_FAILURE);
	}

	/*
	  All of the parameters are OK, so now we can initialize the Descriptor.
	 */
	strcpy(pMstrContext->dirPath, dirPath);
	strcat(pMstrContext->dirPath, Slash);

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

	for (pAuxFileWriteHandle = &pMstrContext->auxFileWriteHandles[0];
		 pAuxFileWriteHandle < &pMstrContext->auxFileWriteHandles[META_NUM_CONTEXT_BUFFERS];
		 pAuxFileWriteHandle++)
	{
		(*pAuxFileWriteHandle)	= NULL_FILE_HANDLE;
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
	META_DEBUG_DEFINE_FUNC("initPlayContext");

	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT	   *pPlayContext;
	FILE_HANDLE			   *pFileReadHandle;
	FILE_HANDLE			   *pAuxFileReadHandle;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "meta_fil initPlayContext: MetaUtlGetPlayContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it's already in use.
	 */
	pPlayContext = &FilesPlayCon[contextOff];
	if (pPlayContext->playConHandle != META_NULL_HANDLE)
	{
		META_PRINT_FATAL_2( "meta_fil initPlayContext(con=0x%lx): Descriptor used for Context %lu!",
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

	for (pAuxFileReadHandle = &pPlayContext->auxFileReadHandles[0];
		 pAuxFileReadHandle < &pPlayContext->auxFileReadHandles[META_NUM_CONTEXT_BUFFERS];
		 pAuxFileReadHandle++)
	{
		(*pAuxFileReadHandle)	= NULL_FILE_HANDLE;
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
	META_DEBUG_DEFINE_FUNC("getMasterContext");

	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "meta_fil getMasterContext: MetaUtlGetMasterContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it isn't for this Context.
	 */
	pMasterContext = &FilesMasterCon[contextOff];
	if (pMasterContext->masterConHandle != masterConHandle)
	{
		META_PRINT_FATAL_2( "meta_fil getMasterContext(con=0x%lx): Descriptor used for Context %lu!",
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
	META_DEBUG_DEFINE_FUNC("getPlayContext");

	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT	   *pPlayContext;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "meta_fil getPlayContext: MetaUtlGetPlayContextOffset failed with status %u",
					  metaStatus);
		return(metaStatus);
	}

	/*
	  Get the Descriptor.  Return an error if it isn't for this Context.
	 */
	pPlayContext = &FilesPlayCon[contextOff];
	if (pPlayContext->playConHandle != playConHandle)
	{
		META_PRINT_FATAL_2( "meta_fil getPlayContext(con=0x%lx): Descriptor used for Context %lu!",
					  playConHandle,
					  pPlayContext->playConHandle);
		return(META_FAIL_INVALID_CONTEXT);
	}

	*ppPlayContext = pPlayContext;
	return(META_SUCCESS);
}

/******************************************************************************
*
* fnDeleteFileNotify -- delete a file.
*
* This function is a callback function of MetaFsEnumerate.
* This function returns the the return value of deleteFile.
*
* INPUTS
*		path,	in, path of found file
*		pstat	in, found file status
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*						failure status if an error occurred
*
******************************************************************************/
static int fnDeleteFileNotify(char*					path,
							  char*				fileName)
{
	META_DEBUG_DEFINE_FUNC("fnDeleteFileNotify");

	META_STATUS			metaStatus;
	DIRECTORY_PATH		fileSpec;

	strcpy (fileSpec, path);
	strcat (fileSpec, Slash);
	strcat (fileSpec, fileName);

	metaStatus = deleteFile(fileSpec);

	if(metaStatus == META_FAIL_FILE_NOT_FOUND)
	{
		META_PRINT_WARN_1(
					  "fnDeleteFileNotify : deleteFile File %s failed,"
					  " returns META_FAIL_FILE_NOT_FOUND,",
					  fileSpec);
	}

	return (metaStatus);
}


/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
META_STATUS MetaFilRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaFilRecordContextStat");

	META_STATUS				metaStatus;
	FILES_MASTER_CONTEXT   *pMasterContext;
	FILE_HANDLE	    	   *pFileWriteHandle;
	char				   *fileName;
	unsigned int			contextBuffer;
	MASTER_CONTEXT_INFO	    masterConInfo;

	META_PRINT_DEBUG_1( "%s", helloString);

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

	META_PRINT_DEBUG_3( "Master Context 0x%lx Minimal Play context 0x%lx path <%s>",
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
		META_PRINT_DEBUG_2(          "    %s Primary: Write %s",
					  fileName,
					  ((*pFileWriteHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
		pFileWriteHandle = &pMasterContext->fileWriteHandles[META_BUFFER_FILE_NUM(contextBuffer,0)];
		META_PRINT_DEBUG_1( "               Secondary: Write %s",
					  ((*pFileWriteHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
	}

	/*
	  Printing the play context of the master context (MPB)
     */
	MetaFilPlayContextStat(masterConInfo.playConHandle, fullStat);

	return(META_SUCCESS);
}
#endif
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaFilPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaFilPlayContextStat");

	META_STATUS				metaStatus;
	FILES_PLAY_CONTEXT     *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	FILES_MASTER_CONTEXT   *pMasterContext;
	FILE_HANDLE	    	   *pFileReadHandle;
	char				   *fileName;
	unsigned int			contextBuffer;

	META_PRINT_DEBUG_1( "%s", helloString);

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

	META_PRINT_DEBUG_3( "Play Context 0x%lx Master Context 0x%lx path <%s>",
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
		META_PRINT_DEBUG_2(          "    %s Primary: Read %s",
					  fileName,
					  ((*pFileReadHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
		pFileReadHandle = &pPlayContext->fileReadHandles[META_BUFFER_FILE_NUM(contextBuffer,0)];
		META_PRINT_DEBUG_1( "               Secondary: Read %s",
					  ((*pFileReadHandle != NULL_FILE_HANDLE)	? "  open" : "closed"));
	}

	return(META_SUCCESS);
}
#endif
