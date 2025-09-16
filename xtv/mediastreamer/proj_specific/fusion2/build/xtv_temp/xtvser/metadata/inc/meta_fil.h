/*******************************************************************************
 *
 * meta_fil.h -- Meta Manager File Services include file
 *
 * This file contains all definitions required for access to the XTV Meta
 * Manager platform-specific File Services.  While a different services source
 * file is required for each platform, this include file is platform-independent.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 2-10-03 11:16 $
 *					 $Revision: 14 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

typedef	XULONG				META_FILE_RW_LENGTH;	/* length to read/write to file */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaFilesInit	(void);

META_STATUS MetaFilesCreateNew	(META_CONTEXT			masterConHandle,
								 META_FILE_DIR			directoryHandle);

META_STATUS MetaFilesMasterOpenOld	(META_CONTEXT			masterConHandle,
								 META_FILE_DIR			directoryHandle);

META_STATUS MetaFilesPlayOpenOld	(META_CONTEXT			playConHandle);

META_STATUS MetaCreateFileWrite	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextFile);

META_STATUS MetaOpenFileWrite	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextFile);

META_STATUS MetaOpenFileRead	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextFile);

META_STATUS MetaTruncateWriteFile	(META_CONTEXT			masterConHandle,
									 META_CONTEXT_FILE		contextFile,
									 META_FILE_OFF			truncateOffset);

META_STATUS MetaDivideFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 META_CONTEXT_FILE		contextFile,
							 META_FILE_OFF			requestSourceCut,
							 META_FILE_OFF			destLength,
							 META_FILE_OFF		   *pActualSourceCut);

META_STATUS MetaGetFileLength	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextFile,
								 META_FILE_OFF		   *pFileLength);

META_STATUS MetaWriteFile	(META_CONTEXT			masterConHandle,
							 META_CONTEXT_FILE		contextFile,
							 const void			   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	dataLength,
							 int					moreToCome);

META_STATUS MetaReadFile	(META_CONTEXT			playConHandle,
							 META_CONTEXT_FILE		contextFile,
							 void				   *pData,
							 META_FILE_OFF			fileOffset,
							 META_FILE_RW_LENGTH	requestedLength,
							 META_FILE_RW_LENGTH   *pActualLength);

META_STATUS MetaCloseWriteFile	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_FILE		contextFile);

META_STATUS MetaCloseReadFile	(META_CONTEXT			playConHandle,
								 META_CONTEXT_FILE		contextFile);

META_STATUS MetaFilesRecordClose	(META_CONTEXT		masterConHandle);

META_STATUS MetaFilesMasterClose	(META_CONTEXT		masterConHandle);

META_STATUS MetaFilesPlayClose	(META_CONTEXT		playConHandle);

META_STATUS MetaDeleteFile	(META_CONTEXT			masterConHandle,
							 META_CONTEXT_FILE		contextFile);

META_STATUS MetaMoveFile	(META_CONTEXT			srcMstrConHandle,
							 META_CONTEXT			dstMstrConHandle,
							 META_CONTEXT_FILE		contextFile);

META_STATUS MetaFilesGetMasterContext	(META_FILE_DIR			directoryHandle,
										 META_CONTEXT		   *pMasterConHandle);

META_STATUS MetaGetSegmentLength	(META_BUFFER_OFF		bufferWidth,
									 META_FILE_RW_LENGTH   *pSegmentLength);

META_STATUS MetaFilRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat);

META_STATUS MetaFilPlayContextStat	(META_CONTEXT		playConHandle,
								 int				fullStat);
