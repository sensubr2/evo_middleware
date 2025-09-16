/******************************************************************************\
  \Include files
\******************************************************************************/
#include "meta_export.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mfs_int.h"
#include "meta_mit.h"
#include "meta_sup.h"
#include "meta_fil.h"
#include "meta_mem.h"
#include "meta_man.h"
#include "meta_fs.h"
#include "porting.h" /* for NDS_OS */
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_EXPORT_FILE_ID, "META_EXPORT");

/******************** MODULE-LEVEL DATA ***************************************/

typedef struct _EXPORT_CONTEXT
{
	META_CONTEXT			playContextHandle;
	SYSTEMLOCATOR_Handle	sourceLocator;
	MCM_MEDIACONN_HANDLE	mcmConnectionHandle;
	META_MFS_FILE_PATH		dirPath;	/* dir path - including slash at the end*/
	META_MFS_FILE_PATH		subFolderName;
	META_MFS_FILE_PATH		pfrIndicatorFileName;
	uint32_t 				numOfFiles;
	MDI_FILE_DETAILS		*pMdiFiles;
} EXPORT_CONTEXT;

/******************************************************************************\
  \Variables
\******************************************************************************/

static EXPORT_CONTEXT	*AContextPlayDesc;
static uint32_t			MaxNumOfExportFiles;
static XULONG			*PMaxContexts;

/* while performing an export no other write to the disk (in the same folder) is allowed, since it may caused the export file to be inconsistent.
if during the export other operation is perform and write to the disk is triggered (e.g. flash, refresh, truncate, gc, late assignment) the export
is stop and will try again after short delay.
this variable define the maximum number of retries to perform the export */
static int				MAX_RETRY_NUMBERS = 100;
/* Assumption: only one SP transaction at a time, thus AMdiFiles will always be used for that transaction (until it is allocated dynamically) */
static MDI_FILE_DETAILS	AMdiFiles[78]; /*MaxNumOfExportFiles; in the future the memory will be allocated dynamically */
static const char		*SubFolderBaseName = "EXPORT";
static const char		*SlashString = "\\";
static const char		SlashChar = '\\';
static const char		*mdiPowerCutFolderName = "METADATA";

/******************************************************************************\
 local functions prototypes
\******************************************************************************/
static META_STATUS openMinPlay(
	SYSTEMLOCATOR_Handle		vfileLocator,
	META_MFS_FILE_PATH			dirPath,
	META_CONTEXT				*pPlayConHandle);

static void resetContext(EXPORT_CONTEXT *pContext);

static META_STATUS getPlayContextByMcmHandle(
						MCM_MEDIACONN_HANDLE		mcmMediaConnection,
						EXPORT_CONTEXT				**ppPlayContext);

static META_STATUS getPlayContextByPlayConHadle(
						META_CONTEXT			playContextHandle,
						EXPORT_CONTEXT		 	**ppPlayContext);

static META_STATUS flushActiveRecording(META_CONTEXT	masterConHandle);

static META_STATUS createSubFolderForSharedPlanner (EXPORT_CONTEXT			*pContext);

static META_STATUS populateSubFolder (
									EXPORT_CONTEXT			*pContext,
									META_TIME				vfileStartTime,
									META_TIME				vfileTimeLength,
									uint8_t 				*pCopyBuffer,
									uint32_t				bufferLen,
									XBOOL					*pbGcNeeded,
                                    XBOOL                   *pbSymLinkCreated,
									META_PACKET_NUM 		*pVfileEndPacket);

static META_STATUS copyFileToSubfolder(
								EXPORT_CONTEXT		*pContext,
								META_CONTEXT		masterCon,
								META_CONTEXT_FILE	contextBuffer,
								unsigned int		contextFile,
								XBOOL				bCreateRealCopy,
								XBOOL				bTransferToClient,
								uint8_t 			*pCopyBuffer,
								uint32_t			bufferLen);

static META_STATUS gcSubFolder(
						const EXPORT_CONTEXT	*pContext,
						META_TIME				vfileStartTime,
						META_PACKET_NUM 		vfileEndPacket);

static META_STATUS updateFilesLength(EXPORT_CONTEXT		  	*pContext);

static META_STATUS markFolderForPowerCut(EXPORT_CONTEXT *pContext, META_MFS_FILE_PATH exportFolderNum);

static int fnRebootRecoveryNotify(char*					path,
								  char*				fileName);

static META_STATUS updateStatusIfBusy	(META_CONTEXT	masterConHandle);

static META_STATUS addFileToFilesList(	EXPORT_CONTEXT	*pContext,
										const char* 			sourceFileName,
										const char* 			targetFileName);

static META_STATUS copyAndCatWithoutBufferOverflow(char		*destString,
												   int		destStringSize,
												   char		*srcString1,
												   char		*srcString2);

static META_STATUS catWithoutBufferOverflow(char		*destString,
										    int			destStringSize,
										    char		*srcString);

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/******************************************************************************\
  \MDI externals functions
\******************************************************************************/

META_STATUS MetaExportInit (void)
{
	META_DEBUG_DEFINE_FUNC("MetaExportInit");

	META_STATUS	 status;
	uint32_t	 numOfMblock;

	META_PRINT_WARN_0 ("Milestone : starting");

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(EXPORT_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(EXPORT_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(EXPORT_CONTEXT), (*PMaxContexts * sizeof(EXPORT_CONTEXT)));
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	MaxNumOfExportFiles = 0u;
	MaxNumOfExportFiles += 3u; /* num of descriptors xmd, mit & mta (assuming new file format) */
	/* this number should be reaad form config file, will be done some day... */
	numOfMblock = (24u + 1u); /* (MAX_EVENT_TIME/MBLOCK_DURATION +1) - assuming for now that longest event is 24 hours */
	MaxNumOfExportFiles += numOfMblock*3u; /* 3 files per mblock (xma, xmv & xmi) assuming new file format */
	META_PRINT_DEBUG_1 ("max number of file to transfer %d", MaxNumOfExportFiles);

META_EXIT_POINT:
	return (status);
}

/*===========================================================================*/
META_STATUS MetaExportSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaIFrameAVCSecondInit");

	META_STATUS 				status;
	unsigned int				i;

	/*	  Allocate and initialize the DetectContext.	 */
	status = META_MEM_ALLOC((*PMaxContexts * sizeof(EXPORT_CONTEXT)), META_NULL_HANDLE, (void **) &AContextPlayDesc);
	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	for (i=0U; i < *PMaxContexts; i++)
	{
		resetContext(&AContextPlayDesc[i]);
	}

META_EXIT_POINT:
	return (status);
}


META_STATUS MetaExport_PrepareFiles(
						MCM_MEDIACONN_HANDLE		mcmMediaConnection,
						SYSTEMLOCATOR_Handle		vfileLocator,
						uint8_t 					*pCopyBuffer,
						uint32_t					bufferLen,
						META_MFS_FILE_PATH			dirPath,
						uint32_t					*pNumOfFiles,
						MDI_FILE_DETAILS			**paMdiFiles)
{
	META_DEBUG_DEFINE_FUNC("MetaExport_PrepareFiles");

	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	META_CONTEXT			playConHandle;
	EXPORT_CONTEXT		  	*pContext;
	XI64					bytesLength;
	META_TIME				startTime;
	META_TIME				timeLength;
	META_MFS_FILE_PATH		directoryPath;
	XBOOL					bGcNeeded;
	XBOOL					bSymLinkCreated;
	XBOOL					bPlayOpened;
	XBOOL					bSubFolderCreated;
	XBOOL					bExportActiveFlag;
	META_PACKET_NUM			vfileEndPacket;
	PLAY_CONTEXT_INFO		playConInfo;
	int						numberOfDelay;

	META_PRINT_WARN_1 ("Milestone : MCM handle=0x%lx", mcmMediaConnection);
	metaStatus			= META_SUCCESS;
	bPlayOpened			= XFALSE;
	bSubFolderCreated	= XFALSE;
	bExportActiveFlag	= XFALSE;
	numberOfDelay		= 0;
	bSymLinkCreated		= XFALSE;
	pContext			= NULL;
	bGcNeeded			= XFALSE;
	XI64SetLong(&vfileEndPacket,0,0);

	/* open minimal playback */
 	metaStatus = openMinPlay(vfileLocator, directoryPath, &playConHandle);
	META_GO(metaStatus==META_SUCCESS);

	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO(metaStatus==META_SUCCESS);

	bPlayOpened = XTRUE;
	metaStatus	= getPlayContextByPlayConHadle(playConHandle, &pContext);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"getPlayContextByPlayConHadle failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	resetContext(pContext);
	pContext->playContextHandle		= playConHandle;
	pContext->mcmConnectionHandle	= mcmMediaConnection;
	pContext->sourceLocator			= vfileLocator;
	strcpy((char*)pContext->dirPath, (char*)directoryPath);/*lint !e644 all variables have been initialized */
	strcat((char*)pContext->dirPath, SlashString);

	/* allocating the memory (it should be done dynamically, will be done when more then one export should be performed parallelly) */
	pContext->pMdiFiles 		= AMdiFiles;

	/* flush can't performed during export (to keep the file consistent), so it preformed before the export */
	metaStatus = flushActiveRecording(playConInfo.masterConHandle);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"flushActiveRecording failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	/* find out the vfile boundaries */
	metaStatus = MetaMfsGetVfileBoundaries (
								(uint32_t)directoryPath,/*lint !e923 casting char* to int */
								vfileLocator,
								&bytesLength,
								&startTime,
								&timeLength);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"MetaMfsGetVfileBoundaries failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	metaStatus = createSubFolderForSharedPlanner(pContext);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"createSubFolderForSharedPlanner failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	bSubFolderCreated = XTRUE;

	/* the export mark only for the critical part, that other writing are not allowed in */
	metaStatus = MetaUtlAddActiveOperation(playConInfo.masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_EXPORT);
	META_GO(metaStatus==META_SUCCESS);

	bExportActiveFlag = XTRUE;

	/* during this loop writing on the mdi files is not allowed (if write will be done, the export files will be inconsistent) */
	do
	{
		numberOfDelay++;

		/* setting the numOfFiles to 0,in order to ignore fies that were copyied in previous iteration of this loop */
		pContext->numOfFiles = 0u;

		/* clear the dirty write flag */
		metaStatus = MetaUtlSetDirtyWrite(	playConInfo.masterConHandle,
											XTRUE,
											XFALSE);

		META_GO(metaStatus==META_SUCCESS);

		metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
		META_GO((metaStatus==META_SUCCESS) || (metaStatus == META_FAIL_BUSY));

		if (metaStatus == META_FAIL_BUSY)
		{
			META_GO_SET_ERROR_2(numberOfDelay != MAX_RETRY_NUMBERS,
								metaStatus,
								META_FAILURE,
								"MCM handle=0x%lx, context busy. numberOfDelay=%d. breaking",
								pContext->mcmConnectionHandle,
								numberOfDelay);

			META_PRINT_DEBUG_2(	"MCM handle=0x%lx, context busy. doing delay [numberOfDelay=%d]",
								pContext->mcmConnectionHandle,
								numberOfDelay);
			NDS_OS_Time_Delay(NDS_OS_Time_Tick_Per_Sec()/50);/* 20 milli delay */
		}
		else
		{
			/* copy the needed MDI files, create symlinc for the other */
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = populateSubFolder(
								pContext,
								startTime,
								timeLength,
								pCopyBuffer,
								bufferLen,
								&bGcNeeded,
								&bSymLinkCreated,
								&vfileEndPacket);

				META_GO_ERROR_2((metaStatus==META_SUCCESS) || (metaStatus == META_FAIL_BUSY),
								"populateSubFolder failed (metaStatus=%s [%d])",
								MetaUtlStatusToString(metaStatus),
								metaStatus);
			}

			/* do GC for the shared planner directory */
			if ( (metaStatus == META_SUCCESS) && (bGcNeeded == XTRUE) )
			{
				metaStatus = gcSubFolder(pContext, startTime, vfileEndPacket);
				META_GO_ERROR_2((metaStatus==META_SUCCESS) || (metaStatus == META_FAIL_BUSY),
								"gcSubFolder failed (metaStatus=%s [%d])",
								MetaUtlStatusToString(metaStatus),
								metaStatus);
			}
		}
	} while (metaStatus == META_FAIL_BUSY);
	/** end of non writeable section */
	META_GO(metaStatus==META_SUCCESS);

	/* mark master context as not exporting */
	metaStatus = MetaUtlRemoveActiveOperation(playConInfo.masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_EXPORT);
	META_GO(metaStatus==META_SUCCESS);

	bExportActiveFlag = XFALSE;

	/* update the files' lengths */
	metaStatus = updateFilesLength(pContext);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"updateFilesLength failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	/* updating the out parameter */
	strcpy((char*)dirPath, (char*)pContext->dirPath);
	*paMdiFiles		= pContext->pMdiFiles;
	*pNumOfFiles	= pContext->numOfFiles;

META_EXIT_POINT:

	/* close the minimal playback */
	if (	(bPlayOpened == XTRUE)
		&&	(pContext != NULL))
	{
		tempStatus = MetaSupClosePlayback(pContext->playContextHandle);

		if(	tempStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "MetaSupClosePlayback failed (playConHandle=0x%lx)", pContext->playContextHandle);
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = tempStatus;
			}
		}
		else
		{
			pContext->playContextHandle = META_NULL_HANDLE;
		}
	}

	/* remove the symlink */
	if (bSymLinkCreated == XTRUE)
	{
		tempStatus = MetaFsDeleteFolderSymlink((const char*)pContext->dirPath);
		if (tempStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2("MetaFsDeleteFolderSymlink failed (metaStatus=%s [%d])",
								MetaUtlStatusToString(tempStatus),
								tempStatus);

			if (metaStatus == META_SUCCESS)
			{
				metaStatus = tempStatus;
			}
		}
	}

	/* deleting the files from the disk in case of error */
	if (metaStatus != META_SUCCESS)
	{
		if (bExportActiveFlag == XTRUE)
		{
			tempStatus = MetaUtlRemoveActiveOperation(playConInfo.masterConHandle, XTRUE, META_ACTIVE_OPERATION_TYPE_EXPORT);
			if (tempStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_2("MetaUtlRemoveActiveOperation failed (tempStatus=%s [%d])",
									MetaUtlStatusToString(tempStatus),
									tempStatus);
			}
		}
		if (bSubFolderCreated == XTRUE)
		{
			tempStatus = MetaExport_FreeFiles (mcmMediaConnection);
			if (tempStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_2("MetaExport_FreeFiles failed (tempStatus=%s [%d])",
									MetaUtlStatusToString(tempStatus),
									tempStatus);
			}
		}
	}

	return metaStatus;
}

META_STATUS MetaExport_FreeFiles(MCM_MEDIACONN_HANDLE		mcmMediaConnection)
{
	META_DEBUG_DEFINE_FUNC("MetaExport_FreeFiles");

	META_STATUS				metaStatus;
	EXPORT_CONTEXT		  	*pContext;
	META_MFS_FILE_PATH		subFolderFullPath;

	META_PRINT_WARN_1 ("Milestone : MCM handle=0x%lx", mcmMediaConnection);

	pContext = NULL;
	metaStatus = getPlayContextByMcmHandle(mcmMediaConnection, &pContext);

	/* remove the export directory */
	if (metaStatus == META_SUCCESS)
	{
		/*	Check that we are not about to exceed subFolderFullPath boundaries	*/
		metaStatus = copyAndCatWithoutBufferOverflow((char*)subFolderFullPath,
													 sizeof(subFolderFullPath),
													 (char*)pContext->dirPath,
													 (char*)pContext->subFolderName);
		if (metaStatus == META_SUCCESS)
		{
			/* remove the '/' from the end of the path */
			if (subFolderFullPath[strlen((const char*)subFolderFullPath) - 1u] == SlashChar)
			{
				subFolderFullPath[strlen((const char*)subFolderFullPath) - 1u] = 0;
			}
			metaStatus = MetaFileRemoveDir((unsigned long)subFolderFullPath);
		}
	}

	/* remove the PFR indicator */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaFsDelete((char*)pContext->pfrIndicatorFileName);
	}

	if (pContext != NULL)
	{
		resetContext(pContext);
	}

	return metaStatus;
}

META_STATUS MetaExportRebootRecovery (void)
{
	META_DEBUG_DEFINE_FUNC("MetaExportRebootRecovery");

	META_STATUS				metaStatus;
	char					*pattern = "*.*";
	META_MFS_FILE_PATH		rootPath;
	META_MFS_FILE_PATH		pfrPath;


	META_PRINT_WARN_0 ("Milestone : MetaExportRebootRecovery called");

	metaStatus = MetaMfsGetRootDir((char*)rootPath);

	if (metaStatus == META_SUCCESS)
	{
		strcat((char*)rootPath, SlashString);
		strcpy((char*)pfrPath, (char*)rootPath);
		strcat((char*)pfrPath, mdiPowerCutFolderName);

		metaStatus =  MetaFsEnumerate(
								(char *) pfrPath,
								META_FS_MATCH_FILES,
								pattern,
								1,
								fnRebootRecoveryNotify);
	}

	return metaStatus;
}

META_STATUS MetaExport_GetFilesList(
						MCM_MEDIACONN_HANDLE		mcmMediaConnection,
						META_MFS_FILE_PATH			dirPath,
						uint32_t					*pNumOfFiles,
						MDI_FILE_DETAILS			**paMdiFiles)
{
	META_STATUS				metaStatus;
	EXPORT_CONTEXT		  	*pContext;
	META_DEBUG_DEFINE_FUNC("MetaExport_GetFilesList");

	META_PRINT_WARN_1 ("Milestone : MCM handle=0x%lx", mcmMediaConnection);

	metaStatus = getPlayContextByMcmHandle(mcmMediaConnection, &pContext);

	if (metaStatus == META_SUCCESS)
	{
		strcpy ((char*)dirPath, (char*)pContext->dirPath);
		*pNumOfFiles = pContext->numOfFiles;
		*paMdiFiles = pContext->pMdiFiles;
	}

	return metaStatus;
}

/******************************************************************************\
 \MDI internal functions
\******************************************************************************/

static META_STATUS openMinPlay(
	SYSTEMLOCATOR_Handle		vfileLocator,
	META_MFS_FILE_PATH			dirPath,
	META_CONTEXT				*pPlayConHandle)
{

	META_STATUS 			metaStatus;
	META_MFS_FILE_NAME		name;
	META_URL				dest_url;

	META_DEBUG_DEFINE_FUNC("openMinPlay");

	metaStatus = MetaMfsGetDirPathByLocator(vfileLocator,
											dirPath,
											name);

	if (metaStatus == META_SUCCESS)
	{
		strcpy((char*)dest_url, "localhost");
		metaStatus = MetaSupOpenPlayback(NULL,
										 (META_FILE_DIR)dirPath,/*lint !e923 casting char* to int */
										 dest_url,
										 NULL, /* error notify func */
										 NULL, /* range notify func */
										 META_ACTION_TYPE_GENERAL,
										 NULL, /* state notify func */
										 NULL, /* stop notify func */
										 pPlayConHandle);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2("MetaSupOpenPlayback failed (metaStatus=%s [%d]).",
								MetaUtlStatusToString(metaStatus),
								metaStatus);
		}
	}

	return metaStatus;
}

static void resetContext(EXPORT_CONTEXT	*pContext)
{
#if 0
currently the memory is not allocated dynamcally, so there is no need to free it dynamically

	if (pContext->pMdiFiles != NULL)
	{
		MetaMemFree(pContext->playContextHandle, pContext->pMdiFiles);
	}
#endif

	pContext->mcmConnectionHandle	= MCM_MEDIACONN_HANDLE_INVALID;
	pContext->numOfFiles			= 0u;
	pContext->playContextHandle 	= META_NULL_HANDLE;
	memset(pContext->dirPath, 0, sizeof(pContext->dirPath));
	memset(pContext->subFolderName, 0, sizeof(pContext->subFolderName));
	memset(pContext->pfrIndicatorFileName, 0, sizeof(pContext->pfrIndicatorFileName));
}

static META_STATUS getPlayContextByMcmHandle(
						MCM_MEDIACONN_HANDLE		mcmMediaConnection,
						EXPORT_CONTEXT		 		**ppPlayContext)
{
	EXPORT_CONTEXT		*pContext;
	XBOOL				found;
	META_STATUS			metaStatus;
	unsigned int		i;

	META_DEBUG_DEFINE_FUNC("getPlayContextByMcmHandle");

	found		= XFALSE;
	metaStatus	= META_FAIL_INVALID_CONTEXT;

	for (i = 0U; (i<(*PMaxContexts)) && (found == XFALSE); i++)
	{
		pContext = &AContextPlayDesc[i];

		if (pContext->mcmConnectionHandle == mcmMediaConnection)
		{
			*ppPlayContext = pContext;
			found			= XTRUE;
			metaStatus		= META_SUCCESS;
		}
	}

	if (found == XFALSE)
	{
		META_PRINT_FATAL_1( "failed to find context for MCM handle 0x%lx", mcmMediaConnection);
	}

	return(metaStatus);
}

static META_STATUS getPlayContextByPlayConHadle(
						META_CONTEXT			playContextHandle,
						EXPORT_CONTEXT		 	**ppContext)
{
	META_DEBUG_DEFINE_FUNC("getPlayContextByPlayConHadle");

	META_CONTEXT_OFF	contextOff;
	META_STATUS			metaStatus;

	metaStatus = MetaUtlGetPlayContextOffset (playContextHandle, &contextOff);

	if (metaStatus == META_SUCCESS)
	{
		*ppContext = &AContextPlayDesc[contextOff];
	}
	else
	{
		META_PRINT_FATAL_1( "failed to find context for playContextHandle 0x%lx", playContextHandle);
		*ppContext = NULL;
	}

	return(metaStatus);
}

/* flush the currrent context if it is active record */
static META_STATUS flushActiveRecording(META_CONTEXT	masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("flushActiveRecording");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO 	masterConInfo;

	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												XTRUE,
												&masterConInfo);

	if (	(metaStatus == META_SUCCESS)
		&&	(masterConInfo.activeOperations & META_ACTIVE_OPERATION_TYPE_RECORDING)
		&&	(masterConInfo.recordState == META_RECORD_STATE_RUNNING))
	{
		META_PRINT_DEBUG_2 ("calling flush recording before export; m.con=0x%lx, p.con=0x%lx",
			masterConHandle,
			masterConInfo.playConHandle);

		metaStatus = MetaSupFlushRecord(masterConHandle);
	}
	return metaStatus;
}

/*	create sub folder to store (some if the) files that need to be  copied to the client
	create an PFR indicator in order to delete this folder (and its content) in case of power cut */
static META_STATUS createSubFolderForSharedPlanner (EXPORT_CONTEXT		  	*pContext)
{
	META_STATUS			metaStatus;
	META_MFS_FILE_PATH	subfolderDirPath;
	uint8_t				tensPlace;
	uint8_t				onesPlace;
	int					i;
	uint32_t			dirPathLen;
	int					bIsDir;

	META_DEBUG_DEFINE_FUNC("createSubFolderForSharedPlanner");

	memset(subfolderDirPath, 0, sizeof(subfolderDirPath));
	metaStatus = META_SUCCESS;

	strcpy ((char*)subfolderDirPath, (char*)pContext->dirPath);
	strcat ((char*)subfolderDirPath, SubFolderBaseName);

	tensPlace = strlen((const char*)subfolderDirPath);
	onesPlace = tensPlace + 1u;/*lint !e960 */

	/* the number 100 is hard coded in order to keep this functionality simple
		and avoid creating a function that generates folders name by number */
	if (onesPlace < MFS_LOW_MAX_PATH_SIZE){
		for (i=1 ; (i<100) && (metaStatus == META_SUCCESS); i++)
		{
			subfolderDirPath[onesPlace] = '0' + (char)(i%10); /*lint !e960 conversion conmplex expression*/
			subfolderDirPath[tensPlace] = '0' + (char)(i/10); /*lint !e960 conversion conmplex expression*/
			metaStatus = MetaFsIsDir((const char*)subfolderDirPath, &bIsDir); /* return failure status if not found */
		}
	}
	else{
		META_PRINT_ERROR_0("overflow in array subfolderDirPath");
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_ERROR_5 ( "there are too many export directories [mcm handle=0x%lx, play con=0x%lx, path=%s], status: %s [%d]",
			pContext->mcmConnectionHandle,
			pContext->playContextHandle,
			pContext->dirPath,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
			metaStatus = META_FAILURE;
	}
	else
	{
		/* the failure status (which is legitimate) is overloaded with a real one */
		strcat ((char*)subfolderDirPath, SlashString);

		/* updating subFolderName to be dirPath WITHOUT pContext->dirPath (only the diercotory name without the full path) */
		dirPathLen = strlen((const char*)pContext->dirPath);
		strcpy ((char*)pContext->subFolderName, (char*)&(subfolderDirPath[dirPathLen]) );

		/* the pfr indicator should be created before the direcotry itself */
		metaStatus = markFolderForPowerCut (pContext, &subfolderDirPath[tensPlace]);
		metaStatus = MetaFileCreateDir ((uint32_t)subfolderDirPath);

		META_PRINT_DEBUG_3 ("play con=0x%lx, dirPath: %s, subFolderName: %s",
			pContext->playContextHandle,
			pContext->dirPath,
			pContext->subFolderName);
	}
	return metaStatus;
}

/* finding the files that relevant for the needed vfile
copy the file that may be changed in case of active recording shrec / gc etc. (e.g. the descriptors, the last mblock) to the sub folder
make a list of  files that needed for the client */
static META_STATUS populateSubFolder (
									EXPORT_CONTEXT		  	*pContext,
									META_TIME				vfileStartTime,
									META_TIME				vfileTimeLength,
									uint8_t 				*pCopyBuffer,
									uint32_t				bufferLen,
									XBOOL					*pbGcNeeded,
                                    XBOOL                   *pbSymLinkCreated,
									META_PACKET_NUM			*pVfileEndPacket)
{
	META_DEBUG_DEFINE_FUNC("populateSubFolder");

	META_STATUS 				metaStatus;
	PLAY_CONTEXT_INFO			playConInfo;
	MASTER_CONTEXT_INFO 		masterConInfo;
	XBOOL						bIsMultipleFileFormat;
	META_MIT_ASSIGN_MBLOCK		assignMblock;
	META_MIT_ASSIGN_MBLOCK		nextAssignMblock;
	META_MIT_INDEX_MBLOCK		indexMblock;
	META_MIT_INDEX_MBLOCK		nextIndexMblock;
	XUSHORT						contextFile;
	META_TIME					vfileEndTime;
	META_PACKET_NUM				vfileStartPacket;
	META_PACKET_NUM				vfileEndPacket;
	XBOOL						bCreateRealCopy;
	XBOOL						bSymLinkCreated;
	XBOOL						bTransferToClient;
	XBOOL						bGcNeeded;
	XBOOL						bFirstXmaCopied;
	META_MFS_FILE_NAME			legacyfileName;

#ifndef META_NON_DEBUG
		META_HEX64					hex64Buffer;
		UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_1	("con = 0x%lx", pContext->playContextHandle);
	bGcNeeded 		= XFALSE;
	bSymLinkCreated	= XFALSE;
	bFirstXmaCopied = XFALSE;

	metaStatus = MetaUtlGetPlayContextInfo(pContext->playContextHandle, &playConInfo);
	META_GO(metaStatus == META_SUCCESS);

	metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
											XTRUE,
											&masterConInfo);

	META_GO(metaStatus == META_SUCCESS);

	metaStatus = MetaFilIsMultipleFileFormat(playConInfo.masterConHandle,
											 &bIsMultipleFileFormat);
	META_GO(metaStatus == META_SUCCESS);

	if (bIsMultipleFileFormat == XFALSE)
	{
		/* XMD file */
		metaStatus = MetaFileGetLegacyFileName((char*)pContext->dirPath, META_BUFFER_FILE_NUM(META_DESC_FILE,1), (char*)legacyfileName);
		META_GO_ERROR_1(metaStatus == META_SUCCESS,"MetaFileGetLegacyFileName failed, status=%u",metaStatus);
		metaStatus = addFileToFilesList(pContext, (char*)legacyfileName, (char*)legacyfileName);
		META_GO(metaStatus == META_SUCCESS);

		/* XMI file */
		metaStatus = MetaFileGetLegacyFileName((char*)pContext->dirPath, META_BUFFER_FILE_NUM(META_INDEX_FILE,1), (char*)legacyfileName);
		META_GO_ERROR_1(metaStatus == META_SUCCESS,"MetaFileGetLegacyFileName failed, status=%u",metaStatus);
		metaStatus = addFileToFilesList(pContext, (char*)legacyfileName, (char*)legacyfileName);
		META_GO(metaStatus == META_SUCCESS);

		/* XMA file */
		metaStatus = MetaFileGetLegacyFileName((char*)pContext->dirPath, META_BUFFER_FILE_NUM(META_ASSIGNMENTS_FILE,1), (char*)legacyfileName);
		META_GO_ERROR_1(metaStatus == META_SUCCESS,"MetaFileGetLegacyFileName failed, status=%u",metaStatus);
		metaStatus = addFileToFilesList(pContext, (char*)legacyfileName, (char*)legacyfileName);
		META_GO(metaStatus == META_SUCCESS);

		/* XMV file */
		metaStatus = MetaFileGetLegacyFileName((char*)pContext->dirPath, META_BUFFER_FILE_NUM(META_VALUES_FILE,1), (char*)legacyfileName);
		META_GO_ERROR_1(metaStatus == META_SUCCESS,"MetaFileGetLegacyFileName failed, status=%u",metaStatus);
		metaStatus = addFileToFilesList(pContext, (char*)legacyfileName, (char*)legacyfileName);
		META_GO(metaStatus == META_SUCCESS);

		/* XMJ file */
		metaStatus = MetaFileGetLegacyFileName((char*)pContext->dirPath, META_BUFFER_FILE_NUM(META_INDEX_FILE,0), (char*)legacyfileName);
		if (metaStatus == META_SUCCESS) /* the secoundary file doesn't have to appear */
		{
			metaStatus = addFileToFilesList(pContext, (char*)legacyfileName, (char*)legacyfileName);
			META_GO(metaStatus == META_SUCCESS);
		}

		/* XMB file */
		metaStatus = MetaFileGetLegacyFileName((char*)pContext->dirPath, META_BUFFER_FILE_NUM(META_ASSIGNMENTS_FILE,0), (char*)legacyfileName);
		if (metaStatus == META_SUCCESS) /* the secoundary file doesn't have to appear */
		{
			metaStatus = addFileToFilesList(pContext, (char*)legacyfileName, (char*)legacyfileName);
			META_GO(metaStatus == META_SUCCESS);
		}

		/* XMW file */
		metaStatus = MetaFileGetLegacyFileName((char*)pContext->dirPath, META_BUFFER_FILE_NUM(META_VALUES_FILE,0), (char*)legacyfileName);
		if (metaStatus == META_SUCCESS) /* the secoundary file doesn't have to appear */
		{
			metaStatus = addFileToFilesList(pContext, (char*)legacyfileName, (char*)legacyfileName);
			META_GO(metaStatus == META_SUCCESS);
		}

		/* fix the status, the status may have corrupted due to the secondary files */
		metaStatus = META_SUCCESS;

		bGcNeeded		= XFALSE;
		bSymLinkCreated = XFALSE;
		/* ignoring pVfileEndPacket, since there is no need at GC */

		/* leaving the function - the rest of the function is for non legacy export */
		META_GO_IMMEDIATE();
	}

	metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
	META_GO(metaStatus == META_SUCCESS);

	/* XMD file */
	metaStatus = copyFileToSubfolder(
							pContext,
							playConInfo.masterConHandle,
							META_DESC_FILE,
							META_BUFFER_FILE_NUM(META_DESC_FILE,1),
							XTRUE,
							XTRUE,
							pCopyBuffer,
							bufferLen);
	META_GO_ERROR_2(metaStatus == META_SUCCESS,
					"copyFileToSubfolder failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
	META_GO(metaStatus == META_SUCCESS);

	/* MTI file */
	metaStatus = copyFileToSubfolder(
							pContext,
							playConInfo.masterConHandle,
							META_MIT_INDEX_FILE,
							(unsigned int)META_BUFFER_FILE_NUM(META_MIT_INDEX_FILE,1),
							XTRUE,
							XTRUE,
							pCopyBuffer,
							bufferLen);
	META_GO_ERROR_2(metaStatus == META_SUCCESS,
					"copyFileToSubfolder failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
	META_GO(metaStatus == META_SUCCESS);

	/* MTA file */
	metaStatus = copyFileToSubfolder(
							pContext,
							playConInfo.masterConHandle,
							META_MIT_ASSIGN_FILE,
							(unsigned int)META_BUFFER_FILE_NUM(META_MIT_ASSIGN_FILE,1),
							XTRUE,
							XTRUE,
							pCopyBuffer,
							bufferLen);
	META_GO_ERROR_2(metaStatus == META_SUCCESS,
					"copyFileToSubfolder failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	/*	mblock need to be copy on the server if it is last mblock of the vfile
		(since the current recording of the shrec will change it)

		last mblock of the vfile is:
		A -	it is last mblock
			&& mblock_first_entry < end_vfile
		B -	mblock_first_entry < end_vfile
			&& next_mblock_first_entry >= end_vfile
		note: end_vfile is exclusive
	*/

	/*	mblock should be transfer to the client if it contains part of the vfile
		it can be detected:
		A. 	it is last mblock
			&& mblock_first_entry < end_vfile
		B. 	mblock_first_entry < end_vfile
			&& next_mblock_first_entry >= start_vfile
	*/

	/* calculate the vfile boundaries */
	XI64Add(&vfileEndTime, &vfileStartTime, &vfileTimeLength);

	metaStatus = MetaIndexGetOffset(pContext->playContextHandle,
									vfileStartTime,
									&vfileStartPacket);
	META_GO_ERROR_4(metaStatus == META_SUCCESS,
					"MetaIndexGetOffset [play.con 0x%lx] return ststus %s [%d] for vfile startTime %s",
					pContext->playContextHandle,
					MetaUtlStatusToString(metaStatus),
					metaStatus,
					MetaUtlXi64ToHex(vfileStartTime, hex64Buffer));

	metaStatus = MetaIndexGetOffset(pContext->playContextHandle,
									vfileEndTime,
									&vfileEndPacket);/*lint !e644 all the variables have been initialized */
	META_GO_ERROR_4(metaStatus == META_SUCCESS,
					"MetaIndexGetOffset [play.con 0x%lx] return ststus %s [%d] for vfile endTime %s",
					pContext->playContextHandle,
					MetaUtlStatusToString(metaStatus),
					metaStatus,
					MetaUtlXi64ToHex(vfileEndPacket, hex64Buffer));

	/*    XXXXXXXX.xma
	    & XXXXXXXX.xmv

	    NOTE: currently there is no handling for late assignment that effects the previous mblock,
	    If we want handle it, it will be easier to start read the mblock from the end */
	metaStatus = MetaMitGetFirstAssignMblock(
							pContext->playContextHandle,
							META_MIT_ATTRIBUTE_UNDEFINED,
							META_MIT_ATTRIBUTE_WAS_GCED,
							&assignMblock);
	META_GO_ERROR_2(metaStatus == META_SUCCESS,
					"MetaMitGetFirstAssignMblock failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	while	(assignMblock.mblockNum != META_INVALID_MBLOCK_NUM)/*lint !e644 all the variables have been initialized */
	{
		contextFile = assignMblock.mblockNum;

		metaStatus = MetaMitGetNextAssignMblock (
								pContext->playContextHandle,
								contextFile,
								META_MIT_ATTRIBUTE_UNDEFINED,
								META_MIT_ATTRIBUTE_WAS_GCED,
								&nextAssignMblock);
		META_GO_ERROR_2(metaStatus == META_SUCCESS,
						"MetaMitGetNextAssignMblock failed (metaStatus=%s [%d])",
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		/*lint -save -esym(960, 12.4) the condition doesn't have side effect in the right hand */
		if (	(	(nextAssignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
				&&	(XI64GR(&vfileEndPacket, &(assignMblock.refreshPacketNum))))
			||	(	(XI64GR(&vfileEndPacket, &(assignMblock.refreshPacketNum)))
				&&	(XI64GE(&(nextAssignMblock.refreshPacketNum), &vfileEndPacket))))/*lint !e645 all the variables have been initialized */
		{
			bCreateRealCopy = XTRUE;
		}
		else
		{
			bCreateRealCopy = XFALSE;
			bSymLinkCreated = XTRUE;
		}

		if (	(	(nextAssignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
				&&	(XI64GR(&vfileEndPacket, &(assignMblock.refreshPacketNum))))
			||	(	(XI64GR(&vfileEndPacket, &(assignMblock.refreshPacketNum)))
				&&	(XI64GE(&(nextAssignMblock.refreshPacketNum), &vfileStartPacket))))/*lint !e645 all the variables have been initialized */
		{
			bTransferToClient = XTRUE;
		}
		else
		{
			bTransferToClient = XFALSE;
			/* gc is needed since at least one file won't transfer to the client */
			bGcNeeded = XTRUE;
		}

		metaStatus = copyFileToSubfolder(
								pContext,
								playConInfo.masterConHandle,
								META_VALUES_FILE,
								(unsigned int)contextFile,
								bCreateRealCopy,
								bTransferToClient,
								pCopyBuffer,
								bufferLen);/*lint !e644 all the variables have been initialized */
		META_GO_ERROR_2(metaStatus == META_SUCCESS,
						"copyFileToSubfolder failed (metaStatus=%s [%d])",
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
		META_GO(metaStatus == META_SUCCESS);

		/* 	the first XMA of the vfile should also be copy since the prev assinments of the refresh assignments need to be updated.
			this situation can be detected when:
				the first file wasn't copied yet
				this file is relevant for the client
				the vfile start before the next mblock
		*/

		if (	(bFirstXmaCopied == XFALSE)
			&&	(bTransferToClient == XTRUE)
			&&	(nextAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
			&&	(XI64GR(&(nextAssignMblock.refreshPacketNum), &vfileStartPacket)))
		{
			bFirstXmaCopied = XTRUE;
			bCreateRealCopy = XTRUE;
		}

		metaStatus = copyFileToSubfolder(
								pContext,
								playConInfo.masterConHandle,
								META_ASSIGNMENTS_FILE,
								(unsigned int)contextFile,
								bCreateRealCopy,
								bTransferToClient,
								pCopyBuffer,
								bufferLen);/*lint !e644 all the variables have been initialized */
		META_GO_ERROR_2(metaStatus == META_SUCCESS,
						"copyFileToSubfolder failed (metaStatus=%s [%d])",
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
		META_GO(metaStatus == META_SUCCESS);

		assignMblock = nextAssignMblock;
	}

	/*	XXXXXXXX.xmi
		if the mblock.firstTime index mblocks files */
	metaStatus = MetaMitGetFirstIndexMblock(
							pContext->playContextHandle,
							META_MIT_ATTRIBUTE_UNDEFINED,
							META_MIT_ATTRIBUTE_WAS_GCED,
							&indexMblock);
	META_GO_ERROR_2(metaStatus == META_SUCCESS,
					"MetaMitGetFirstIndexMblock failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	while	(indexMblock.mblockNum != META_INVALID_MBLOCK_NUM) /*lint !e644 all variables have been initialized */
	{
		contextFile = indexMblock.mblockNum;

		metaStatus = MetaMitGetNextIndexMblock (
								pContext->playContextHandle,
								contextFile,
								META_MIT_ATTRIBUTE_UNDEFINED,
								META_MIT_ATTRIBUTE_WAS_GCED,
								&nextIndexMblock);
		META_GO_ERROR_2(metaStatus == META_SUCCESS,
						"MetaMitGetNextIndexMblock failed (metaStatus=%s [%d])",
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		if (	(	(nextIndexMblock.mblockNum == META_INVALID_MBLOCK_NUM)
				&&	(XI64GR(&vfileEndTime, &(indexMblock.firstIndexTime))))
			||	(	(XI64GR(&vfileEndTime, &(indexMblock.firstIndexTime)))
				&&	(XI64GE(&(nextIndexMblock.firstIndexTime), &vfileEndTime))))
		{
			bCreateRealCopy = XTRUE;
		}
		else
		{
			bCreateRealCopy = XFALSE;
			bSymLinkCreated = XTRUE;
		}

		if (	(	(nextIndexMblock.mblockNum == META_INVALID_MBLOCK_NUM)
				&&	(XI64GR(&vfileEndTime, &(indexMblock.firstIndexTime))))
			||	(	(XI64GR(&vfileEndTime, &(indexMblock.firstIndexTime)))
				&&	(XI64GE(&(nextIndexMblock.firstIndexTime), &vfileStartTime))))
		{
			bTransferToClient = XTRUE;
		}
		else
		{
			bTransferToClient = XFALSE;

			/* gc is needed since at least one file won't transfer to the client */
			bGcNeeded = XTRUE;
		}

		metaStatus = copyFileToSubfolder(
								pContext,
								playConInfo.masterConHandle,
								META_INDEX_FILE,
								(unsigned int)contextFile,
								bCreateRealCopy,
								bTransferToClient,
								pCopyBuffer,
								bufferLen);
		META_GO_ERROR_2(metaStatus == META_SUCCESS,
						"copyFileToSubfolder failed (metaStatus=%s [%d])",
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
		META_GO(metaStatus == META_SUCCESS);

		indexMblock = nextIndexMblock;
	}
	/*lint +esym(960, 12.4) */

META_EXIT_POINT:
	if (metaStatus == META_SUCCESS)
	{
		if (pbGcNeeded != NULL)
		{
			*pbGcNeeded = bGcNeeded;
		}
		if (pbSymLinkCreated != NULL)
		{
			*pbSymLinkCreated = bSymLinkCreated;
		}
		if (pVfileEndPacket != NULL)
		{
			*pVfileEndPacket = vfileEndPacket;
		}
	}

	return(metaStatus);
}

/* copy the file to sub folder,
if this file should be transfer to the client its names adds to the files list.
if this file may be changed during the GC / active recording a physical copy of the file need to be created.
the copy of the file done by using a buffer that received from upper layer */
static META_STATUS copyFileToSubfolder(
								EXPORT_CONTEXT		*pContext,
								META_CONTEXT 		masterCon,
								META_CONTEXT_FILE	contextBuffer,
								unsigned int		contextFile,
								XBOOL				bCreateRealCopy,
								XBOOL				bTransferToClient,
								uint8_t 			*pCopyBuffer,
								uint32_t			bufferLen)
{
	META_DEBUG_DEFINE_FUNC("copyFileToSubfolder");

	META_STATUS			metaStatus;
	META_MFS_FILE_NAME	fileName;
	META_MFS_FILE_NAME	srcFilePathAndName;
	META_MFS_FILE_NAME	destFileName; /* without the main folder name (only subFolder/FileName) */
	META_MFS_FILE_NAME	destFilePathAndName;
	META_MFS_FILE_NAME	subFolderFullPath;

	metaStatus = MetaGetFileName(
						masterCon,
						contextBuffer,
						contextFile,
						(char*)fileName);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_4 ("MetaGetFileName failed for play.con 0x%lx, master.con 0x%lx, status %s [%d]",
			pContext->playContextHandle,
			masterCon,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{
		/* Sanity */
		if ((bCreateRealCopy == XTRUE) && (bTransferToClient == XFALSE))
		{
			META_PRINT_ERROR_4 ("can't create a local copy of the file but not transfer it to the client. "

				"play.con 0x%lx, master.con 0x%lx, contextBuffer=%d, contextFile=%d",
								pContext->playContextHandle,
								masterCon,
								contextBuffer,
								contextFile);

			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_4 ("play.con=0x%lx, file %s, createRealCopy=%s, transferToClient=%s",
			pContext->playContextHandle,
			fileName,
			(bCreateRealCopy==XTRUE)?"true":"false",
			(bTransferToClient==XTRUE)?"true":"false");

		if (bTransferToClient == XTRUE)
		{
			strcpy((char*)destFileName, "");
			if (bCreateRealCopy == XTRUE)
			{
		        /*	Check that we are not about to exceed destFileName boundaries	*/
		        metaStatus = catWithoutBufferOverflow((char*)destFileName,
													  sizeof(destFileName),
													  (char*)pContext->subFolderName);
			}

			if (metaStatus == META_SUCCESS)
			{
		        /*	Check that we are not about to exceed destFileName boundaries	*/
		        metaStatus = catWithoutBufferOverflow((char*)destFileName,
													  sizeof(destFileName),
													  (char*)fileName);
		        if (metaStatus == META_SUCCESS)
			    {
				    metaStatus = addFileToFilesList(pContext, (char*)destFileName, (char*)fileName);
				}
			}
		}
	}


	if (metaStatus == META_SUCCESS)
	{
		if (bCreateRealCopy == XTRUE)
		{
		    /*	Check that we are not about to exceed srcFilePathAndName boundaries	*/
		    metaStatus = copyAndCatWithoutBufferOverflow((char*)srcFilePathAndName,
														  sizeof(srcFilePathAndName),
														 (char*)pContext->dirPath,
														 (char*)fileName);

		    if (metaStatus == META_SUCCESS)
            {
				/*	Check that we are not about to exceed destFilePathAndName boundaries	*/
		    	metaStatus = copyAndCatWithoutBufferOverflow((char*)destFilePathAndName,
															  sizeof(destFilePathAndName),
															 (char*)pContext->dirPath,
															 (char*)destFileName);
            }

		    if (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaFileCopyFile(
									(char*)srcFilePathAndName,
									(char*)destFilePathAndName,
									(void*)pCopyBuffer,
									bufferLen);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_2("MetaFileCopyFile failed (metaStatus=%s [%d])",
										MetaUtlStatusToString(metaStatus),
										metaStatus);
				}
			}
		}
		else
		{
		    /*	Check that we are not about to exceed subFolderFullPath boundaries	*/
		    metaStatus = copyAndCatWithoutBufferOverflow((char*)subFolderFullPath,
														  sizeof(subFolderFullPath),
														 (char*)pContext->dirPath,
														 (char*)pContext->subFolderName);
			if (metaStatus == META_SUCCESS)
			{
			    metaStatus = MetaFsCreateFolderSymlink((const char*)pContext->dirPath, (const char*)subFolderFullPath);
			    if (metaStatus != META_SUCCESS)
			    {
				    META_PRINT_ERROR_2("MetaFsCreateFolderSymlink failed (metaStatus=%s [%d])",
									    MetaUtlStatusToString(metaStatus),
									    metaStatus);
			    }
			}
		}
	}
	return metaStatus;
}

/* do a gc to the mblocks before the needed vfile and another gc to the mblock that after the needed vfile */
static META_STATUS gcSubFolder(
									const EXPORT_CONTEXT	*pContext,
									META_TIME				vfileStartTime,
									META_PACKET_NUM			vfileEndPacket)
{
	META_DEBUG_DEFINE_FUNC("gcSubFolder");

	META_CONTEXT				masterConHandle;
	META_MFS_FILE_PATH			subDirPath;
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	META_PACKET_NUM				vfileStartPkt;
	META_PACKET_NUM				gcStartLastPacket;
	META_PACKET_NUM				gcEndFirstPacket;
	META_PACKET_NUM				shrecStartPkt;
	META_PACKET_NUM				shrecEndPacket;
	XBOOL						bSessionOpened;
	PLAY_CONTEXT_INFO			playConInfo;

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer1;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus = META_SUCCESS;
	bSessionOpened = XFALSE;

	metaStatus = MetaUtlGetPlayContextInfo(pContext->playContextHandle, &playConInfo);
	META_GO(metaStatus == META_SUCCESS);

	/* open GC session*/
	/* building the subDirPath */

	/*	Check that we are not about to exceed subDirPath boundaries	*/
	metaStatus = copyAndCatWithoutBufferOverflow((char*)subDirPath,
												  sizeof(subDirPath),
												 (char*)pContext->dirPath,
												 (char*)pContext->subFolderName);
	META_GO_ERROR_0(metaStatus==META_SUCCESS, "copyAndCatWithoutBufferOverflow failed");

	subDirPath[strlen((const char*)subDirPath)-1u] = (char)0; /* removing the slash from the end of the path */
	metaStatus = MetaSupOpenGcSession(	(uint32_t)subDirPath,/*lint !e923 casting char* to int */
										XFALSE, /* not PFR Gc*/
										&masterConHandle);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"MetaSupOpenGcSession failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	/* calculating the gc end valuse*/
	bSessionOpened = XTRUE;
	metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(
										masterConHandle,
										&shrecEndPacket,
										NULL);/*lint !e644 all the variables have been initialized */

	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"MetaIndexGetLastRecordedPacketAndTimeByMaster failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	metaStatus = MetaIndexGetOffset(pContext->playContextHandle, vfileStartTime, &vfileStartPkt);
	META_GO_ERROR_2(metaStatus==META_SUCCESS,
					"MetaIndexGetOffset failed (metaStatus=%s [%d])",
					MetaUtlStatusToString(metaStatus),
					metaStatus);

	/* 	MSCQ1192253: we are doing gc start from 0 and not first entry to avoid case where gc not happaning
		due to assignment found before first entry, we are assuming that doing a gc twice on the same place is valid  */
	shrecStartPkt=Zero64;
	/* preform GC start */
	if (XI64GR(&vfileStartPkt, &shrecStartPkt))
	{
		/* since vfile end inclusive, need to reduce one from the gc end */
		XI64Sub (&gcStartLastPacket, &vfileStartPkt, &One64);

		META_PRINT_DEBUG_3(
			"[play.con=0x%lx] calling GC start, packet=%s : %s",
			pContext->playContextHandle,
			MetaUtlXi64ToHex(shrecStartPkt, hex64Buffer1),
			MetaUtlXi64ToHex(gcStartLastPacket, hex64Buffer2));

		metaStatus = MetaManGc( masterConHandle, shrecStartPkt, gcStartLastPacket);
		META_GO_ERROR_3(metaStatus == META_SUCCESS,
						"MetaManGc [hMc=0x%lx] failed (metaStatus=%s [%d])",
						masterConHandle,
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
		META_GO(metaStatus == META_SUCCESS);
	}

	/* preform GC End, if the shrec end > vfile end */
	if (XI64GR(&shrecEndPacket, &vfileEndPacket))
	{
		/* since gc start inclusive, need to add one to the vfile end */
		XI64Add (&gcEndFirstPacket, &vfileEndPacket, &One64);

		META_PRINT_DEBUG_2(
			"[play.con=0x%lx] calling GC end, start packet=%s",
			pContext->playContextHandle,
			MetaUtlXi64ToHex(gcEndFirstPacket, hex64Buffer1));

		metaStatus = MetaManGc( masterConHandle, gcEndFirstPacket, Invalid64);

		META_GO_ERROR_3(metaStatus == META_SUCCESS,
						"MetaSupGc [hMc=0x%lx] failed (metaStatus=%s [%d])",
						masterConHandle,
						MetaUtlStatusToString(metaStatus),
						metaStatus);

		metaStatus = updateStatusIfBusy(playConInfo.masterConHandle);
		META_GO(metaStatus == META_SUCCESS);
	}

META_EXIT_POINT:
	/* close GC session*/
	if (bSessionOpened == XTRUE)
	{
		tempStatus = MetaSupCloseGcSession(masterConHandle);
		if (tempStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2("MetaSupCloseGcSession failed (metaStatus=%s [%d])",
								MetaUtlStatusToString(metaStatus),
								metaStatus);
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = tempStatus;
			}
		}
	}
	return metaStatus;
}

/* update the this function should be called after performing the GC, since otherwise the file length may be changed */
static META_STATUS updateFilesLength(EXPORT_CONTEXT		  	*pContext)
{
	META_DEBUG_DEFINE_FUNC("updateFilesLength");

	uint32_t					i;
	META_STATUS 				metaStatus;
	META_MFS_FILE_NAME			fullFileName;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	META_PRINT_DEBUG_4(
		"[play.con=0x%lx] files path=%s, subFolder=%s, files list len = %d",
		pContext->playContextHandle,
		pContext->dirPath,
		pContext->subFolderName,
		pContext->numOfFiles);

	metaStatus = META_SUCCESS;
	for (i=0u; (i < pContext->numOfFiles) && (metaStatus == META_SUCCESS); i++)
	{
		/*	Check that we are not about to exceed fullFileName boundaries	*/
		metaStatus = copyAndCatWithoutBufferOverflow((char*)fullFileName,
													 sizeof(fullFileName),
													 (char*)pContext->dirPath,
													 (char*)pContext->pMdiFiles[i].sourceFileName);
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaGetFileLengthByName ((char*)fullFileName, &(pContext->pMdiFiles[i].fileLength));

			META_PRINT_DEBUG_5(
				"[play.con=0x%lx] # %d: src=%s, target=%s, length=%s",
				pContext->playContextHandle,
				i,
				pContext->pMdiFiles[i].sourceFileName,
				pContext->pMdiFiles[i].targetFileName,
				MetaUtlXi64ToHex(pContext->pMdiFiles[i].fileLength, hex64Buffer1));
		}
	}
	return metaStatus;
}

/*	creating a file that indifier the active export. the file name will be the folder name dot export folder number
	e.g. for S444/EXPORT03 the file name is S444.03*/
static META_STATUS markFolderForPowerCut(EXPORT_CONTEXT *pContext, META_MFS_FILE_PATH exportFolderNum)
{
	META_DEBUG_DEFINE_FUNC("markFolderForPowerCut");

	META_STATUS 			metaStatus;
	META_MFS_FILE_PATH		rootPath;
	META_MFS_FILE_PATH		pfrPath;
	META_MFS_FILE_NAME		pfrFileIdentifier;
	uint32_t				rootPathLen;
	FILE_HANDLE				fileHandle;

	META_PRINT_DEBUG_1( "exportFolderNum = %s", exportFolderNum);

	metaStatus = MetaMfsGetRootDir((char*)rootPath);
	if (metaStatus == META_SUCCESS)
	{
		strcat((char*)rootPath, SlashString);
		strcpy((char*)pfrPath, (char*)rootPath);
		strcat((char*)pfrPath, mdiPowerCutFolderName);

		META_PRINT_DEBUG_1( "pfrPath = %s", pfrPath);

		metaStatus =  MetaFileCreateDir	((uint32_t)pfrPath);

		if (metaStatus == META_SUCCESS)
		{
			META_PRINT_DEBUG_1( "folder \"%s\" was created for pfr", pfrPath);
		}
		else if (metaStatus == META_FAIL_ALREADY_EXIST)
		{
			/* that is legitimate that the folder is already exist */
			metaStatus = META_SUCCESS;
		}
		else
		{
			META_PRINT_ERROR_1( "fail to create folder \"%s\" for pfr", pfrPath);
		}
	}
	/* creating a file that indifier the active export. the file name will be the folder name dot export folder number
		e.g. for S444/EXPORT03 the file name is S444.03*/
	if (metaStatus == META_SUCCESS)
	{

		/*	Check that we are not about to exceed pfrFileIdentifier boundaries	*/
		metaStatus = copyAndCatWithoutBufferOverflow((char*)pfrFileIdentifier,
													 sizeof(pfrFileIdentifier),
													 (char*)pfrPath,
													 (char*)SlashString);
		if (metaStatus == META_SUCCESS)
		{
			/* assuming that the rootPath and the folder path are identical, except the suffix
				the suffix pattern should be "/S???/"
				??? is the folder number (the number length in unknown)		*/
			rootPathLen = strlen((const char*)rootPath);
			metaStatus = catWithoutBufferOverflow((char*)pfrFileIdentifier,sizeof(pfrFileIdentifier),(char*)(&pContext->dirPath[rootPathLen]));
			META_GO_FATAL_2(metaStatus==META_SUCCESS,"catBufferOverflow %s ,%s ",(char*)pfrFileIdentifier,(char*)(&pContext->dirPath[rootPathLen]));

			/*pfrFileIdentifier sould be the folder name including slash at the end
				replacing the slash by dot */
			pfrFileIdentifier[strlen((const char*)pfrFileIdentifier) - 1] = '.';

			/*copy the export number to the file name */
			metaStatus = catWithoutBufferOverflow((char*)pfrFileIdentifier,sizeof(pfrFileIdentifier), (char*)exportFolderNum);
			META_GO_FATAL_2(metaStatus==META_SUCCESS,"catBufferOverflow %s ,%s ",(char*)pfrFileIdentifier,(char*)exportFolderNum);

			/*removig the slash from the end of the file name */
			pfrFileIdentifier[strlen((const char*)pfrFileIdentifier) - 1] = 0;
			META_PRINT_DEBUG_1( "creating file '%s' for PFR", pfrFileIdentifier);

			strcpy ((char*)pContext->pfrIndicatorFileName, (char*)pfrFileIdentifier);


			/* creating the file */
			metaStatus = MetaFsOpen((char*)pfrFileIdentifier, META_ACCESS_MODE_CREATE, NULL, &fileHandle);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaFsFlush(fileHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaFsClose(fileHandle);
	}

META_EXIT_POINT:

	return metaStatus;
}

/* called during FPR, for each file that exist at metadata PFR polder.
	for each file, the folder that represented by the will be deleted */
static int fnRebootRecoveryNotify(char*					path,
								  char*				fileName)
{
	META_DEBUG_DEFINE_FUNC("fnRebootRecoveryNotify");

	META_STATUS				metaStatus;
	META_MFS_FILE_PATH		rmFilePath;
	META_MFS_FILE_PATH		rootPath;
	META_MFS_FILE_PATH		rmFolderPath;
	char 					*dotPosition;

	META_PRINT_DEBUG_2("called for dir '%s', file '%s'", path, fileName);

	/* deleting the folder the represented by the file */
	/* the file name convention is folder name . export number
		e.g. S444.12 represent the folder S444/EXPORT12 */

	metaStatus = MetaMfsGetRootDir((char*)rootPath);
	if (metaStatus == META_SUCCESS)
	{
		strcat((char*)rootPath, SlashString);
		strcpy((char*)rmFolderPath, (char*)rootPath);
		strcat((char*)rmFolderPath, (char*)fileName);

		/* replacing the '.' in the folder name with null */
		dotPosition = strstr((char*)rmFolderPath, ".");
		*dotPosition = 0;

		strcat((char*)rmFolderPath, SlashString);
		strcat((char*)rmFolderPath, SubFolderBaseName);
		dotPosition = strstr(fileName, ".");
		strcat((char*)rmFolderPath, (char*)(dotPosition + 1) ); /* adding 1, since the dot it self is redundant */

		metaStatus = MetaFileRemoveDir((unsigned long)rmFolderPath);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_WARN_3( "MetaFileRemoveDir %s failed, return statut = %s [%d] (changing status to success)",
						  rmFolderPath,
						  MetaUtlStatusToString(metaStatus),
						  metaStatus);
			metaStatus = META_SUCCESS;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/* deleting the file (that represent the export folder) */
		strcpy ((char*)rmFilePath, (char*)path);
		strcat ((char*)rmFilePath, SlashString);
		strcat ((char*)rmFilePath, (char*)fileName);

		metaStatus = MetaFsDelete((char*)rmFilePath);

		if(metaStatus != META_SUCCESS)
		{
			if(metaStatus == META_FAIL_FILE_NOT_FOUND)
			{
				META_PRINT_WARN_3("MetaFsDelete File %s failed, returns %s [%d]",
									rmFilePath,
									MetaUtlStatusToString(metaStatus),
									metaStatus);
			}
			else
			{
				META_PRINT_ERROR_3("MetaFsDelete File %s failed, returns %s [%d]",
									rmFilePath,
									MetaUtlStatusToString(metaStatus),
									metaStatus);
			}
		}
	}

	META_PRINT_DEBUG_2("the file %s, and the directory %s were removed",
						rmFilePath,
						rmFolderPath);

	return (metaStatus);
}

/* return status META_FAIL_BUSY in case of other operation that write data to disk (on the same directory) is running e.g. truncate */
static META_STATUS updateStatusIfBusy	(	META_CONTEXT	masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("updateStatusIfBusy");

	META_STATUS			 	metaStatus;
	MASTER_CONTEXT_INFO 	masterConInfo;

	metaStatus = MetaUtlGetMasterContextInfo(	 masterConHandle,
												 XTRUE,
												 &masterConInfo);

	/* there are no any other opertions active for this connection */
	if ((metaStatus == META_SUCCESS)
		&&  (	((masterConInfo.activeOperations & META_ACTIVE_OPERATION_TYPE_REFRESH)	!= META_ACTIVE_OPERATION_TYPE_UNDEF)
			||	((masterConInfo.activeOperations & META_ACTIVE_OPERATION_TYPE_FLUSH)	!= META_ACTIVE_OPERATION_TYPE_UNDEF)
			||	((masterConInfo.activeOperations & META_ACTIVE_OPERATION_TYPE_GC)		!= META_ACTIVE_OPERATION_TYPE_UNDEF)
			||	((masterConInfo.activeOperations & META_ACTIVE_OPERATION_TYPE_TRUNCATE)	!= META_ACTIVE_OPERATION_TYPE_UNDEF)
			||	(masterConInfo.bDirtyWrite == XTRUE)))
	{
		metaStatus = META_FAIL_BUSY;

		META_PRINT_DEBUG_1(	"changing status to busy (other writing was performed during export) [m.con=0x%lx]",
							masterConHandle);
	}

	return metaStatus;
}

/* add file name to the files list that return from export */
static META_STATUS addFileToFilesList(	EXPORT_CONTEXT	*pContext,
										const char* 			sourceFileName,
										const char* 			targetFileName)
{
	META_DEBUG_DEFINE_FUNC("addFileToFilesList");

	META_STATUS			 	metaStatus;

	if (pContext->numOfFiles < MaxNumOfExportFiles)
	{
		strcpy ((char*)pContext->pMdiFiles[pContext->numOfFiles].sourceFileName, sourceFileName);
		strcpy ((char*)pContext->pMdiFiles[pContext->numOfFiles].targetFileName, targetFileName);
		pContext->numOfFiles++;
		metaStatus = META_SUCCESS;
	}
	else
	{
		META_PRINT_ERROR_4 ("[play.con=0x%lx] can't add the file %s to the transfer list, "
							"the transfer list (len=%d) is full (max=%d)",
							pContext->playContextHandle,
							targetFileName,
							pContext->numOfFiles,
							MaxNumOfExportFiles);

		metaStatus = META_FAILURE;
	}
	return metaStatus;

}

/******************************************************************************
*
* copyAndCatWithoutBufferOverflow -- checks for potential buffer overflow
*	for copy and cut operation. If OK, performs "strcpy and strcat".
*
* INPUTS
*		destString
*		scrString1
*		scrString2
*
* OUTPUTS
*		returns			META_SUCCESS or META_FAILURE
*
******************************************************************************/
static META_STATUS copyAndCatWithoutBufferOverflow(	char	*destString,
													int		destStringSize,
													char	*srcString1,
													char	*srcString2)
{
	META_DEBUG_DEFINE_FUNC("copyAndCatWithoutBufferOverflow");

	int		metaStatus;
	int		srcStringSize1;
	int		srcStringSize2;
	int		returnedLen;

	metaStatus = META_SUCCESS;

	srcStringSize1 = strlen(srcString1);
	srcStringSize2 = strlen(srcString2);
	returnedLen = snprintf(destString, destStringSize, "%s%s", srcString1, srcString2);

	/* The return value is compiler depend. If the string is too long the return value can be higher than size or -1 */
	if ((returnedLen >= destStringSize) || (returnedLen == -1))
	{
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_4( "Exceeding destString boundaries: "
							"destStringSize=%d, srcStringSize1=%d, srcStringSize2=%d, returnedLen=%d",
							destStringSize,
							srcStringSize1,
							srcStringSize2,
							returnedLen);
	}

	return (metaStatus);
}

/******************************************************************************
*
* catWithoutBufferOverflow -- checks for potential buffer overflow
*	for cut operation. If, OK performs "strcat".
*
* INPUTS
*		destString
*		scrString
*
* OUTPUTS
*		returns			META_SUCCESS or META_FAILURE
*
******************************************************************************/
static META_STATUS catWithoutBufferOverflow(char		*destString,
										    int			destStringSize,
										    char		*srcString)
{
	META_DEBUG_DEFINE_FUNC("catWithoutBufferOverflow");

	META_STATUS		metaStatus;
	int				destStringActualSize;
	int				srcStringSize;
	int				returnedLen;

	metaStatus = META_SUCCESS;

	/*	Check that we are not about to exceed destString boundaries	*/
	destStringActualSize = strlen(destString);
	srcStringSize = strlen(srcString);

	returnedLen = snprintf(destString, destStringSize, "%s%s", destString, srcString);

	/* The return value is compiler depend. If the string is too long the return value can be higher than size or -1 */
	if ((returnedLen >= destStringSize) || (returnedLen == -1))
	{
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_4( "Exceeding destString boundaries: "
							"destString size=%d, destStringActualSize=%d, srcStringSize=%d, returnedLen=%d",
							srcStringSize,
							destStringActualSize,
							srcStringSize,
							returnedLen);
	}

	return(metaStatus);
}
