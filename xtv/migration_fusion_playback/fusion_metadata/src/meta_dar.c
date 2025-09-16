/*******************************************************************************
 *
 * meta_dar.c -- XTV Services (Metadata) interface to Darwin
 *
 * This file contains TV Core specific functions required by XTV Services
 * (Metadata).  The functions are defined in platform-independent file
 * meta_tvc.h, and a source file implementing these functions is provided for
 * each TV Core.  This file contains the implementation for Darwin
 *
 * Copyright (C) 2007 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_dar.c"
#endif

#include <string.h>

#include "nds/xstd.h"	   /* for bool */

#include "memman_api.h"		/* memory allocation */

#include "systemobject.h"
#include "systemobject_esi.h"

#include "meta_def.h"
#include "meta_utl.h"
#include "meta_tvc.h"
#include "meta_dar.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_DAR_FILE_ID, "META_DAR");

/******************** TYPE DEFINITIONS ****************************************/

/* for memman */
#define POOL_NAME					"METADATA"
#ifdef MEMMAN_TRACE_CALLS
#define EXTRA_BYTES_FOR_MEMMAN (400U)
#else
#define EXTRA_BYTES_FOR_MEMMAN (200U)
#endif

static MEMMAN_API_MemoryPoolHandle *pMemPool;
static MEMMAN_API_Allocator	*pMemAllocator;

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/


/*
  The variable pPid isn’t declare as constant because this function has
  a prototype that may not be changed
*/
/*lint -save -e818 */
META_STATUS MetaTvCoreGetXconPid	(XCONNECTION			connectionHandle,
									 META_PID_TYPE			pidType,
									 META_PID			   *pPid)
{
	META_DEBUG_DEFINE_FUNC("MetaTvCoreGetXconPid");

	META_PRINT_WARN_1( "xcon=0x%lx: This should have "
					   "been previously set by a call to MetaMwSetPid.",
						connectionHandle);

	/*	In Fusion, MDI will not fail the RASP prepare activity if there are no
		audio/video pids for live and record.
		If someone tries to record with invalid PMT it is his own responsibility
		and this may fail the playback. */
	*pPid = META_INVALID_PID;

	return META_SUCCESS;
}
/*lint +e818 */


META_STATUS MetaTvCoreGetTimeSec(XULONG 		*ptimeSec)
{
	META_DEBUG_DEFINE_FUNC("MetaTvCoreGetTimeSec");

	SYSTEM_STATUS	systemStatus;
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

	systemStatus = SYSTEMTIME_GetTime((SYSTEMTIME_TIMEDATE*)ptimeSec);
	if(systemStatus != SYSTEMTIME_STATUS_OK)
	{
		*ptimeSec = 0U ;
		META_PRINT_ERROR_1( "SYSTEMTIME_GetTime returned status = %d!",
							systemStatus);
		metaStatus = META_FAILURE;
	}

	return metaStatus;
}


META_STATUS MetaTvCoreGetAnsiTime	(void				   *pAnsiTimeData,
									 XULONG                *pDataLen,
									 META_ANSI_TYPE_DATA   *pdataType)
{
	META_DEBUG_DEFINE_FUNC("MetaTvCoreGetAnsiTime");

	META_STATUS             metaStatus;
	SYSTEM_STATUS systemStatus;
	SYSTEMTIME_TIMEDATE systemtime;
	XUCHAR					systemtimeMsb[sizeof(SYSTEMTIME_TIMEDATE)];

	metaStatus = META_SUCCESS;

	systemStatus = SYSTEMTIME_GetTime(&systemtime);
	if (systemStatus != SYSTEMTIME_STATUS_OK)
	{
		META_PRINT_ERROR_1( "MetaTvCoreGetAnsiTime: SYSTEMTIME_GetTime returned status = %d!",
						  systemStatus);
		metaStatus = META_FAILURE;
	}
/*************************************************************************************************
Later we need to add a conversion of the SYSTEMTIME_TIMEDATE to Ansi to sore also the ansi time
in order to support rollback
**************************************************************************************************/
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlIntToMsb (&systemtime, systemtimeMsb, sizeof(systemtime));

		if (metaStatus == META_SUCCESS)
		{
			*pDataLen = sizeof(systemtimeMsb);
			*pdataType = META_ANSI_TYPE_DATA_FUSION;
			/* the usage  with '&' below is legitimate */
			/*lint -save -e545 */
			memcpy(pAnsiTimeData,&systemtimeMsb,(unsigned int)(*pDataLen));
			/*lint +e545 */
		}
	}

	return (metaStatus);
}

META_STATUS  MetaDarConvertMsbUtcToNum (const XUCHAR					   *pMsbBuffer,
										 unsigned int				msbLength,
										 SYSTEMTIME_TIMEDATE	   *pSystemtime)
{
	META_STATUS  metaStatus;

	 metaStatus = MetaUtlMsbToInt	(pMsbBuffer, msbLength, pSystemtime, sizeof(SYSTEMTIME_TIMEDATE));

	 return (metaStatus);
}

META_STATUS  MetaDarConvertNumUtcToMsb      (SYSTEMTIME_TIMEDATE		   systemtime,
											XUCHAR					   *pMsbBuffer)
{
	META_STATUS  metaStatus;

	metaStatus = MetaUtlIntToMsb (&systemtime, pMsbBuffer, sizeof(SYSTEMTIME_TIMEDATE));

	return (metaStatus);
}




META_STATUS MetaTvCorePrintStatus	(META_CONTEXT			contextHandle,
									 int					fullStat)
{
	return META_SUCCESS;
}


META_STATUS MetaTvCoreGetTransportStreamType (XCONNECTION			connectionHandle,
    							              META_TRANSPORT_STREAM_TYPE		*pTSType)
{
	/*
		Currently this information is NOT available from SCI Object,
		so return default
	*/
	*pTSType = META_TRANSPORT_STREAM_MPEG2;
	return META_SUCCESS;
}


META_STATUS MetaTvCoreGetEncodingStreamType	(XCONNECTION			connectionHandle,
											 META_ENCODING_STREAM_TYPE		*pEncType)
{
	META_DEBUG_DEFINE_FUNC("MetaTvCoreGetEncodingStreamType");

	*pEncType = META_ENCODING_STREAM_MPEG2;
	META_PRINT_WARN_1( "xcon=0x%lx: should have "
				        "been previously set by MetaMwSetEncodingStreamType."
				        " RETURNING META_ENCODING_STREAM_MPEG2",
						connectionHandle);
/* This should really return META_FAILURE but keeping it as success for now
so that HFL (which doesn't get SCI object) will work!! */
	return META_SUCCESS;
}

/*
  We actually mean CLEAR but since we want to use the RASP and not RASP indexer
  we return none (see condition in meta_rsp)
 */
META_STATUS MetaTvCoreGetStreamProperties   (XCONNECTION			connectionHandle,
    						                 META_STREAM_PROPERTIES		*pProperties)
{
	/*
		Currently this information is NOT available from SCI Object,
		so return default
	*/
	*pProperties = META_STREAM_PROPERTIES_NONE;
	return META_SUCCESS;
}


META_STATUS MetaDarGetVideoInfoFromServiceComponentInfo(
										META_CONTEXT			contextHandle,
										SYSTEMOBJECT_HANDLE		msoHandle
										)
{
	META_DEBUG_DEFINE_FUNC("MetaDarGetVideoInfoFromServiceComponentInfo");

    SYSTEM_STATUS				sysStatus;
	META_STATUS					metaStatus;
    SYSTEMOBJECT_TYPE			msoType;
    XULONG					numChildObjects;
    XULONG					i;
    SYSTEMOBJECT_HANDLE			childHandle;
    SYSTEMOBJECT_TYPE			childType;
    XULONG					streamType;
	bool						videoFound;
	bool						audioFound;
	bool						bVideoWasSet;
	bool						bFirstAudioWasSet;
    XULONG					esPid;
	META_ENCODING_STREAM_TYPE	metaVideoStreamType;
	META_ENCODING_STREAM_TYPE	metaAudioStreamType;


    /* init with defaults */

    videoFound			= false;
	audioFound			= false;
	bVideoWasSet		= false;
	bFirstAudioWasSet	= false;
	metaStatus			= META_SUCCESS;
	metaVideoStreamType = META_ENCODING_STREAM_UNDEF;
	metaAudioStreamType = META_ENCODING_STREAM_UNDEF;
	numChildObjects		= 0U;
	childType			= SYSTEMOBJECT_TYPE_LASTVALUE; /* initialize to prevent compiler warning */

    /* parse SCI obj */
    sysStatus = SYSTEMOBJECT_GetType(msoHandle, &msoType);

	if	(!SYSTEM_STATUS_IS_OK(sysStatus))
	{
		META_PRINT_FATAL_3(
					"SYSTEMOBJECT_GetType for handle 0x%x returned "
					"status 0x%x, msoType = %d",
					msoHandle,
					sysStatus,
					msoType
					);
		metaStatus = META_FAILURE;
 		/*XERR_RAISE(msm_devman_status, MSM_DEVICEMAN_STATUS_ERROR);*/
	}

	if (msoType == SYSTEMOBJECT_TYPE_SCI)
	{
		if (	(SYSTEM_STATUS_IS_OK(sysStatus))
			&&	(metaStatus == META_SUCCESS)
		   )
		{
			sysStatus = SYSTEMOBJECT_GetNumChildObjects(
													msoHandle,
													(uint32_t*)(&numChildObjects)
													);
			if (!SYSTEM_STATUS_IS_OK(sysStatus))
			{
				META_PRINT_FATAL_2(
					"Failed to GetNumChildObjects for handle 0x%x, status 0x%x",
					msoHandle,
					sysStatus
					);
				metaStatus = META_FAILURE;
			}
		}

		/* note: if no child object, we will not return error. just video_found=false */
		for (	i = 0U;
				(	(i < numChildObjects)
				 && (	(videoFound == false)
			 		  ||(audioFound == false)
			 		)
				 && (SYSTEM_STATUS_IS_OK(sysStatus))
				 && (metaStatus == META_SUCCESS)
				);
				++i
			)
		{
			sysStatus = SYSTEMOBJECT_GetChildObjectHandle(
														msoHandle,
														i,
														&childHandle
														);
			if (	(!SYSTEM_STATUS_IS_OK(sysStatus))
				||	(childHandle == 0U)
			   )
			{
				META_PRINT_FATAL_2(
					"Failed to GetChildObjectHandle for handle 0x%x, status 0x%x",
					msoHandle,
					sysStatus
					);
				metaStatus = META_FAILURE;
			}

			if (	(SYSTEM_STATUS_IS_OK(sysStatus))
				&&	(metaStatus == META_SUCCESS)
			   )
			{
				sysStatus = SYSTEMOBJECT_GetType(childHandle, &childType);
				if (!SYSTEM_STATUS_IS_OK(sysStatus))
				{
					META_PRINT_FATAL_2(
						"Failed to GetType for child handle 0x%x, status 0x%x",
						childHandle,
						sysStatus
						);
					metaStatus = META_FAILURE;
				}
			}
			if (	(SYSTEM_STATUS_IS_OK(sysStatus))
				&&	(metaStatus == META_SUCCESS)
				&&	(childType == SYSTEMOBJECT_TYPE_ESI)
			   )
			{
				/* look for video MPEG2 or MPEG4 (or ESI audio types). MPEG1 ignored. */
				sysStatus = SYSTEMOBJECT_GetInteger(
													childHandle,
													SYSTEMOBJECT_ESI_PROPID_I_TYPE,
													(uint32_t*)(&streamType)
													);
				if (!SYSTEM_STATUS_IS_OK(sysStatus))
				{
					META_PRINT_FATAL_2(
						"Failed to GetInteger for SYSTEMOBJECT_ESI_PROPID_I_TYPE "
						"child handle 0x%x, status 0x%x",
						childHandle,
						sysStatus
						);
					metaStatus = META_FAILURE;
				}
				if (	(SYSTEM_STATUS_IS_OK(sysStatus))
					 &&	(	(streamType == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO)
						||	(streamType == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO)
						)
				   )
				{
					videoFound = true;


					/* convert streamType to metaVideoStreamType */
					if (streamType == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO)
					{
						metaVideoStreamType = META_ENCODING_STREAM_MPEG2;
						META_PRINT_DEBUG_0(
							"MetaDarGetVideoInfoFromServiceComponentInfo:"
							" got META_ENCODING_STREAM_MPEG2."
							);

					}
					if (streamType == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO)
					{
						metaVideoStreamType = META_ENCODING_STREAM_AVC;
						META_PRINT_DEBUG_0(
							"MetaDarGetVideoInfoFromServiceComponentInfo:"
							" got META_ENCODING_STREAM_AVC."
							);
					}


				}
				/* if not found video, check if found audio */
				else if (	(SYSTEM_STATUS_IS_OK(sysStatus))
						&&	(	(streamType == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_1_AUDIO)
							||	(streamType == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_AUDIO)
							||	(streamType == SYSTEMOBJECT_ESI_STREAM_TYPE_AC3_AUDIO)
							||	(streamType == SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_AUDIO)
							)
					)
				{
					audioFound = true;
					metaAudioStreamType = META_ENCODING_STREAM_AUDIO;
					META_PRINT_DEBUG_0(
							"MetaDarGetVideoInfoFromServiceComponentInfo:"
							" got META_ENCODING_STREAM_AUDIO."
							);
				}
				else
				{
					META_PRINT_WARN_2(	"con=0x%lx: In SYSTEMOBJECT_TYPE_ESI got "
										"unexpected streamType=%lu.",
										contextHandle,
										streamType);
				}
			}

			/* Get Video Pid */
			if (	(SYSTEM_STATUS_IS_OK(sysStatus))
				&&	(metaStatus == META_SUCCESS)
				&&	(childType == SYSTEMOBJECT_TYPE_ESI)
				&&	(videoFound == true)
				&&	(bVideoWasSet == false)
			   )
			{
				sysStatus = SYSTEMOBJECT_GetInteger(
													childHandle,
													SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
													(uint32_t*)(&esPid)
													);
				if (!SYSTEM_STATUS_IS_OK(sysStatus))
				{
					META_PRINT_FATAL_2(
						"Failed to GetInteger for SYSTEMOBJECT_ESI_PROPID_I_ESTPID "
						"child handle 0x%x, status 0x%x",
						childHandle,
						sysStatus
						);
					metaStatus = META_FAILURE;
				}
				if (	(SYSTEM_STATUS_IS_OK(sysStatus))
					&& 	(esPid != SYSTEMOBJECT_ESI_ESTPID_INVALID)
				   )
				{
					META_PRINT_DEBUG_1(
							"MetaDarGetVideoInfoFromServiceComponentInfo:"
							" got META_VIDEO_PID %lu.",
							esPid
							);
					/* Set video pid in handle */
					/* We don't need the function's return value, so we ignore it */
					/*lint -save -e534 */
					MetaMwSetPid(
								contextHandle,
								META_VIDEO_PID,
								(META_PID)esPid
								);
					/*lint +e534 */

					bVideoWasSet = true;
					/* what about other PID?*/
				}
			}

			/* Get Audio Pid */
			/*
				Note that this gets only the FIRST audio pid, even if there are
				multiple audio pids!
			*/
			if (	(SYSTEM_STATUS_IS_OK(sysStatus))
				&&	(metaStatus == META_SUCCESS)
				&&	(childType == SYSTEMOBJECT_TYPE_ESI)
				&&	(audioFound == true)
				&&	(bFirstAudioWasSet == false)
			   )
			{
				sysStatus = SYSTEMOBJECT_GetInteger(
													childHandle,
													SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
													(uint32_t*)(&esPid)
													);
				if (!SYSTEM_STATUS_IS_OK(sysStatus))
				{
					META_PRINT_FATAL_2(
						"Failed to GetInteger for SYSTEMOBJECT_ESI_PROPID_I_ESTPID "
						"child handle 0x%x, status 0x%x",
						childHandle,
						sysStatus
						);
					metaStatus = META_FAILURE;
				}
				if (	(SYSTEM_STATUS_IS_OK(sysStatus))
					&&	(esPid != SYSTEMOBJECT_ESI_ESTPID_INVALID)
				   )
				{
					META_PRINT_DEBUG_1(
							"MetaDarGetVideoInfoFromServiceComponentInfo:"
							" got META_AUDIO_PID %lu.",
							esPid
							);
					/* Set audio pid in handle */
					/* We don't need the function's return value, so we ignore it */
					/*lint -save -e534 */
					MetaMwSetPid(
								contextHandle,
								META_AUDIO_PID,
								(META_PID)esPid
								);

					bFirstAudioWasSet = true;
					/* what about other PID?*/
					/*
						The variable bFirstAudioWasSet will ensure that we set the
						audio pid as the first audio pid in the PMT, and that we
						do not overwrite this setting with successive audio pids
						in same PMT
					*/
				}
			}

		} /*for*/

		if (	(SYSTEM_STATUS_IS_OK(sysStatus))
			&&	(metaStatus == META_SUCCESS)
			)
		{
			if (true == videoFound)
			{
				/* Set stream type in handle */
				if (metaVideoStreamType != META_ENCODING_STREAM_UNDEF)
				{
					metaStatus = MetaMwSetEncodingStreamType(
															contextHandle,
															metaVideoStreamType
															);
				}
			}
			else if (true == audioFound)
			{
				/* Set stream type in handle */
				if (metaAudioStreamType != META_ENCODING_STREAM_UNDEF)
				{
					metaStatus = MetaMwSetEncodingStreamType(
														contextHandle,
														metaAudioStreamType);
				}
			}
			else
			{
				META_PRINT_ERROR_1("con=0x%lx: no video or audio found in SYSTEMOBJECT_TYPE_ESI",
								   contextHandle);
			}
		}
	}
	else
	{
		META_PRINT_DEBUG_4(
					"SYSTEMOBJECT_GetType for handle 0x%x returned "
					"status 0x%x, msoType = %d, only CSI [%d] is currently supported",
					msoHandle,
					sysStatus,
					msoType,
					SYSTEMOBJECT_TYPE_SCI);
	}
	/* what about transport type?  */

	return(metaStatus);
}

META_STATUS MetaTvCoreAllocAllTheMemory( XULONG allocationSize, void **ppBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaTvCoreAllocAllTheMemory");

	SYSTEM_STATUS	sysStatus;
	META_STATUS		metaStatus;
	void			*item;

	metaStatus = META_SUCCESS;

	if (ppBuffer == NULL)
	{
		metaStatus = META_FAILURE;
		META_PRINT_FATAL_0 ("ppBuffer is NULL");
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	when pool size is the given size, memman cannot allocate
		this size because it also needs space for management.
		To work around this we request additional EXTRA_BYTES_FOR_MEMMAN bytes */
		sysStatus = MEMMAN_API_MemoryPoolCreateP(
							&pMemPool,
							 POOL_NAME,
							 0U /* additional flags */,
							 NULL, /* Let MemMan decide address */
							 allocationSize + EXTRA_BYTES_FOR_MEMMAN, /* allocaiton size - see note below*/
							 MEMMAN_API_MEMORY_POOL_NO_CHUNK, /* the memory pool is not expandable */
							 0U /* not used */);
		if (!SYSTEM_STATUS_IS_OK(sysStatus))
		{
			metaStatus = META_FAILURE;
			META_PRINT_FATAL_1 ("MEMMAN_API_MemoryPoolCreateP failed sysStatus:0x%x",sysStatus);
		}
	}


	if (metaStatus == META_SUCCESS)
	{
		/* Create a new fixed-size element allocator */
		pMemAllocator = MEMMAN_API_CreateAllocatorP(
								pMemPool,
								allocationSize,
								1U, /* number of allocation */
								0U);

		if (pMemAllocator == NULL)
		{
			metaStatus = META_FAILURE;
			META_PRINT_FATAL_1 ("MEMMAN_API_CreateAllocatorP failed sysStatus:0x%x",sysStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		item = MEMMAN_API_AllocElementP(pMemPool, pMemAllocator);

		if (item == NULL)
		{
			metaStatus = META_FAILURE;
			META_PRINT_FATAL_1 ("MEMMAN_API_AllocElementP failed sysStatus:0x%x",sysStatus);
		}
		else
		{
			*ppBuffer = item;
			META_PRINT_FATAL_2 ("memory pool was allocated, size=%lu, address=%p",
								allocationSize,
								item);
		}
	}
	return (metaStatus);
}

META_STATUS MetaTvCoreDeallocMemory(void)
{
	META_DEBUG_DEFINE_FUNC("MetaTvCoreDeallocMemory");

	SYSTEM_STATUS	sysStatus;
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;

	sysStatus = MEMMAN_API_MemoryPoolDestroyP(pMemPool);

	if (!SYSTEM_STATUS_IS_OK(sysStatus))
	{
		metaStatus = META_FAILURE;
		META_PRINT_FATAL_0 ("MEMMAN_API_MemoryPoolDestroyP failed");
	}

	return (metaStatus);
}

