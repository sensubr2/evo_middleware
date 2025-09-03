/*
    Copyright (c) NDS Limited 2009
 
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

#include <stdio.h>
#include <string.h>
#include "xporting.h"	
#include "xtvfsapi.h"
#ifdef SAM_API_SUPPORT
#include "sam.h"
#endif

#include "chunk_stat.h"
#include "xdebug_ng.h"
#include "chunk_stat_version.h"
#include "xtv_version.h"
#ifdef HDI_SYS
#include "chunk_stat_task.h"
#include "post_process_internal.h"
#endif

#ifdef XTVSER_DAI_BDL_DELIVERY
#include "diag_log.h"
#include "diag_pmon.h"
#endif
#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef SAM_API_SUPPORT
#define MHC_CNPMON_CLIENT  1
#endif


XDEBUG_DEFINE_VAR(CHUNK_STAT)
XDEBUG_DEFINE_FILE(__FILE__,CHUNK_STAT)	

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef HDI_SYS
#define  MAX_CONTEXTS	4  /* allowing 2 recordings, 1 merges */
#else
#define MAX_CONTEXTS	2 /* allowing 2 recordings */
#endif /* HDI_SYS */

#define  MAX_CHUNKS		2000 /* TODO - should this number is enough? */
#define  NUM_CHUNKS_BYTES	2   
#define	 VERSION			3
#define	 VERSION_BYTES		1
#define  IS_VALID_DATA_BYTES  1
#define  CHUNKS_FILE_NAME	"CHUNKS.DAT"

#define CHUNKSTAT_NAME "CNPMON"

/*holding one chunk information*/
typedef struct CHUNKSTAT_ChunkData
{
	XULONG			 expectedChunkSize;  /* in bytes */
	XULONG			 actualChunkSize;  /* in bytes */
	XULONG			 expectedOffset;	/* in packets */
#ifdef HDI_SYS
	XULONG			 actualOffset; /* in packets */
#endif /* HDI_SYS */
    CHUNKSTAT_STATUS chunkStatus;
	
}CHUNKSTAT_ChunkData;

/*holding context information*/
typedef struct CHUNKSTAT_ContextInfo
{
	CHUNKSTAT_HANDLE		chunksHandle;
	XUSHORT					numChunks;               
#ifdef SAM_API_SUPPORT
	XLONG				    fileHandle;
#else
	xtvfsFile				fileHandle;
#endif
#ifdef HDI_SYS
	unsigned char is_valid_data; /* chunks data can become invalid during the stiching process */
#endif /* HDI_SYS */
	CHUNKSTAT_ChunkData		chunksData[MAX_CHUNKS]; 
	char					filePath[MAX_FILE_PATH_NAME];
	XUSHORT					numClients;
	XUSHORT					header_flushed; /* indicate whether header info have been flushed to file or not */
	XULONG                 	toFlushChunkId;
	

}CHUNKSTAT_ContextInfo;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Local Variables
\*****************************************************************************/


static CHUNKSTAT_ContextInfo ContextInfo[MAX_CONTEXTS];

#ifdef XTVSER_DAI_BDL_DELIVERY
DIAG_LOG_uiSegmentId_t CHUNK_diag_segment_id  = DIAG_LOG_INVALID_SEGMENTID;
#endif

/* Semaphore for global variables */
static void		*ChunkStatSemaphore = XNULL;
XULONG ChunkStatSemLockingThreadID = 0xFFFFFFFF;
XULONG ChunkStatSemCount = 0;

static CHUNKSTAT_INIT_STATUS	InitStat = E_CHUNKSTAT_INIT_STATUS_NOT_INITIALIZED;
static const char *CHUNK_STAT_VersionString = XTVSER_VERSION_STRING_F("CHUNK_STAT", CHUNK_STAT_VERSION, "");


/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/


PRVFUNC void releaseContext(XUSHORT	i);
PRVFUNC XUSHORT searchForHandle(CHUNKSTAT_HANDLE handle);
PRVFUNC XLONG requestSem();
PRVFUNC XLONG releaseSem();
PRVFUNC XTVFSSTATUS loadChunksData(XUSHORT i);
PRVFUNC XTVFSSTATUS loadChunksHeader(xtvfsFile fileHandle, XUSHORT *numChunks);
PRVFUNC char *chunkStateToString(CHUNKSTAT_CHUNK_STATE chunkState);
PRVFUNC XULONG XI64Low(const XI64 *value);
PRVFUNC XLONG XI64Hi(const XI64 *value);

#ifdef SAM_API_SUPPORT
static XTVFSSTATUS convertToXtvFsStatus(SAM_STATUS sam_status);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_Init(void)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_Init)

	XUSHORT		i;
	XSTATUS xdebug_status;
	CHUNKSTAT_STATUS cs_status = CHUNKSTAT_STATUS_ERROR;
#ifdef XTVSER_DAI_BDL_DELIVERY
    SYSTEM_STATUS diag_log_status;
#endif

	/*not reentrance*/
	if(InitStat != E_CHUNKSTAT_INIT_STATUS_NOT_INITIALIZED)
		return CHUNKSTAT_STATUS_OK;

	InitStat = E_CHUNKSTAT_INIT_STATUS_INITIALIZING;

	xdebug_status = XDEBUG_REGISTER(CHUNK_STAT,XTRUE,NORMAL_DEBUG,CHUNK_STAT_VersionString,NULL);

	XERR_AB((xdebug_status != XSTATUS_IN_USE) && (xdebug_status != XSTATUS_NOT_AVAILABLE));

	XDEBUG_LOW_REPORT_0(0u, "CHUNKSTAT_Init is called");

	/* Init the chunks contexts */
	for (i = 0; i < MAX_CONTEXTS; i++)
	{
		releaseContext(i);
	}

	if (X_NDS_OS_CreateSemaphore (&ChunkStatSemaphore, 1) != X_NDS_OS_STATUS_OK)
	{
		XDEBUG_FATAL_0(0u, "X_NDS_OS_CreateSemaphore failed");
		XERR_RAISE(InitStat,E_CHUNKSTAT_INIT_STATUS_NOT_INITIALIZED);
	}

#ifdef HDI_SYS
	/* init chunkstat task, and post process */
	XERR_AB(CHUNKSTAT_TASK_Init() == CHUNKSTAT_STATUS_OK);
	XERR_AB(POST_PROCESS_Init()== CHUNKSTAT_STATUS_OK);
#endif /* HDI_SYS */

#ifdef XTVSER_DAI_BDL_DELIVERY
    diag_log_status = DIAG_LOG_RegisterTraceSegment( (const char*)CHUNKSTAT_NAME, (uint32_t)strlen((const char*)CHUNKSTAT_NAME), NULL, &CHUNK_diag_segment_id );

    if (!SYSTEM_STATUS_IS_OK(diag_log_status))
        XDEBUG_LOW_REPORT_0(0u, "DIAG_LOG_RegisterTraceSegment  failed");

#endif
	InitStat = E_CHUNKSTAT_INIT_STATUS_INITIALIZED;
	cs_status = CHUNKSTAT_STATUS_OK;


XDEBUG_EXIT_POINT
	return cs_status;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_Term(void)
{
	return CHUNKSTAT_STATUS_OK;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_OpenSession(char *path, CHUNKSTAT_HANDLE *handle, XBOOL createNewFile)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_OpenSession)
#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_DECLARE_FUNCTION("CHUNKSTAT_OpenSession");
#endif

	XUSHORT		i;
	XBOOL		contextExist = XFALSE;
	XTVFSSTATUS xtvfsStat;
	char fileName[MAX_FILE_PATH_NAME];
	CHUNKSTAT_STATUS status = CHUNKSTAT_STATUS_ERROR;

	*handle = CHUNKSTAT_NULL_HANDLE;
	
	XERR_GO(path!= NULL);
	XDEBUG_MILESTONE_2(0u, "called with (path=%s,createNewFile=%u)",path,createNewFile);
	
	XERR_GO(requestSem() == X_NDS_OS_STATUS_OK);

	XERR_AB(InitStat == E_CHUNKSTAT_INIT_STATUS_INITIALIZED);

	for (i = 0; i < MAX_CONTEXTS; i++)
	{
		/*context already exists,nothing to be done*/
		if ((ContextInfo[i].chunksHandle != CHUNKSTAT_NULL_HANDLE) &&
		    (strncmp(ContextInfo[i].filePath,path,MAX_FILE_PATH_NAME)) == 0)
		{
			contextExist = XTRUE;
			break;
		}
	}

	/*new context*/
	if (contextExist == XFALSE)
	{
		for (i = 0; i < MAX_CONTEXTS; i++)
		{
			/*free spot*/
			if (ContextInfo[i].chunksHandle == CHUNKSTAT_NULL_HANDLE)
			{
				break;
			}
		}
	
		/*contexts array is full*/ 
		XERR_AB(i != MAX_CONTEXTS);

		snprintf(fileName,MAX_FILE_PATH_NAME,"%s\\%s",path,CHUNKS_FILE_NAME);

		ContextInfo[i].header_flushed = XFALSE;
#ifdef SAM_API_SUPPORT
		if ((xtvfsStat = convertToXtvFsStatus(SAM_Open(MHC_CNPMON_CLIENT,
		                    (XCHAR *)fileName,			
							XFS_MODE_RDWR,				
							0,			
							&ContextInfo[i].fileHandle))) == XTVFS_SUCCEED)
#else
		if ((xtvfsStat = XTVFS_Open(fileName,			
							XFS_MODE_RDWR,				
							0,			
							&ContextInfo[i].fileHandle)) == XTVFS_SUCCEED)
#endif
		{
			/*file exist, need to load chunks data*/
			if ((xtvfsStat = loadChunksData(i))!= XTVFS_SUCCEED)
			{
#ifdef SAM_API_SUPPORT
				SAM_Close(MHC_CNPMON_CLIENT,ContextInfo[i].fileHandle);
#else
				XTVFS_Close(ContextInfo[i].fileHandle);
#endif

                /* Exit if anything BUT bad file format */
				XERR_GO_P(xtvfsStat, XTVFS_ERROR);
				
				/* If it's a bad file format, continue */
				XDEBUG_LOW_REPORT_0(0u, "CHUNKSTAT_OpenSession: bad file format. deleting file");
#ifdef SAM_API_SUPPORT
				XERR_AB(convertToXtvFsStatus(SAM_Delete(MHC_CNPMON_CLIENT, (XCHAR *)fileName)) == XTVFS_SUCCEED);
#else
				XERR_AB(XTVFS_Delete(fileName) == XTVFS_SUCCEED);
#endif
				xtvfsStat = XTVFS_E_NOENT;
			}
			else
			{
				XDEBUG_LOW_REPORT_1(0u,"file exist. numChunks=%u",ContextInfo[i].numChunks);
				if( ContextInfo[i].numChunks != NUM_CHUNKS_UNDEFINED)
				ContextInfo[i].header_flushed = XTRUE; /* header had been flushed to file */
			}
		}

		/*file does not exist (or was in bad format). need to create a new file*/
		if ((createNewFile == XTRUE) && (xtvfsStat == XTVFS_E_NOENT))
		{
			XDEBUG_LOW_REPORT_0(0u,"open a new file");

#ifdef SAM_API_SUPPORT
    		xtvfsStat = convertToXtvFsStatus(SAM_Open(MHC_CNPMON_CLIENT,
    		                (XCHAR *)fileName,			
    						XFS_MODE_CREATE|XFS_MODE_RDWR,				
    						0,			
    						&ContextInfo[i].fileHandle));
#else
			xtvfsStat = XTVFS_Open(fileName,			
							XFS_MODE_CREATE|XFS_MODE_RDWR,				
							0,			
							&ContextInfo[i].fileHandle);
#endif
		}

		/* failed to open file */
		if (xtvfsStat != XTVFS_SUCCEED)
		{
			
			if (createNewFile == XFALSE)
			{
				XDEBUG_WARNING_0(0u,"chunks data file does not exists");
				XERR_RAISE(status,CHUNKSTAT_STATUS_FILE_NOT_EXISTS);
			}
			else
			{
				XDEBUG_ASSERT_ZERO("Failed to open file");
				XERR_GO(XFALSE);
			}
		}
	}

	ContextInfo[i].numClients++;
	ContextInfo[i].chunksHandle = i+1;
	strncpy(ContextInfo[i].filePath,path,MAX_FILE_PATH_NAME);
    *handle = ContextInfo[i].chunksHandle;

    
	XDEBUG_LOW_REPORT_4(0u, "successful"
				" (fileHandle=%u,ChunkStatHandle=%u file=%s\\%s)",
	 	          ContextInfo[i].fileHandle,
				  *handle,
				  path,
				  CHUNKS_FILE_NAME);
	
#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_PMON_CHUNKSTAT_SESSION_OPEN(CHUNK_diag_segment_id,*handle,path,CHUNKS_FILE_NAME);
#endif

	if (contextExist == XFALSE)
	{
		int chk =0;
		for(chk=0;chk<ContextInfo[i].numChunks;chk++)
		{
		  XDEBUG_LOW_REPORT_2(0u," OLD CONTEXT handle %u chunkStatus %u",*handle,ContextInfo[i].chunksData[chk].chunkStatus);
		  XDEBUG_LOW_REPORT_2(0u," expectedChunkSize %u actualChunkSize %u",ContextInfo[i].chunksData[chk].expectedChunkSize,
		  	ContextInfo[i].chunksData[chk].actualChunkSize);
		}
	
	}	
	status = CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	if (releaseSem() != X_NDS_OS_STATUS_OK)
	{
		status = CHUNKSTAT_STATUS_ERROR;
		
	}
	return status;

}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_CloseSession(CHUNKSTAT_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_CloseSession)

	CHUNKSTAT_STATUS cs_status = CHUNKSTAT_STATUS_OK;
	XUSHORT	i;


	XDEBUG_MILESTONE_1(0u, "called with (handle=%u)",handle);

	XERR_GO(requestSem() == X_NDS_OS_STATUS_OK);

	XERR_GO ((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	ContextInfo[i].numClients--;

	/*Only if no clients register for this context, close chunkstat file */
	if (ContextInfo[i].numClients == 0)
	{
		/* Flush the last downloaded chunk */
		XDEBUG_MILESTONE_2(0u,"Chunk Flush called handle:%lu chunk id:%lu",handle,(ContextInfo[i].toFlushChunkId));	
		if( ContextInfo[i].toFlushChunkId!= CHUNK_ID_UNDEFINED)
		{
			cs_status = CHUNKSTAT_FlushChunk(handle,(ContextInfo[i].toFlushChunkId));
			if(cs_status != CHUNKSTAT_STATUS_OK)
			{
			  XDEBUG_LOW_REPORT_2(0u,"CHUNK FLUSH ERROR handle:%lu chunk id:%lu",handle,(ContextInfo[i].toFlushChunkId));	
			  XDEBUG_ASSERT_ZERO("CHUNK FLUSH ERROR !!!!");
			}
		}
			

        /*closing chunks file*/
#ifdef SAM_API_SUPPORT
		if (convertToXtvFsStatus(SAM_Close(MHC_CNPMON_CLIENT, ContextInfo[i].fileHandle))!= XTVFS_SUCCEED)
#else
		if (XTVFS_Close(ContextInfo[i].fileHandle)!= XTVFS_SUCCEED)
#endif
		{
			XDEBUG_ASSERT_ZERO("Failed to close file");
			cs_status = CHUNKSTAT_STATUS_ERROR;
		}

		releaseContext(i);

		if (cs_status == CHUNKSTAT_STATUS_OK)
		{
			XDEBUG_MILESTONE_1(0u, "successful for handle=%u",handle);
		}
	}
	else
	{
		XDEBUG_MILESTONE_1(0u,"Not closing file, num clients = %d",ContextInfo[i].numClients);
	}

	if(releaseSem() != X_NDS_OS_STATUS_OK)
	{
	  cs_status=CHUNKSTAT_STATUS_ERROR;
	}
	return cs_status ;

XDEBUG_EXIT_POINT
	releaseSem();
	return CHUNKSTAT_STATUS_ERROR;

}


/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetChunkStatus(CHUNKSTAT_HANDLE handle, XULONG chunkId,CHUNKSTAT_CHUNK_STATE stat)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_SetChunkStatus)
#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_DECLARE_FUNCTION("CHUNKSTAT_SetChunkStatus");
#endif

	XUSHORT	i;

	XULONG chunk_info=0;
	XDEBUG_LOW_REPORT_3(0u,"called with (handle=%u chunkId=%u stat=%s)",
				handle,
				chunkId,
				chunkStateToString(stat));

#ifdef XTVSER_DAI_BDL_DELIVERY
    DIAG_PMON_CHUNK_STATE(CHUNK_diag_segment_id,handle,chunkId,chunkStateToString(stat));
#endif
#ifdef ENABLE_DIAG_BDL_PROBE
    DIAG_LOG_BDL_PROBE_CHUNK_STATE(chunkId, chunkStateToString(stat));
#endif /*ENABLE_DIAG_BDL_PROBE*/

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_AB(chunkId < ContextInfo[i].numChunks);
	
	/* assuming chunkId's are 0...numChunks-1 */
	ContextInfo[i].chunksData[chunkId].chunkStatus = stat;

	   /* 31-16: context handle 
          15-0 : chunk id */ 
		chunk_info =(chunkId & 0xffff) ;
		chunk_info =( chunk_info|((handle & 0xffff)<< 16 ));
		XDEBUG_LOW_REPORT_1(0u," chunk_info %ul",chunk_info);
		ContextInfo[i].toFlushChunkId = chunkId;
		BDLMGR_FlushMsg(chunk_info);
		
	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT

	return CHUNKSTAT_STATUS_ERROR;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetChunkStatus(CHUNKSTAT_HANDLE handle, XULONG chunkId,CHUNKSTAT_CHUNK_STATE *chunkStat)
{

	XDEBUG_DEFINE_FUNC(CHUNKSTAT_GetChunkStatus)

	XUSHORT	i;
	
	XDEBUG_HIGH_REPORT_2(0u, "called with (handle=%u,chunkId=%u)",handle,chunkId);

	XERR_GO(chunkStat != NULL);

	*chunkStat = E_CHUNKSTAT_STATE_UNDEFINED;

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_GO(chunkId < ContextInfo[i].numChunks || (ContextInfo[i].numChunks==NUM_CHUNKS_UNDEFINED && chunkId<MAX_CHUNKS));
	
	*chunkStat = ContextInfo[i].chunksData[chunkId].chunkStatus;

	XDEBUG_HIGH_REPORT_1(0u,"Chunk status = %s",chunkStateToString(*chunkStat));

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetNumChunks(CHUNKSTAT_HANDLE handle, XUSHORT numChunks)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_SetNumChunks)

	XUSHORT	i;

	XDEBUG_LOW_REPORT_2(0u,"called with (handle=%u ,numChunks=%u)",handle,numChunks);

	XERR_AB(numChunks<=MAX_CHUNKS);

	XERR_AB((i = searchForHandle(handle))!= MAX_CONTEXTS);

	/* chunk file was already exsists, and not hold the 
	   same number of chunk as required to set */
	if ((ContextInfo[i].numChunks != NUM_CHUNKS_UNDEFINED) && (ContextInfo[i].numChunks != numChunks))
	{
		XDEBUG_FATAL_2(0u,"Number of chunk to set(%d) is diffrent then num chunk on the disk(%d)",
			numChunks,
			ContextInfo[i].numChunks);

		XERR_GO(XFALSE);
	}

	ContextInfo[i].numChunks = numChunks;

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;

}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetNumChunks(CHUNKSTAT_HANDLE handle, XUSHORT *numChunks)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_GetNumChunks)

	XUSHORT	i;
	CHUNKSTAT_STATUS status = CHUNKSTAT_STATUS_ERROR;
	
	XDEBUG_LOW_REPORT_1(0u, "called with (handle=%u)",handle);

	XERR_GO(numChunks != NULL);

	*numChunks = NUM_CHUNKS_UNDEFINED;

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	*numChunks = ContextInfo[i].numChunks;
	
	XDEBUG_LOW_REPORT_1(0u,"number of chunks = %u",*numChunks);

	if (*numChunks == NUM_CHUNKS_UNDEFINED)
	{
		status = CHUNKSTAT_STATUS_NOT_INITIALIZE;
	}
	else
	{
		status = CHUNKSTAT_STATUS_OK;
	}
	

XDEBUG_EXIT_POINT
	return status;

}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetChunkSize(CHUNKSTAT_HANDLE handle, XULONG chunkSize)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_SetChunkSize)

	XUSHORT	i;
	XULONG	j;

	XDEBUG_LOW_REPORT_2(0u, "called with (handle=%u,chunkSize=%u)",handle,chunkSize);

	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	XERR_AB(ContextInfo[i].numChunks != NUM_CHUNKS_UNDEFINED);

	for (j = 0; j <ContextInfo[i].numChunks; j++)
	{
		ContextInfo[i].chunksData[j].expectedChunkSize = chunkSize;
	}

	return CHUNKSTAT_STATUS_OK;
XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetExpectedChunkSize(CHUNKSTAT_HANDLE handle,
												XULONG chunkId,
												XULONG chunkSizeBytes)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_SetExpectedChunkSize)

	XUSHORT	i;

	XDEBUG_HIGH_REPORT_3(XDEBUG_LEVEL_LOW_REPORT, "called with (handle=%u chunkId=%u chunkSize=%u)",
				handle,
				chunkId,
				chunkSizeBytes);

/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_AB(chunkId < ContextInfo[i].numChunks);

	if (ContextInfo[i].chunksData[chunkId].expectedChunkSize != CHUNK_SIZE_UNDEFINED)
	{
		if(ContextInfo[i].chunksData[chunkId].expectedChunkSize != chunkSizeBytes)
		{
			XDEBUG_FATAL_2(0u,"Size of chunk to set(%u) is diffrent then size chunk on the disk(%u)",
			chunkSizeBytes,
			ContextInfo[i].chunksData[chunkId].expectedChunkSize);

			XERR_GO(XFALSE);
		}
	}

	ContextInfo[i].chunksData[chunkId].expectedChunkSize = chunkSizeBytes;

	return CHUNKSTAT_STATUS_OK;
XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;

}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetExpectedChunkSize(CHUNKSTAT_HANDLE handle,
												XULONG chunkId,
												XULONG *chunkSizeBytes)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_GetExpectedChunkSize)

	XUSHORT	i;
	CHUNKSTAT_STATUS status = CHUNKSTAT_STATUS_ERROR; 
	
	XDEBUG_HIGH_REPORT_2(0u, "called with (handle=%u,chunkId=%u)",handle,chunkId);

	XERR_GO(chunkSizeBytes != NULL);

	*chunkSizeBytes = CHUNK_SIZE_UNDEFINED;

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_GO(chunkId < ContextInfo[i].numChunks || (ContextInfo[i].numChunks==NUM_CHUNKS_UNDEFINED && chunkId<MAX_CHUNKS));
	
	*chunkSizeBytes = ContextInfo[i].chunksData[chunkId].expectedChunkSize;

	XDEBUG_LOW_REPORT_1(0u,"Chunk expected size = %u",chunkSizeBytes);

	if (*chunkSizeBytes != CHUNK_SIZE_UNDEFINED)
	{
		status = CHUNKSTAT_STATUS_OK;
	}
	else
	{
		status = CHUNKSTAT_STATUS_NOT_INITIALIZE;
	}

XDEBUG_EXIT_POINT
	return status;
}
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetActualChunkSize(CHUNKSTAT_HANDLE handle,
												XULONG chunkId,
												XULONG chunkSizeBytes)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_SetActualChunkSize)

	XUSHORT	i;

	XDEBUG_LOW_REPORT_3(XDEBUG_LEVEL_LOW_REPORT, "called with (handle=%u chunkId=%u chunkSize=%u)",
				handle,
				chunkId,
				chunkSizeBytes);

/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_AB(chunkId < ContextInfo[i].numChunks);

	ContextInfo[i].chunksData[chunkId].actualChunkSize = chunkSizeBytes;

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetActualChunkSize(CHUNKSTAT_HANDLE handle,
												XULONG chunkId,
												XULONG *chunkSizeBytes)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_GetActualChunkSize)

	XUSHORT	i;
	CHUNKSTAT_STATUS status = CHUNKSTAT_STATUS_ERROR; 
	
	XDEBUG_HIGH_REPORT_2(0u, "called with (handle=%u,chunkId=%u)",handle,chunkId);

	XERR_GO(chunkSizeBytes != NULL);

	*chunkSizeBytes = CHUNK_SIZE_UNDEFINED;

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_GO(chunkId < ContextInfo[i].numChunks || (ContextInfo[i].numChunks==NUM_CHUNKS_UNDEFINED && chunkId<MAX_CHUNKS));
	
	*chunkSizeBytes = ContextInfo[i].chunksData[chunkId].actualChunkSize;

	if (*chunkSizeBytes != CHUNK_SIZE_UNDEFINED)
	{
		status = CHUNKSTAT_STATUS_OK;
	}
	else
	{
		status = CHUNKSTAT_STATUS_NOT_INITIALIZE;
	}

	XDEBUG_LOW_REPORT_3(0u,"ChunkId=%u, actual size=%u, handle=%u",chunkId,*chunkSizeBytes,handle);

XDEBUG_EXIT_POINT
	return status;;
}
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetExpectedOffset(CHUNKSTAT_HANDLE handle,
												XULONG chunkId,
												XULONG chunkOffsetPackets)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_SetExpectedOffset)

	XUSHORT	i;
	
	XDEBUG_HIGH_REPORT_3(0u, "called with (handle=%u,chunkId=%u,offset=%u packets)",
					handle,
					chunkId,
					chunkOffsetPackets);
					

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_AB(chunkId < ContextInfo[i].numChunks);
	
	ContextInfo[i].chunksData[chunkId].expectedOffset = chunkOffsetPackets;

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;
}
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetExpectedOffset(CHUNKSTAT_HANDLE handle,
												XULONG chunkId,
												XULONG *chunkOffsetPackets)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_GetExpectedOffset)

	XUSHORT	i;
	CHUNKSTAT_STATUS status = CHUNKSTAT_STATUS_ERROR; 
	
	XDEBUG_HIGH_REPORT_2(0u, "called with (handle=%u,chunkId=%u)",handle,chunkId);

	XERR_GO(chunkOffsetPackets!= NULL);

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_GO(chunkId < ContextInfo[i].numChunks || (ContextInfo[i].numChunks==NUM_CHUNKS_UNDEFINED && chunkId<MAX_CHUNKS));
	
	*chunkOffsetPackets = ContextInfo[i].chunksData[chunkId].expectedOffset;

	XDEBUG_HIGH_REPORT_1(0u,"Actual chunk offset=%u packets",*chunkOffsetPackets);

	if (*chunkOffsetPackets == CHUNK_OFFSET_UNDEFINED) 
	{
		status = CHUNKSTAT_STATUS_NOT_INITIALIZE;
	}
	else
	{
		status = CHUNKSTAT_STATUS_OK;
	}

XDEBUG_EXIT_POINT
	return status;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetEventStatus(CHUNKSTAT_HANDLE handle,CHUNKSTAT_CHUNK_STATE *eventStat)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_GetEventStatus)

	XUSHORT	i;
	XULONG chunkId;
	CHUNKSTAT_CHUNK_STATE chunkStat;
	XBOOL notRecorded = XFALSE;
	XBOOL notComplete = XFALSE;
	XBOOL complete = XFALSE;

	XDEBUG_LOW_REPORT_1(0u, "called with (handle=%u)",handle);

	XERR_GO(eventStat != NULL);

	*eventStat = E_CHUNKSTAT_STATE_UNDEFINED;

	/* handle does not exists */
	XERR_GO((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	if(ContextInfo[i].numChunks != NUM_CHUNKS_UNDEFINED)
	{
		for (chunkId=0; chunkId<ContextInfo[i].numChunks; chunkId++)
		{	
			chunkStat = ContextInfo[i].chunksData[chunkId].chunkStatus;

			XERR_GO((chunkStat > E_CHUNKSTAT_STATE_UNDEFINED) || (chunkStat < E_CHUNKSTAT_STATE_LAST));
	
			if (chunkStat == E_CHUNKSTAT_STATE_NOT_RECORDED || chunkStat == E_CHUNKSTAT_STATE_FAILED)
			{
				notRecorded = XTRUE;
			}

			if (chunkStat == E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE)
			{
				notComplete = XTRUE;
			}
			if (chunkStat == E_CHUNKSTAT_STATE_RECORDED_COMPLETE)
			{
				complete = XTRUE;
			}
		}

		/* event failed - all chunks with status E_CHUNKSTAT_STATE_NOT_RECORDED*/
		if ( !complete && !notComplete) 
		{
			*eventStat = E_CHUNKSTAT_STATE_FAILED;
		}
		/* event complete - all chunks with status E_CHUNKSTAT_STATE_RECORDED_COMPLETE */
		else if(!notComplete && !notRecorded) 
		{
			*eventStat = E_CHUNKSTAT_STATE_RECORDED_COMPLETE;
		}
		/* event not recorded - some chunks with status E_CHUNKSTAT_STATE_NOT_RECORDED */
		else if(notRecorded) 
		{
			*eventStat = E_CHUNKSTAT_STATE_NOT_RECORDED;
		}
		else /* event not complete - some chunks with E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE */
		{
			*eventStat = E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE;
		}
	}	
	else /*numChunks is not set*/
	{
		XDEBUG_WARNING_0(0u,"chunks number is not set");
		*eventStat = E_CHUNKSTAT_STATE_FAILED;
	}
	
	XDEBUG_MILESTONE_1(0u,"event status = %s",chunkStateToString(*eventStat));
	
	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
    return CHUNKSTAT_STATUS_ERROR;
	
	
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_FlushSession(CHUNKSTAT_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_FlushSession)

	XSHORT	i;
	XSHORT  j;
#ifdef HDI_SYS
	XUSHORT headerBytes = VERSION_BYTES + NUM_CHUNKS_BYTES  + IS_VALID_DATA_BYTES;
	unsigned char tempBuf[VERSION_BYTES + NUM_CHUNKS_BYTES  + IS_VALID_DATA_BYTES];
#else
	XUSHORT headerBytes = VERSION_BYTES + NUM_CHUNKS_BYTES;
	unsigned char tempBuf[VERSION_BYTES + NUM_CHUNKS_BYTES];
#endif /* HDI_SYS */
	unsigned char *buf = tempBuf;
	char chunkData[sizeof(CHUNKSTAT_ChunkData)];
#ifdef SAM_API_SUPPORT
    SAM_STATUS samStat;
	XLONG writeNumBytes; 
#else
	int writeNumBytes; 
#endif
    XI64  offset;
	XI64  newOffset;

	XERR_GO((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*file structure: version, chunks validation, number of chunks, chunks data*/

	*buf++ = VERSION; /*1 byte for version*/
#ifdef HDI_SYS
	*buf++ = ContextInfo[i].is_valid_data; /*1 byte for data validation*/
#endif /* HDI_SYS */

	/* number of chunks */
	for(j=1; j<=NUM_CHUNKS_BYTES; j++)
	{
		*buf++ = ContextInfo[i].numChunks >> ((NUM_CHUNKS_BYTES-j)*8);
	}
	XI64SetLong(&offset,0,0);

#ifdef SAM_API_SUPPORT
	/*flushing all information, need to seek to BOF*/
	XERR_AB(convertToXtvFsStatus(SAM_Seek(MHC_CNPMON_CLIENT, ContextInfo[i].fileHandle,&offset,SEEK_SET,&newOffset)) == XTVFS_SUCCEED);

	samStat =  SAM_Write(MHC_CNPMON_CLIENT,
	                 ContextInfo[i].fileHandle,	
					 (XCHAR *)tempBuf,			
					 headerBytes,		
					 &writeNumBytes);
#else
	/*flushing all information, need to seek to BOF*/
	XERR_AB(XTVFS_Seek(ContextInfo[i].fileHandle,&offset,SEEK_SET,&newOffset) == XTVFS_SUCCEED);

	writeNumBytes =  XTVFS_Write(ContextInfo[i].fileHandle,	
					 (char *)tempBuf,			
					 headerBytes,		
					 0);
#endif

	/* write status */
	XERR_AB(writeNumBytes == (headerBytes));

	/* flushing chunks information */
	for(j=0; j<ContextInfo[i].numChunks; j++)
	{
		memcpy(chunkData,&ContextInfo[i].chunksData[j],sizeof(CHUNKSTAT_ChunkData));
		/* writing one chunk info */
#ifdef SAM_API_SUPPORT
		samStat =  SAM_Write(MHC_CNPMON_CLIENT,
		                 ContextInfo[i].fileHandle,	
						 (XCHAR *)chunkData,			
						 sizeof(CHUNKSTAT_ChunkData),		
						 &writeNumBytes);
#else
		writeNumBytes =  XTVFS_Write(ContextInfo[i].fileHandle,	
						 chunkData,			
						 sizeof(CHUNKSTAT_ChunkData),		
						 0);
#endif
		/* write status */
		XERR_AB(writeNumBytes == sizeof(CHUNKSTAT_ChunkData));
	}

	XDEBUG_LOW_REPORT_1(0u,"flush successfully %u chunks",
				ContextInfo[i].numChunks);

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;

}

CHUNKSTAT_STATUS CHUNKSTAT_FlushChunk(CHUNKSTAT_HANDLE handle,XULONG chunkId)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_FlushChunk)

	XSHORT	i;
	XSHORT	j;
	CHUNKSTAT_STATUS cs_status = CHUNKSTAT_STATUS_OK;
#ifdef HDI_SYS
	XUSHORT headerBytes = VERSION_BYTES + NUM_CHUNKS_BYTES  + IS_VALID_DATA_BYTES;
	unsigned char tempBuf[VERSION_BYTES + NUM_CHUNKS_BYTES  + IS_VALID_DATA_BYTES];
#else
	XUSHORT headerBytes = VERSION_BYTES + NUM_CHUNKS_BYTES;
	unsigned char tempBuf[VERSION_BYTES + NUM_CHUNKS_BYTES];
#endif /* HDI_SYS */
	unsigned char *buf = tempBuf;
	char chunkData[sizeof(CHUNKSTAT_ChunkData)];
#ifdef SAM_API_SUPPORT
    SAM_STATUS samStat;
	XLONG writeNumBytes; 
#else
	int writeNumBytes; 
#endif
	XI64  offset;
	XI64  newOffset;

	XDEBUG_LOW_REPORT_0(0u,"Enter > ");
	XERR_GO(requestSem() == X_NDS_OS_STATUS_OK);

    /*illegal contexty handle*/
	XERR_GO((i = searchForHandle(handle)) != MAX_CONTEXTS);
	/*illegal chunk ID*/
	XERR_GO(chunkId < ContextInfo[i].numChunks || (ContextInfo[i].numChunks==NUM_CHUNKS_UNDEFINED && chunkId<MAX_CHUNKS));

	/*file structure: version, chunks validation, number of chunks, chunks data*/
	if(ContextInfo[i].header_flushed == XFALSE)  /* write the header to file */
	{
		/*XDEBUG_LOW_REPORT_0(0u,"To Flush header ");*/
		XI64SetLong(&offset,0,0);
		*buf++ = VERSION; /*1 byte for version*/
		#ifdef HDI_SYS
		*buf++ = ContextInfo[i].is_valid_data; /*1 byte for data validation*/
		#endif /* HDI_SYS */

		/* number of chunks */
		for(j=1; j<=NUM_CHUNKS_BYTES; j++)
		{
			*buf++ = ContextInfo[i].numChunks >> ((NUM_CHUNKS_BYTES-j)*8);
		}

#ifdef SAM_API_SUPPORT
		/*XDEBUG_LOW_REPORT_0(0u,"Seek For header ");*/
		/*flushing all header information, need to seek to BOF*/
		XERR_AB(SAM_Seek(MHC_CNPMON_CLIENT,ContextInfo[i].fileHandle,&offset,SEEK_SET,&newOffset) == SAM_OK);

		XDEBUG_LOW_REPORT_0(0u,"Write header ");
		samStat =  SAM_Write(MHC_CNPMON_CLIENT,
		                 ContextInfo[i].fileHandle,	
						 (XCHAR *)tempBuf,			
						 headerBytes,		
						 &writeNumBytes);
#else
		/*XDEBUG_LOW_REPORT_0(0u,"Seek For header ");*/
		/*flushing all header information, need to seek to BOF*/
		XERR_AB(XTVFS_Seek(ContextInfo[i].fileHandle,&offset,SEEK_SET,&newOffset) == XTVFS_SUCCEED);

		XDEBUG_LOW_REPORT_0(0u,"Write header ");
		writeNumBytes =  XTVFS_Write(ContextInfo[i].fileHandle,	
						 (char *)tempBuf,			
						 headerBytes,		
						 0);
#endif

		/* write status */
		XERR_AB(writeNumBytes == (headerBytes));	
		
		for(j=0; j<ContextInfo[i].numChunks; j++)
		{
			/* writing one chunk info */
			memcpy(chunkData,&ContextInfo[i].chunksData[j],sizeof(CHUNKSTAT_ChunkData));
#ifdef SAM_API_SUPPORT
			samStat =  SAM_Write(MHC_CNPMON_CLIENT,
			                ContextInfo[i].fileHandle,	
						 	(XCHAR *)chunkData,			
						 	sizeof(CHUNKSTAT_ChunkData),		
						 	&writeNumBytes);
#else
			writeNumBytes =  XTVFS_Write(ContextInfo[i].fileHandle,	
						 	chunkData,			
						 	sizeof(CHUNKSTAT_ChunkData),		
						 	0);
#endif

			/* write status */
			XERR_AB(writeNumBytes == sizeof(CHUNKSTAT_ChunkData));
		}
		ContextInfo[i].header_flushed = XTRUE; /* header had been flushed to file */
		/*XDEBUG_LOW_REPORT_0(0u,"Flush header done ");*/
	}
	else
	{
		/* calculate offset by chunkId */
		XI64SetLong(&offset,0,(headerBytes + (chunkId*sizeof(CHUNKSTAT_ChunkData))));
#ifdef SAM_API_SUPPORT
		/* before flushing information, need to seek to the location for each Chunk*/
		XERR_AB(convertToXtvFsStatus(SAM_Seek(MHC_CNPMON_CLIENT, ContextInfo[i].fileHandle,&offset,SEEK_SET,&newOffset)) == XTVFS_SUCCEED);

		/* flushing one chunk information */	
		memcpy(chunkData,&ContextInfo[i].chunksData[chunkId],sizeof(CHUNKSTAT_ChunkData));
		/* writing one chunk info */
		/* XDEBUG_LOW_REPORT_0(0u,"To Write Chunk dat ");*/
		samStat =  SAM_Write(MHC_CNPMON_CLIENT,
		                         ContextInfo[i].fileHandle,	
								 (XCHAR *)chunkData,			
								 sizeof(CHUNKSTAT_ChunkData),		
								 &writeNumBytes);
#else
		/* before flushing information, need to seek to the location for each Chunk*/
		XERR_AB(XTVFS_Seek(ContextInfo[i].fileHandle,&offset,SEEK_SET,&newOffset) == XTVFS_SUCCEED);

		/* flushing one chunk information */	
		memcpy(chunkData,&ContextInfo[i].chunksData[chunkId],sizeof(CHUNKSTAT_ChunkData));
		/* writing one chunk info */
		/* XDEBUG_LOW_REPORT_0(0u,"To Write Chunk dat ");*/
		writeNumBytes =  XTVFS_Write(ContextInfo[i].fileHandle,	
								 chunkData,			
								 sizeof(CHUNKSTAT_ChunkData),		
								 0);
#endif

		/* write status */
		XERR_AB(writeNumBytes == sizeof(CHUNKSTAT_ChunkData));
		/* XDEBUG_LOW_REPORT_3(0u,"flush success Context index:%d chunkId: %u , total chunks: %u",i, chunkId, ContextInfo[i].numChunks);*/
	}	
	XDEBUG_LOW_REPORT_0(0u,"< Exit ");
	if( releaseSem() != X_NDS_OS_STATUS_OK )
	{
	   cs_status = CHUNKSTAT_STATUS_ERROR;
	}
	return (cs_status);

XDEBUG_EXIT_POINT	
	releaseSem();
	return CHUNKSTAT_STATUS_ERROR;

}

#ifdef HDI_SYS
/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetActualOffset(CHUNKSTAT_HANDLE handle,
												XULONG chunkId,
												XULONG chunkOffsetPackets)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_SetActualOffset)

	XUSHORT	i;
	
	XDEBUG_LOW_REPORT_3(0u, "called with (handle=%u,chunkId=%u,offset=%u packets",
					handle,
					chunkId,
					chunkOffsetPackets);
					

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_AB(chunkId < ContextInfo[i].numChunks);
	
	ContextInfo[i].chunksData[chunkId].actualOffset = chunkOffsetPackets;

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetActualOffset(CHUNKSTAT_HANDLE handle,
												XULONG chunkId,
												XULONG *chunkOffsetPackets)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_GetActualOffset)

	XUSHORT	i;
	CHUNKSTAT_STATUS status = CHUNKSTAT_STATUS_ERROR; 	
	
	XDEBUG_HIGH_REPORT_2(0u, "called with (handle=%u,chunkId=%u)",handle,chunkId);

	XERR_GO(chunkOffsetPackets!= NULL);

	/* handle does not exists */
	XERR_AB((i = searchForHandle(handle)) != MAX_CONTEXTS);
	
	/*illegal chunk ID*/
	XERR_GO(chunkId < ContextInfo[i].numChunks || (ContextInfo[i].numChunks==NUM_CHUNKS_UNDEFINED && chunkId<MAX_CHUNKS));
	
	*chunkOffsetPackets = ContextInfo[i].chunksData[chunkId].actualOffset;

	XDEBUG_HIGH_REPORT_1(0u,"Actual chunk offset=%u packets",*chunkOffsetPackets);
						

	if (*chunkOffsetPackets == CHUNK_OFFSET_UNDEFINED) 
	{
		status = CHUNKSTAT_STATUS_NOT_INITIALIZE;
	}
	else
	{
		status = CHUNKSTAT_STATUS_OK;
	}

XDEBUG_EXIT_POINT
	return status;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_SetChunksValidation(CHUNKSTAT_HANDLE handle, XBOOL is_valid)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_SetChunksValidation)

	XUSHORT	i;

	XDEBUG_LOW_REPORT_2(0u,"called with (handle=%u ,is_valid=%u)",handle,is_valid);

	XERR_AB((i = searchForHandle(handle))!= MAX_CONTEXTS);

	ContextInfo[i].is_valid_data = is_valid;

	return CHUNKSTAT_STATUS_OK;

XDEBUG_EXIT_POINT
	return CHUNKSTAT_STATUS_ERROR;

}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_GetChunksValidation(_in_ char *path,_out_ XBOOL *is_valid)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_GetChunksValidation)

	char fileName[MAX_FILE_PATH_NAME];
	XTVFSSTATUS xtvfsStat;
	xtvfsFile fileHandle;
	
	XERR_GO(path!= NULL);
	XDEBUG_MILESTONE_1(0u, "called with (path=%s)",path);

	*is_valid = XFALSE;
	
	snprintf(fileName,MAX_FILE_PATH_NAME,"%s\\%s",path,CHUNKS_FILE_NAME);

#ifdef SAM_API_SUPPORT
	XERR_GO(convertToXtvFsStatus(SAM_Open(MHC_CNPMON_CLIENT,
	                   fileName,			
					   XFS_MODE_READ,				
					   0,			
					   &fileHandle) == XTVFS_SUCCEED);
#else
	XERR_GO(XTVFS_Open(fileName,			
					   XFS_MODE_READ,				
					   0,			
					   &fileHandle) == XTVFS_SUCCEED);
#endif
	
	xtvfsStat = loadChunksHeader(fileHandle, NULL);

#ifdef SAM_API_SUPPORT
	XERR_GO(convertToXtvFsStatus(SAM_Close(fileHandle)) == XTVFS_SUCCEED);
#else
	XERR_GO(XTVFS_Close(fileHandle) == XTVFS_SUCCEED);
#endif

	/* chunks are valid */
	if (xtvfsStat == XTVFS_SUCCEED)
	{
		*is_valid = XTRUE;
	}

	XDEBUG_MILESTONE_1(0u, "chunks validations = %u",*is_valid);

XDEBUG_EXIT_POINT
/* always returning ok, if an error occurred,the recording will be invalid, and it will be deleted */
	return CHUNKSTAT_STATUS_OK;
}

#endif /* HDI_SYS */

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
	XULONG	j;

	if (i >= MAX_CONTEXTS)
		return;

	ContextInfo[i].numChunks = NUM_CHUNKS_UNDEFINED;
	ContextInfo[i].fileHandle = -1;

	for (j = 0; j < MAX_CHUNKS; j++)
	{
	    ContextInfo[i].chunksData[j].expectedChunkSize = CHUNK_SIZE_UNDEFINED;
		ContextInfo[i].chunksData[j].actualChunkSize = CHUNK_SIZE_UNDEFINED;
		ContextInfo[i].chunksData[j].expectedOffset = CHUNK_OFFSET_UNDEFINED;
		ContextInfo[i].chunksData[j].chunkStatus = E_CHUNKSTAT_STATE_NOT_RECORDED;

#ifdef HDI_SYS
		ContextInfo[i].chunksData[j].actualOffset = CHUNK_OFFSET_UNDEFINED;	
#endif /* HDI_SYS */

	}

	ContextInfo[i].chunksHandle = CHUNKSTAT_NULL_HANDLE;
	ContextInfo[i].filePath[0] = '\0';
	ContextInfo[i].numClients = 0;
	ContextInfo[i].toFlushChunkId = CHUNK_ID_UNDEFINED; /* Valid range of chunk id 0-16 bit value*/
#ifdef HDI_SYS
	ContextInfo[i].is_valid_data = XTRUE; /* by default, chunks data are valid */
#endif /* HDI_SYS */

}

/******************************************************************************
 *
 * loadChunksData -- Loading chunks information from the disk.
 *
 *  INPUTS:
 *
 *	   i        context index
 *
 *	RETURN:
 *
 *	XTVFS_SUCCEED - if successful
 *
 *	XTVFS_ERROR   - if bad file format
 *
 *	XTVFS_E_NOSPC - if an I/O error occurred
 *      		
 ******************************************************************************/
PRVFUNC XTVFSSTATUS loadChunksData(XUSHORT i)
{
	XDEBUG_DEFINE_FUNC(loadChunksData)

	char chunkData[sizeof(CHUNKSTAT_ChunkData)];
	XUSHORT j;
	XTVFSSTATUS xtvfsStat;
#ifdef SAM_API_SUPPORT
    SAM_STATUS samStat;
	XLONG readNumBytes;
#else
	int readNumBytes;
#endif
    
	xtvfsStat = loadChunksHeader(ContextInfo[i].fileHandle, &ContextInfo[i].numChunks);
	if (xtvfsStat != XTVFS_SUCCEED)
	{
		return xtvfsStat;
	}

	for(j=0; j<ContextInfo[i].numChunks; j++)
	{
		/*reading chunks info*/
#ifdef SAM_API_SUPPORT
		samStat = SAM_Read(MHC_CNPMON_CLIENT, ContextInfo[i].fileHandle,(XCHAR *)chunkData,sizeof(CHUNKSTAT_ChunkData),&readNumBytes);
#else
        readNumBytes =  XTVFS_Read(ContextInfo[i].fileHandle,chunkData,sizeof(CHUNKSTAT_ChunkData));
#endif
		if (readNumBytes != sizeof(CHUNKSTAT_ChunkData))
		{
			/*IO error*/
			XERR_AB(readNumBytes != -1);

			/*file format error*/	
			XDEBUG_ERROR_4(0u, "wrong file format. missing chunks (j=%d, numChunks=%u,bytesNeeded=%u,bytesRead=%u)",
							 j,
					         ContextInfo[i].numChunks,
							 sizeof(CHUNKSTAT_ChunkData),
							 readNumBytes);

			return XTVFS_ERROR;
		}
		memcpy(&ContextInfo[i].chunksData[j],chunkData,sizeof(CHUNKSTAT_ChunkData));
	}

	return XTVFS_SUCCEED;

/*IO error*/
XDEBUG_EXIT_POINT
	return XTVFS_E_NOSPC;

}

/******************************************************************************
 *
 * loadChunksHeader -- Loading chunks header from the disk.
 *
 *  INPUTS:
 *	   fileHandle        chunks file handle
 *
 *	OUTPUT:
 *	   numChunks         number of chunks
 *
 *	RETURN:
 *
 *	XTVFS_SUCCEED - if successful
 *
 *	XTVFS_ERROR   - if bad file format
 *
 *	XTVFS_E_NOSPC - if an I/O error occurred
 *      		
 ******************************************************************************/

PRVFUNC XTVFSSTATUS loadChunksHeader(xtvfsFile fileHandle, XUSHORT *numChunks)
{
	XDEBUG_DEFINE_FUNC(loadChunksHeader)

#ifdef HDI_SYS
	XUSHORT headerBytes = VERSION_BYTES + IS_VALID_DATA_BYTES + NUM_CHUNKS_BYTES;
	unsigned char tempBuf[VERSION_BYTES + IS_VALID_DATA_BYTES + NUM_CHUNKS_BYTES];
#else
	XUSHORT headerBytes = VERSION_BYTES + NUM_CHUNKS_BYTES;
	unsigned char tempBuf[VERSION_BYTES + NUM_CHUNKS_BYTES];
#endif /* HDI_SYS */

	unsigned char *buf = tempBuf;

#ifdef SAM_API_SUPPORT
	XLONG readNumBytes; 
	SAM_STATUS samStat;
#else
	int readNumBytes; 
#endif
	XI64 offset;
	XI64 newOffset;
	XUSHORT j;

	XI64SetLong(&offset,0,0);
	
#ifdef SAM_API_SUPPORT
	/*raeding all information, need to seek to BOF*/
	XERR_AB(convertToXtvFsStatus(SAM_Seek(MHC_CNPMON_CLIENT,fileHandle,&offset,SEEK_SET,&newOffset)) == XTVFS_SUCCEED);

	samStat = SAM_Read(MHC_CNPMON_CLIENT, fileHandle,(XCHAR *)tempBuf,headerBytes,&readNumBytes);
#else
	/*raeding all information, need to seek to BOF*/
	XERR_AB(XTVFS_Seek(fileHandle,&offset,SEEK_SET,&newOffset) == XTVFS_SUCCEED);

    readNumBytes = XTVFS_Read(fileHandle,(char *)tempBuf,headerBytes);
#endif

	/*loading version,chunks validation(HDI only) and number of chunks*/ 
	if (readNumBytes != headerBytes)
	{
		/*IO error*/
		XERR_AB(readNumBytes != -1);
		
		/*file format error*/
		XDEBUG_ERROR_0(XDEBUG_LEVEL_ERROR, "wrong file format. missing chunks info [version/numChunks]");
		return XTVFS_ERROR;
	}

	/*check that version is correct*/
	if (*buf++ != VERSION)
	{
		XDEBUG_ERROR_2(0u, "wrong version. version=%u, current version=%u",buf[0],VERSION);
		return XTVFS_ERROR;
	}

#ifdef HDI_SYS
	if(*buf++ == XFALSE) /* chunks data are not valid */
	{
		XDEBUG_ERROR_0(0u, "chunks data are not valid");
		return XTVFS_ERROR;
	}
#endif /* HDI_SYS */

	if(numChunks != NULL)
	{
		*numChunks = 0;
		/*calculating number of chunks*/
		for(j=1; j<=NUM_CHUNKS_BYTES; j++)
		{
			*numChunks += ( *buf++ << ((NUM_CHUNKS_BYTES-j)*8) ); 
		}
	}
	return XTVFS_SUCCEED;

	/*IO error*/
XDEBUG_EXIT_POINT
	return XTVFS_E_NOSPC;
}

/******************************************************************************
 *
 * requestSem -- requesting chunkStat semaphore
 *
 *
 ******************************************************************************/
PRVFUNC XLONG requestSem()
{
	XDEBUG_DEFINE_FUNC(requestSem)

	XLONG stat=X_NDS_OS_STATUS_OK;

	if(ChunkStatSemaphore!=XNULL)
	{
		if((ChunkStatSemCount == 0)||(ChunkStatSemLockingThreadID!= X_NDS_OS_Get_Task_Handle()))
		{	
     	    if ((stat = X_NDS_OS_RequestSemaphore(ChunkStatSemaphore)) == X_NDS_OS_STATUS_OK)
			{
			 ChunkStatSemCount++;
			 ChunkStatSemLockingThreadID = X_NDS_OS_Get_Task_Handle();
			}
		}
		else{/* ChunkStatSemCount!= 0 && ChunkStatSemLockingThreadID == current task handle*/

			ChunkStatSemCount++;
		}	
	}
	else{ /*ChunkStatSemaphore == XNULL*/
		stat=X_NDS_OS_STATUS_FAIL ;
	}
	return(stat);

}

/******************************************************************************
 *
 * releaseSem -- releasing chunkStat semaphore
 *
 *
 ******************************************************************************/
PRVFUNC XLONG releaseSem()
{
	XDEBUG_DEFINE_FUNC(releaseSem)

	XLONG stat=X_NDS_OS_STATUS_OK;;

	if(ChunkStatSemaphore!=XNULL)
	{
	    if((ChunkStatSemLockingThreadID != X_NDS_OS_Get_Task_Handle())||( ChunkStatSemCount == 0 ))
		{ /* Invalied thread trying to free the semaphore or
		     releasing a unaquired Sem*/
		  stat=X_NDS_OS_STATUS_FAIL;
		}
		else{
			 ChunkStatSemCount--;
			 if(ChunkStatSemCount == 0)
			 {
			 	ChunkStatSemLockingThreadID = 0xFFFFFFFF;
			    stat = X_NDS_OS_ReleaseSemaphore(ChunkStatSemaphore);
			    
			 }
		}
	}
	else{ /*ChunkStatSemaphore == XNULL*/
		stat=X_NDS_OS_STATUS_FAIL ;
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
 *	MAX_CONTEXTS  - if the context is not found
 *
 ******************************************************************************/
PRVFUNC XUSHORT searchForHandle(CHUNKSTAT_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(searchForHandle)

	XUSHORT i;

	for (i = 0; i < MAX_CONTEXTS; i++)
	{
		if ( ContextInfo[i].chunksHandle == handle)
		{
				return(i);
		}
	}
#if 0
	XDEBUG_ASSERT_ZERO("handle does not exists");
#endif
	return MAX_CONTEXTS;

}

/******************************************************************************
 *
 * chunkStateToString -- translate state enum value to its name string            
 *
 *	INPUTS:
 *
 *	   chunkState        chunk state
 *
 *	RETURN:
 *
 *	string pointer
 *
 ******************************************************************************/

char *chunkStateToString(CHUNKSTAT_CHUNK_STATE chunkState)
{
	XDEBUG_DEFINE_FUNC(chunkStateToString)

	 switch (chunkState)
    {
		case E_CHUNKSTAT_STATE_UNDEFINED:
			return "E_CHUNKSTAT_STATE_UNDEFINED";
		case E_CHUNKSTAT_STATE_RECORDED_COMPLETE:
			return "E_CHUNKSTAT_STATE_RECORDED_COMPLETE";
		case E_CHUNKSTAT_STATE_NOT_RECORDED:
			return "E_CHUNKSTAT_STATE_NOT_RECORDED";
		case E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE:
			return "E_CHUNKSTAT_STATE_RECORDED_NOT_COMPLETE";
		case E_CHUNKSTAT_STATE_FAILED:
			return "E_CHUNKSTAT_STATE_FAILED";
		case E_CHUNKSTAT_STATE_LAST:
			return "E_CHUNKSTAT_STATE_LAST";
    }

	 return "Illegal CHUNKSTAT_CHUNK_STATE";
}

/*===========================================================================*/
PRVFUNC XULONG XI64Low(const XI64 *value)
{
    XULONG low;
    XLONG high;

    XI64GetLong(value, &high, &low);
    return low;
}

/*===========================================================================*/
PRVFUNC XLONG XI64Hi(const XI64 *value)
{
    XULONG low;
    XLONG high;

    XI64GetLong(value, &high, &low);
    return high;
}

#ifdef SAM_API_SUPPORT
static XTVFSSTATUS convertToXtvFsStatus(SAM_STATUS sam_status)
{
    switch(sam_status)
    {
        case SAM_OK:                    return XTVFS_SUCCEED; break;
        case SAM_INVALID_PARAMETERS:    return XTVFS_E_ARGUMENT; break;
        case SAM_INVALID_HANDLE:        return XTVFS_E_HANDLE; break;
        case SAM_BOF:                   return XTVFS_E_BOF; break;
        case SAM_NOENT:                 return XTVFS_E_NOENT; break;
        case SAM_EOF:                   return XTVFS_E_EOF; break;
        case SAM_NO_MEMORY:             return XTVFS_E_NO_MEM; break;
        case SAM_INVALID_ACCESS:        return XTVFS_E_ACCESS; break;
        case SAM_ALREADY_EXIST:         return XTVFS_E_EXIST; break;
        case SAM_INVALID:               return XTVFS_E_INVAL; break;
        case SAM_MFILE:                 return XTVFS_E_MFILE; break;
        case SAM_NO_SPACE:              return XTVFS_E_NOSPC; break;
        case SAM_ERROR_SHARE:           return XTVFS_E_SHARE; break;
        case SAM_INVALID_DEVICE:        return XTVFS_E_DEVICE; break;
        case SAM_BAD_DIR:               return XTVFS_E_BADDIR; break;
        case SAM_HW_ERROR:              return XTVFS_E_HARDWARE; break;
        case SAM_PARTITION_ERROR:       return XTVFS_E_PARTITION; break;
        case SAM_DATA_LOST:             return XTVFS_DATA_LOST; break;
        case SAM_DISK_FORMATTED:        return XTVFS_FORMATED; break;
        case SAM_INSUFFICIENT_POWER:    return XTVFS_E_POWER; break;
        case SAM_ZOMBIE_ERROR:          return XTVFS_E_ZOMBIE; break;
        default:
            return XTVFS_ERROR; 
            break;
    }
}
#endif


/* EOF */
