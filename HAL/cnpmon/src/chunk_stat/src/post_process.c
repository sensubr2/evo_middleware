/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <string.h>
#include <stdio.h>
#include "xdebug_ng.h"
#include "xporting.h"
#include "xtvfsapi.h"
#include "xi64api.h"
#include "chunk_stat_task.h"
#include "post_process.h"
#include "post_process_internal.h" 

XDEBUG_DEFINE_FILE(__FILE__, CHUNK_STAT) 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*holding context information*/
typedef struct POST_PROCESS_ContextInfo
{
	POST_PROCESS_HANDLE		postProcessHandle;
	ASSET_POST_PROCESSING_RESULTS resultsCb;
	void *userData;

}POST_PROCESS_ContextInfo;

#define PACKET_SIZE 188 /* in bytes */
#define  MAX_SESSIONS	2
#define MERGE_FILE_NAME     "merge.str"

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Local Variables
\*****************************************************************************/

/* Semaphore for global variables */
static void		*PostProcessSemaphore;
static POST_PROCESS_ContextInfo ContextInfo[MAX_SESSIONS];

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/

PRVFUNC void releaseContext(XUSHORT	i);
PRVFUNC XLONG requestSem(void);
PRVFUNC XLONG releaseSem(void);
PRVFUNC XUSHORT searchForHandle(POST_PROCESS_HANDLE	postProcessHandle);
PRVFUNC XSTATUS stichFiles(char *assetA,
				   char *assetB,
				   CHUNKSTAT_HANDLE assetAChunksHandle,
				   CHUNKSTAT_HANDLE assetBChunksHandle);
PRVFUNC XSTATUS GetDirName(const char  *path,char        dir[]);
PRVFUNC long getChunkOffsetInClusters(CHUNKSTAT_HANDLE chunksHandle,XUSHORT chunkId,long clusterSizePackets);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

CHUNKSTAT_STATUS POST_PROCESS_Init()
{
	XUSHORT i;

	/* Init the post process contexts */
	for (i = 0; i < MAX_SESSIONS; i++)
	{
		releaseContext(i);
	}

	if (X_NDS_OS_CreateSemaphore (&PostProcessSemaphore, 1) != X_NDS_OS_STATUS_OK)
	{
		return CHUNKSTAT_STATUS_ERROR;
	}

	return CHUNKSTAT_STATUS_OK;
}

/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_OpenSession(POST_PROCESS_HANDLE *handle,
										  ASSET_POST_PROCESSING_RESULTS postprocessResultsCbFn,
										  void *userData)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_OpenSession)

	XUSHORT		i;
	*handle = POST_PROCESS_NULL_HANDLE;

	XERR_AB(postprocessResultsCbFn != NULL && handle != NULL );

	XDEBUG_MILESTONE_1(0u,"called with cb=%u",postprocessResultsCbFn);

	XERR_GO(requestSem() == X_NDS_OS_STATUS_OK);

	for (i = 0; i < MAX_SESSIONS; i++)
	{
		/*free spot*/
		if (ContextInfo[i].postProcessHandle == POST_PROCESS_NULL_HANDLE)
		{
			break;
		}
	}

	XERR_GO(releaseSem() == X_NDS_OS_STATUS_OK);
	
	XERR_AB(i != MAX_SESSIONS); /*contexts array is full*/ 

	*handle = i+1;
	ContextInfo[i].postProcessHandle = *handle;
	ContextInfo[i].resultsCb = postprocessResultsCbFn;
    ContextInfo[i].userData = userData;

	XDEBUG_MILESTONE_1(0u,"successful.postProcessHandle=%u",*handle);
				
	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;

}

/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_CloseSession(POST_PROCESS_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_CloseSession)

	XUSHORT		i;

	XDEBUG_MILESTONE_1(0u,"called with handle=%u",handle);

	XERR_GO(requestSem() == X_NDS_OS_STATUS_OK);

	XERR_GO ((i = searchForHandle(handle)) != MAX_SESSIONS);

	releaseContext(i);

	XERR_GO(releaseSem() == X_NDS_OS_STATUS_OK);

	XDEBUG_MILESTONE_1(0u,"successful for handle=%u",handle);
				
	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;

}

/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_MergeAssets(POST_PROCESS_HANDLE handle,char *assetADir,char *assetBDir)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_MergeAssets)

	CHUNKSTAT_MSG msg;

	XERR_GO((assetADir!=NULL) && (assetBDir!=NULL));

	XDEBUG_MILESTONE_3(0u,"called with (handle=%u, assetA=%s, assetB=%s)",
					   handle,assetADir,assetBDir);

	XERR_GO (searchForHandle(handle) != MAX_SESSIONS); /* handle exists */

	msg.type = CHUNKSTAT_MSG_TYPE_MERGE;
	msg.params.mergeParams.postProcessHandle = handle;

	XERR_GO(XMW_GetFullStreamName (assetADir,msg.params.mergeParams.assetA) == XSTATUS_OK);
	XERR_GO(XMW_GetFullStreamName (assetBDir,msg.params.mergeParams.assetB) == XSTATUS_OK);
	
	CHUNKSTAT_TASK_SendMesg(msg);

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;

}

/*===========================================================================*/
CHUNKSTAT_STATUS POST_PROCESS_PadAsset(POST_PROCESS_HANDLE handle,char *asset)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_PadAsset)

	CHUNKSTAT_MSG msg;

	XERR_GO(asset!=NULL);

	XDEBUG_MILESTONE_2(0u,"called with (handle=%u, asset=%s)",handle,asset);

	XERR_GO (searchForHandle(handle) != MAX_SESSIONS); /* handle exists */

	msg.type = CHUNKSTAT_MSG_TYPE_PAD;
	msg.params.padParams.postProcessHandle = handle;
	strncpy(msg.params.padParams.fileNameToPad,asset,MAX_FILE_PATH_NAME-1);
	
	CHUNKSTAT_TASK_SendMesg(msg);

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;

}

/*===========================================================================*/
void POST_PROCESS_MergeAssets_Internal(POST_PROCESS_HANDLE handle,
												   char *assetA,
												   char *assetB)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_MergeAssets_Internal)

	CHUNKSTAT_HANDLE chunksFileHandleA = CHUNKSTAT_NULL_HANDLE;
	CHUNKSTAT_HANDLE chunksFileHandleB = CHUNKSTAT_NULL_HANDLE;
	CHUNKSTAT_STATUS chunksStat;
	char assetADir[MAX_FILE_PATH_NAME];
	char assetBDir[MAX_FILE_PATH_NAME];
	XUSHORT i;
    POST_PROCESS_OPERATION_STATUS mergeStat = E_POST_PROCESS_OPERATION_STATUS_FAILED;

	XDEBUG_MILESTONE_1(0u,"called with handle=%u",handle);

	XERR_AB ((i = searchForHandle(handle)) != MAX_SESSIONS);

	/* open chunks data for both files */
	XERR_GO(GetDirName(assetA,assetADir) == XSTATUS_OK);
	XERR_GO(GetDirName(assetB,assetBDir) == XSTATUS_OK);

	chunksStat = CHUNKSTAT_OpenSession(assetBDir,&chunksFileHandleB ,XFALSE);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);

	chunksStat = CHUNKSTAT_OpenSession(assetADir,&chunksFileHandleA ,XFALSE);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);

	/* set internal data of chunks as not valid,in order to handle power failure during the merge process */ 
	chunksStat = CHUNKSTAT_SetChunksValidation(chunksFileHandleB,XFALSE);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);

	chunksStat = CHUNKSTAT_SetChunksValidation(chunksFileHandleA,XFALSE);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);

	chunksStat = CHUNKSTAT_FlushSession(chunksFileHandleB);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);

	chunksStat = CHUNKSTAT_FlushSession(chunksFileHandleA);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);

	/* stiching */
    XERR_GO(stichFiles(assetA,assetB,chunksFileHandleA,chunksFileHandleB) == XSTATUS_OK);

	/* close chunks data for both files */
	chunksStat = CHUNKSTAT_CloseSession(chunksFileHandleB);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);

	/* the merged file is now assetA, data is valid only for this file */
	chunksStat = CHUNKSTAT_SetChunksValidation(chunksFileHandleA,XTRUE);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);

	chunksStat = CHUNKSTAT_CloseSession(chunksFileHandleA);
	XERR_GO(chunksStat == CHUNKSTAT_STATUS_OK);
    
	mergeStat = E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL;
	XDEBUG_MILESTONE_1(0u,"merge successful handle=%u",handle);

XDEBUG_EXIT_POINT
/* closing chunk stat in case of an error */
if(mergeStat != E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL)
{
	if(chunksFileHandleB != CHUNKSTAT_NULL_HANDLE)
	{
		CHUNKSTAT_CloseSession(chunksFileHandleB);
	}
	if(chunksFileHandleA != CHUNKSTAT_NULL_HANDLE)
	{
		CHUNKSTAT_CloseSession(chunksFileHandleA);
	}
}

/* reporting merge results */
if((i != MAX_SESSIONS) && (ContextInfo[i].resultsCb!= NULL))
{
	ContextInfo[i].resultsCb(handle,
			E_POST_PROCESS_OPERATION_MERGE_ASSETS,
			mergeStat,
			ContextInfo[i].userData);
}

}

/*===========================================================================*/
void POST_PROCESS_PadAsset_Internal(POST_PROCESS_HANDLE handle,char *asset)
{
	XDEBUG_DEFINE_FUNC(POST_PROCESS_PadAsset_Internal)

	XUSHORT i;

	XDEBUG_MILESTONE_1(0u,"called with handle=%u",handle);

	XERR_AB ((i = searchForHandle(handle)) != MAX_SESSIONS);

    /* TODO: implementation will be only in next phase */

XDEBUG_EXIT_POINT
if((i != MAX_SESSIONS) && (ContextInfo[i].resultsCb!= NULL))
{
	ContextInfo[i].resultsCb(handle,
			E_POST_PROCESS_OPERATION_PADDING_ASSET,
			E_POST_PROCESS_OPERATION_STATUS_SUCCSESSFUL,
			ContextInfo[i].userData);
}

}

/*****************************************************************************\
  \Local Functions bodies
\*****************************************************************************/


/******************************************************************************
 *
 * releaseContext -- release context with received index 
 *
 * INPUTS
 *	   i        context index
 *
 *
 ******************************************************************************/
PRVFUNC void releaseContext(XUSHORT	i)
{
	if (i >= MAX_SESSIONS)
		return;

    ContextInfo[i].postProcessHandle = POST_PROCESS_NULL_HANDLE;
    ContextInfo[i].resultsCb = NULL;
	ContextInfo[i].userData = NULL;
}

/******************************************************************************
 *
 * requestSem -- requesting chunkStat semaphore
 *
 *
 ******************************************************************************/
PRVFUNC XLONG requestSem(void)
{
	XDEBUG_DEFINE_FUNC(requestSem)

	XLONG stat;

	if ((stat = X_NDS_OS_RequestSemaphore(PostProcessSemaphore)) != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_ASSERT_ZERO("Request semaphore failed");
	}

	return(stat);

}

/******************************************************************************
 *
 * releaseSem -- releasing chunkStat semaphore
 *
 *
 ******************************************************************************/
PRVFUNC XLONG releaseSem(void)
{
	XDEBUG_DEFINE_FUNC(releaseSem)

	XLONG stat;

	if ((stat = X_NDS_OS_ReleaseSemaphore(PostProcessSemaphore)) != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_ASSERT_ZERO("Release semaphore failed");
	}

	return(stat);
}

/******************************************************************************
 *
 * searchForHandle -- Searching for the given handle, in the open session data 
 *                    structure.
 *
	INPUTS:
 *
 *	   handle        context handle
 *
 *	RETURN:
 *
 *	context index - if the context exist
 *
 *	MAX_SESSIONS  - if the context is not found
 *
 ******************************************************************************/
PRVFUNC XUSHORT searchForHandle(POST_PROCESS_HANDLE	postProcessHandle)
{
	XDEBUG_DEFINE_FUNC(searchForHandle)

	XUSHORT i;

	for (i = 0; i < MAX_SESSIONS; i++)
	{
		if ( ContextInfo[i].postProcessHandle == postProcessHandle)
		{
				return(i);
		}
	}

	XDEBUG_ASSERT_ZERO("handle does not exists");

	return MAX_SESSIONS;

}

/******************************************************************************
 *
 * stichFiles -- stiching the given files into one new merged file.
 *               Done by call XTVFS to cut and append the first set of consecutive
 *				 good chunks from instance A to file C.
 *				 For each chunk with missing packets in instance A, if a better 
 * 				 copy of that chunk exists in instance B, call XTVFS to append
 *				 the chunk from instance B to file C. if successful - updata the
 *				 status of the chunks in instance A. if fails - delete instance C
 *				 and report that the merge had failed. in the end, instance A
 *				 and B got deleted, and instance C move to instane A.
 *               The merged file holds only completed chunks.
 *                    
 *	INPUTS:
 *			assetA - instance A of the content. 
 *			assetB- instance B of the content
 *          assetAChunksHandle - chunks handle for instance A
 *			assetBChunksHandle - chunks handle for instance B
 *	   
 *
 *	RETURN:
 *			XSTATUS_OK - if successful 
 *			XSTATUS_ERROR - if an error accured
 *
 ******************************************************************************/
PRVFUNC XSTATUS stichFiles(char *assetA,
				   char *assetB,
				   CHUNKSTAT_HANDLE assetAChunksHandle,
				   CHUNKSTAT_HANDLE assetBChunksHandle)
{
	XDEBUG_DEFINE_FUNC(stichFiles)

	char resultFileName[MAX_FILE_PATH_NAME];
	XTVFS_REMAP_SESSION remapHandle = -1;
	XTVFSSTATUS xtvfsStat;
	CHUNKSTAT_CHUNK_STATE chunkStat;
	XUSHORT numChunkAssetA;
	XUSHORT numChunkAssetB;
	XULONG chunkSizeBytes;
	XUSHORT i = 0;
	XUSHORT chunkIdToCopyFrom = 0;
	XULONG chunkOffsetCluster;
	XULONG clustersCount;
	XULONG mappedClustersCount;
	CHUNKSTAT_HANDLE curChunksHandle = assetAChunksHandle;
	CHUNKSTAT_HANDLE otherChunksHandle = assetBChunksHandle;
	CHUNKSTAT_HANDLE temp;
	XTVFS_SESSION_SOURCE_ID sourceFileId;
	long clusterSizeBytes;
	XTVFSFileStatus fileInfo;
	XULONG mergedChunkOffset;

	/* the merged file will be in the same directory of the assetA recording file */
	XERR_GO(GetDirName(assetA,resultFileName) == XSTATUS_OK);
	snprintf(resultFileName,MAX_FILE_PATH_NAME,"%s\\%s",resultFileName,MERGE_FILE_NAME);

	XERR_GO(XTVFS_stat(assetA,&fileInfo) == XTVFS_SUCCEED);
	clusterSizeBytes = fileInfo.st_blksize;

	xtvfsStat = XTVFS_RemapSessionOpen(assetA,assetB,resultFileName, &remapHandle);
	XERR_GO(xtvfsStat == XTVFS_SUCCEED);

	XERR_GO(CHUNKSTAT_GetNumChunks(assetAChunksHandle,&numChunkAssetA) == CHUNKSTAT_STATUS_OK);
	XERR_GO(CHUNKSTAT_GetNumChunks(assetBChunksHandle,&numChunkAssetB) == CHUNKSTAT_STATUS_OK);
	XERR_GO(numChunkAssetA == numChunkAssetB); /* same content should have the same chunks number */

	mergedChunkOffset = 0;

	while(i<numChunkAssetA)
	{
		chunkOffsetCluster = getChunkOffsetInClusters(curChunksHandle,i,clusterSizeBytes/PACKET_SIZE);
		XERR_GO(chunkOffsetCluster != -1);
		clustersCount = 0;
		chunkIdToCopyFrom = i;

		while(i<numChunkAssetA)
		{
			XERR_GO(CHUNKSTAT_GetChunkStatus(curChunksHandle,i,&chunkStat) == CHUNKSTAT_STATUS_OK);
			/* chunk is complete - */
			if((chunkStat == E_CHUNKSTAT_STATE_RECORDED_COMPLETE) || 
			   (chunkStat == E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE))
			{
				XERR_GO(CHUNKSTAT_GetActualChunkSize(curChunksHandle,i,&chunkSizeBytes) == CHUNKSTAT_STATUS_OK); 
				/* setting chunk information */
				XERR_GO(CHUNKSTAT_SetChunkStatus(assetAChunksHandle,i,chunkStat) == CHUNKSTAT_STATUS_OK);
				XERR_GO(CHUNKSTAT_SetActualChunkSize(assetAChunksHandle,i,chunkSizeBytes) == CHUNKSTAT_STATUS_OK); 
				XERR_GO(CHUNKSTAT_SetActualOffset(assetAChunksHandle,i,mergedChunkOffset) == CHUNKSTAT_STATUS_OK); 

				/*chunk size is aligned to 2 clusters. in case that the chunk is not fully arrived,
				it is possible that the number of bytes arrived are not alligned, so need to alligned it*/ 
				if((chunkSizeBytes%(clusterSizeBytes*2)) != 0)
				{
					chunkSizeBytes = ((chunkSizeBytes/(clusterSizeBytes*2))*clusterSizeBytes*2) + (clusterSizeBytes*2);

				}
			
				mergedChunkOffset += chunkSizeBytes/PACKET_SIZE;   
				clustersCount += chunkSizeBytes/clusterSizeBytes; 
				i++;
			}
			/* chunk is not complete, or this is the last chunk */
			if((chunkStat != E_CHUNKSTAT_STATE_RECORDED_COMPLETE && 
			   (chunkStat != E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE)) ||
			   (i==numChunkAssetA))
			{
				if(clustersCount != 0)
				{
					if(curChunksHandle == assetAChunksHandle )
					{
						sourceFileId = XTVFS_SESSION_SOURCE1;
					}
					else
					{
						sourceFileId = XTVFS_SESSION_SOURCE2;
					}
					XDEBUG_LOW_REPORT_5(0u,"calling to XTVFS_RemapClusters. remap chunks %u to %u. sourceFileId=%u chunkOffsetCluster=%u clustersCount=%u",
						chunkIdToCopyFrom,
						i-1,
						sourceFileId,
						chunkOffsetCluster,
						clustersCount);
					xtvfsStat = XTVFS_RemapClusters (remapHandle,sourceFileId,chunkOffsetCluster,clustersCount,&mappedClustersCount);
					XERR_GO(xtvfsStat == XTVFS_SUCCEED);
					XERR_GO_P(mappedClustersCount,clustersCount);
				}
				break;
			}
		}

		/* current chunk is not complete in the current file */
		if(i<numChunkAssetA)
		{
			/* checking if current chunk is complete in the second file */
			XERR_GO(CHUNKSTAT_GetChunkStatus(otherChunksHandle,i,&chunkStat) == CHUNKSTAT_STATUS_OK);
			if((chunkStat == E_CHUNKSTAT_STATE_RECORDED_COMPLETE) || 
			   (chunkStat == E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE))
			{
				/* moving to the second file */
					temp = curChunksHandle;
					curChunksHandle = otherChunksHandle;
					otherChunksHandle = temp;
			}
			else /* chunk is missing in both files. skipping this chunk */
			{
				/* setting chunk information */
				XERR_GO(CHUNKSTAT_SetChunkStatus(assetAChunksHandle,i,E_CHUNKSTAT_STATE_FAILED) == CHUNKSTAT_STATUS_OK);					 
				XERR_GO(CHUNKSTAT_SetActualChunkSize(assetAChunksHandle,i,0) == CHUNKSTAT_STATUS_OK);
				i++;
			}
		}
	}

	if(XTVFS_RemapSessionClose(remapHandle) != XTVFS_SUCCEED)
	{
		return XSTATUS_ERROR;
	}
	
	XERR_GO(XTVFS_Rename(resultFileName,assetA) == XTVFS_SUCCEED);

	return XSTATUS_OK;

XDEBUG_EXIT_POINT
if(remapHandle!=-1)
{
    XTVFS_RemapSessionClose(remapHandle);
	XTVFS_Delete(resultFileName);
}
	return XSTATUS_ERROR;

}

/*===========================================================================*/
PRVFUNC XSTATUS GetDirName(const char  *path,char        dir[])
{
    XDEBUG_DEFINE_FUNC(GetDirName)

    XSTATUS status = XSTATUS_OK;
    int i;

    /* if assert fails filename path is too long */
    XDEBUG_ASSERT(strlen(path) < MAX_FILE_PATH_NAME);
    
    strncpy(dir, path,MAX_FILE_PATH_NAME);

    /* find index of first path separator from the end */
    for (i = strlen(dir); (dir[i] != '\\') && (i != 0); i--) 
    {
	; 
    }

    if (i == 0)
    {
	/* note that we are NOT asserting here, as it is possible that
	   path does not contain directory. leave decision to caller */
	XDEBUG_ERROR_1(0u,"Separator was not found in given path %s; "
		       "Check separator", path);
	status = XSTATUS_ERROR;
    }
    
    /* set '\0' instead of the last path separator */
    dir[i] = 0;
    
    return status;
}

/*===========================================================================*/
PRVFUNC long getChunkOffsetInClusters(CHUNKSTAT_HANDLE chunksHandle,XUSHORT chunkId,long clusterSizePackets)
{
	XDEBUG_DEFINE_FUNC(getChunkOffsetInClusters)

	long chunkOffsetCluster;
	XULONG chunkOffsetPackets;
	CHUNKSTAT_STATUS chunkStat;

	chunkStat = CHUNKSTAT_GetActualOffset(chunksHandle,chunkId,&chunkOffsetPackets);
	if (chunkStat == CHUNKSTAT_STATUS_NOT_INITIALIZE)
	{
		return 0;
	}
	if (chunkStat != CHUNKSTAT_STATUS_OK)
	{
		return -1;
	}

	chunkOffsetCluster = chunkOffsetPackets/clusterSizePackets;  /* clusterOffset = Offset / clusterSize */

	return (chunkOffsetCluster);

}

/* EOF */
