/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_mfs.c"
#endif

/******************************************************************************\
\Include files
\******************************************************************************/
#include <string.h>

#include "systemlocator.h"
#include "mfs_low.h"

#include "meta_def.h"
#include "meta_def_nds.h"
#include "meta_utl.h"
#include "meta_stb.h"
#include "meta_sri.h"
#include "meta_rpl.h"
#include "meta_utl.h"
#include "meta_var.h"
#include "meta_dar.h"
#include "meta_mfs.h"
#include "meta_mfs_int.h"
#include "meta_sup.h"
#include "meta_ind.h"
#include "meta_utc.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_MFS_FILE_ID, "META_MFS");

/******************************************************************************\
\Definitions
\******************************************************************************/
/* This is defined here temporary */
#define  META_MFS_PACKET_SIZE     188U


typedef struct META_MFS_MASTER_DESC_
{
	META_CONTEXT                  masterConHandle;
	MFS_LOW_SESSION_HANDLE        sessionHandle;
	MFS_LOW_SESSION_TYPE          sessionType;
}META_MFS_MASTER_DESC;

typedef struct META_MFS_PLAY_DESC_
{
	META_MFS_FILE_NAME			name;
	META_CONTEXT                playConHandle;
	XCONNECTION					connectionHandle;
	MFS_LOW_SESSION_HANDLE      sessionHandle;
	MFS_LOW_SESSION_TYPE        sessionType;
	XBOOL						bIsLegacy;
	SYSTEMLOCATOR_Handle		sourceLocator;
    META_PACKET_NUM				endPkt;
    META_TIME					endTime;
}META_MFS_PLAY_DESC;

/******************************************************************************\
\LOCAL FUNCTION PROTOTYPES
\******************************************************************************/
static META_STATUS getUtcByShrecTime(META_FILE_DIR			directoryHandle,
									 xint64_t				shrecTime,
									 SYSTEMTIME_TIMEDATE   *pUtcTime);

static META_STATUS getShrecTimeByUtc(META_FILE_DIR			directoryHandle,
									 SYSTEMTIME_TIMEDATE	utcTime,
									 xint64_t			   *pShrecTime);

static void fnCloseMfsLowSessionNotify (XULONG session_handle);

static META_STATUS compareUtcData(void	   *pDataBuffer1,
								  XULONG	dataLen1,
								  void	   *pDataBuffer2,
								  XULONG    dataLen2,
								  int	   *pResult);

static META_STATUS getMasterDesc (META_CONTEXT			   masterConHandle,
								  META_MFS_MASTER_DESC   **ppMasterContext);

static META_STATUS getPlayDesc (META_CONTEXT		   playConHandle,
								META_MFS_PLAY_DESC   **ppPlayContext);

/******************************************************************************\
\MODULE-LEVEL DATA
\******************************************************************************/
/*
Because we need to call MFS_LOW_MGMT_CloseSession AFTER the record/playback
was closed. We cannot use the usual mechanism.
Once this restriction will be removed, we can use the usual mechanism.
*/

static META_MFS_MASTER_DESC           *MetaMfsMasterDesc;
static META_MFS_PLAY_DESC             *MetaMfsPlayDesc;
static XULONG						  *PMaxContexts;

/******************************************************************************\
\Global functions
\******************************************************************************/

/******************************************************************************\
\meta_mfs_int.h functions
\******************************************************************************/

/*===========================================================================*/
META_STATUS MetaMfsInit(void)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsInit");

	META_STATUS						metaStatus = META_SUCCESS;

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);

	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(META_MFS_MASTER_DESC)));

	META_PRINT_DEBUG_2(	"sizeof(META_MFS_MASTER_DESC) = %lu, total requested: %lu", (unsigned long)sizeof(META_MFS_MASTER_DESC), (*PMaxContexts * sizeof(META_MFS_MASTER_DESC)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(META_MFS_PLAY_DESC)));

	META_PRINT_DEBUG_2(	"sizeof(META_MFS_PLAY_DESC) = %lu, total requested: %lu", (unsigned long)sizeof(META_MFS_PLAY_DESC), (*PMaxContexts * sizeof(META_MFS_PLAY_DESC)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	/*
	Because we need to call MFS_LOW_MGMT_CloseSession AFTER the record
	was closed. We cannot use the usual mechanism.
	Once this restriction will be removed, we can use the usual mechanism.
	*/

	/*
	We need to know the file name of the stream file when opening
	a session with MFS, the file name known only in meta_prp, so that the
	calling to MFS_LOW_MGMT_OpenSession will be from meta_prp.
	*/

	metaStatus = MetaSrvRegCompareUtcData	(compareUtcData);

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsSecondInit");

	META_STATUS 				status;
	unsigned int				i;

	/*	  Allocate and initialize the DetectContext.	 */
	status = META_MEM_ALLOC((*PMaxContexts * sizeof(META_MFS_MASTER_DESC)), META_NULL_HANDLE, (void **) &MetaMfsMasterDesc);
	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	status = META_MEM_ALLOC((*PMaxContexts * sizeof(META_MFS_PLAY_DESC)), META_NULL_HANDLE, (void **) &MetaMfsPlayDesc);
	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	for(i=0U; i<*PMaxContexts; i++)
	{
		MetaMfsMasterDesc[i].masterConHandle = META_NULL_HANDLE;
		MetaMfsMasterDesc[i].sessionHandle	 = MFS_LOW_SESSION_HANDLE_ILLEGAL;

		MetaMfsPlayDesc[i].playConHandle	= META_NULL_HANDLE;
		MetaMfsPlayDesc[i].sessionHandle	= MFS_LOW_SESSION_HANDLE_ILLEGAL;
	}

META_EXIT_POINT:
	return (status);
}


/*===========================================================================*/
META_STATUS	MetaMfsGetDirPathByLocator(SYSTEMLOCATOR_Handle  locator,
									   META_MFS_FILE_PATH    dirPath,
									   META_MFS_FILE_NAME	 name)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsGetDirPathByLocator");

	META_STATUS				metaStatus;
	SYSTEM_STATUS			sysStatus;
	SYSTEMLOCATOR_Type		locator_type;
	MFS_LOW_FILE_NAME 		property;
	MFS_LOW_FILE_PATH		mfsLowDirPath;

	metaStatus = META_SUCCESS;
	memset(property, 0, sizeof(property));

	/* Get the type of the locator */
	sysStatus = SYSTEMLOCATOR_GetType(locator, &locator_type);
	META_GO_SET_WARN_0(SYSTEM_STATUS_IS_OK(sysStatus), metaStatus, META_FAILURE, "Failed to get locator type");

	switch (locator_type)
	{
	case SYSTEMLOCATOR_TYPE_SHREC:
		sysStatus =	SYSTEMLOCATOR_GetStringProperty(
								locator,
								SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,
								MFS_LOW_MAX_FILE_NAME,
								(uint8_t *)property);
		META_GO_SET_WARN_0(SYSTEM_STATUS_IS_OK(sysStatus), metaStatus, META_FAILURE, "Failed to get property");
		break;

	case SYSTEMLOCATOR_TYPE_VFILE:
		sysStatus =	SYSTEMLOCATOR_GetStringProperty(
								locator,
								SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,
								MFS_LOW_MAX_FILE_NAME,
								(uint8_t *)property);
		META_GO_SET_WARN_0(SYSTEM_STATUS_IS_OK(sysStatus), metaStatus, META_FAILURE, "Failed to get property");
		break;
	default:
		META_PRINT_ERROR_1( "unexpected locator_type %d", locator_type);
		metaStatus = META_FAILURE;
		META_GO_IMMEDIATE();
		break;
	}

	sysStatus = MFS_LOW_SRVS_GetPFile_Directory_ByName(property, mfsLowDirPath);
	META_GO_SET_ERROR_1(sysStatus == MSM_MFS_STATUS_OK, metaStatus, META_FAILURE,
						"MFS_LOW_SRVS_GetPFile_Directory_ByName returned with status 0x%x", sysStatus);

	if (name != NULL)
	{
		strcpy((char*)name, (char*)property);
	}
	if (dirPath != NULL)
	{
		strcpy((char*)dirPath, (char*)mfsLowDirPath);
	}

	META_PRINT_DEBUG_1(
		" MFS_LOW_SRVS_GetPFile_Directory_ByName returned dir %s", mfsLowDirPath);

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsOpenRecord(META_CONTEXT				masterConHandle,
							  XCONNECTION				connectionHandle,
							  const META_MFS_FILE_NAME	name)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsOpenRecord");

	META_STATUS				metaStatus;
	SYSTEM_STATUS           mfsLowStatus;
	META_MFS_MASTER_DESC   *pMasterDesc;
	MFS_LOW_FILE_NAME       mfsLowFileName;

	metaStatus = getMasterDesc (masterConHandle, &pMasterDesc);

	if(metaStatus == META_SUCCESS)
	{
		pMasterDesc->masterConHandle = masterConHandle;
		strcpy((char *)mfsLowFileName, (char *)name);

		mfsLowStatus =  MFS_LOW_MGMT_OpenSession(
			mfsLowFileName,
			MFS_LOW_CLIENT_ID_MDI,
			&(pMasterDesc->sessionType),
			&(pMasterDesc->sessionHandle));

		if(mfsLowStatus != MSM_MFS_STATUS_OK)
		{
			META_PRINT_ERROR_2(
				"MetaMfsOpenRecord(con=0x%lx): MFS_LOW_MGMT_OpenSession returned"
				" with status %d",
				masterConHandle,
				mfsLowStatus);

			metaStatus = META_FAILURE;
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsCloseRecord(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsCloseRecord");

	META_STATUS				metaStatus;
	META_MFS_MASTER_DESC   *pMasterDesc;

	META_PRINT_DEBUG_1(
		"MetaMfsCloseRecord (con=0x%lx)",
		masterConHandle);

	metaStatus = getMasterDesc(masterConHandle, &pMasterDesc);

	if(metaStatus == META_SUCCESS)
	{
		/*
		to avoid deadlock between MFS and MDI, we need to close the
		session outside the start/stop semaphore. Therefor the calling to
		MFS_LOW to close the session is handled asynchronous.
		*/

		META_PRINT_DEBUG_2(
			"MetaMfsCloseRecord (con=0x%lx) closing session 0x%lx ",
			masterConHandle,
			pMasterDesc->sessionHandle);

		metaStatus = MetaSupAsyncGeneral(	fnCloseMfsLowSessionNotify,
			(XULONG)pMasterDesc->sessionHandle);
	}

	pMasterDesc->masterConHandle	= META_NULL_HANDLE;
	pMasterDesc->sessionHandle		= MFS_LOW_SESSION_HANDLE_ILLEGAL;

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsOpenPlayback(META_CONTEXT				playConHandle,
								XCONNECTION					connectionHandle,
								SYSTEMLOCATOR_Handle		sourceLocator,
								const META_MFS_FILE_NAME	name)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsOpenPlayback");

	META_STATUS				metaStatus;
	SYSTEM_STATUS           mfsLowStatus;
	META_MFS_PLAY_DESC	   *pPlayDesc;
	MFS_LOW_FILE_NAME       mfsLowFileName;


	metaStatus = getPlayDesc (playConHandle, &pPlayDesc);

	if(metaStatus == META_SUCCESS)
	{

		pPlayDesc->connectionHandle = connectionHandle;

		strcpy((char*)mfsLowFileName, (char*)name);

		mfsLowStatus =  MFS_LOW_MGMT_OpenSession(
			mfsLowFileName,
			MFS_LOW_CLIENT_ID_MDI,
			&(pPlayDesc->sessionType),
			&(pPlayDesc->sessionHandle));

		if(mfsLowStatus != MSM_MFS_STATUS_OK)
		{
			META_PRINT_ERROR_3(
				"MetaMfsOpenPlaybackSession(name=%s XCon=%lx): MFS_LOW_MGMT_OpenSession returned"
				" with status %d",
				name,
				connectionHandle,
				mfsLowStatus);

			metaStatus = META_FAILURE;
		}
		mfsLowStatus = MFS_LOW_SRVS_IsLegacy (pPlayDesc->sessionHandle ,&(pPlayDesc->bIsLegacy));
		if(mfsLowStatus != MSM_MFS_STATUS_OK)
		{
			META_PRINT_ERROR_3(
				"MetaMfsOpenPlaybackSession(name=%s XCon=%lx): MFS_LOW_SRVS_IsLegacy failed"
				" with status %d",
				name,
				connectionHandle,
				mfsLowStatus);

			metaStatus = META_FAILURE;
		}

		pPlayDesc->sourceLocator = sourceLocator;
		pPlayDesc->playConHandle = playConHandle;

		pPlayDesc->endPkt = Zero64;
		pPlayDesc->endTime = Zero64;
	}
	return(metaStatus);
}
/*===========================================================================*/
META_STATUS MetaMfsClosePlayback (META_CONTEXT playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsClosePlayback");

	META_STATUS				metaStatus;
	META_MFS_PLAY_DESC	   *pPlayDesc;

	META_PRINT_DEBUG_1(
		"MetaMfsClosePlaybackSession (con=0x%lx)",
		playConHandle);

	metaStatus = getPlayDesc (playConHandle, &pPlayDesc);

	if(metaStatus == META_SUCCESS)
	{
		/*
		to avoid deadlock between MFS and MDI, we need to close the
		session outside the start/stop semaphore. Therefor the calling to
		MFS_LOW to close the session is handled asynchronous.
		*/

		META_PRINT_DEBUG_2(
			"MetaMfsClosePlaybackSession (con=0x%lx) closing session 0x%lx ",
			playConHandle,
			pPlayDesc->sessionHandle);
		metaStatus = MetaSupAsyncGeneral(	fnCloseMfsLowSessionNotify,
			(XULONG)pPlayDesc->sessionHandle);
	}

	pPlayDesc->playConHandle	= META_NULL_HANDLE;
	pPlayDesc->sessionHandle	= MFS_LOW_SESSION_HANDLE_ILLEGAL;

	return(metaStatus);
}
/*===========================================================================*/
META_STATUS MetaMfsIsLegacyRecording(META_CONTEXT				playConHandle,
	XBOOL					   *pIsLegacy)
{
	META_STATUS				metaStatus;
	META_MFS_PLAY_DESC	   *pPlayDesc;

	metaStatus = getPlayDesc (playConHandle, &pPlayDesc);

	if(metaStatus == META_SUCCESS)
	{
		*pIsLegacy = pPlayDesc->bIsLegacy;
	}

	return(metaStatus);
}
/*===========================================================================*/
META_STATUS MetaMfsGetPlaybackBoundaries (META_CONTEXT				playConHandle,
										  XBOOL						bSearchFromCurrPos,
										  META_PACKET_NUM			*pSearchPkt,
										  META_TIME					*pSearchTime,
										  META_PACKET_NUM			*pStartPkt,
										  META_TIME					*pStartTime,
										  META_PACKET_NUM			*pEndPkt,
										  META_TIME					*pEndTime)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsGetPlaybackBoundaries");

	META_STATUS			    metaStatus;
	SYSTEM_STATUS           mfsLowStatus;
	META_MFS_PLAY_DESC     *pPlayDesc;
	XI64					startBytes;
	XI64					startPacket;
	XI64					startTime;
	XI64					endBytes;
	XI64					endPacket;
	XI64					endTime;
	XI64					packetSize64;
	META_PACKET_NUM			currentPositionPacket;
	XI64					currentPositionBytes;
	XI64                    mfsLowInvalidValue;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	META_PRINT_TRACE_1( "MetaMfsGetPlaybackBoundaries(con=0x%lx)", playConHandle);

	startPacket = Zero64;
	startTime = Zero64;
	endPacket = Invalid64;
	endTime = Invalid64;
	pPlayDesc = NULL;

	/* initialize the variable for invalid value */
	XI64SetLong(&mfsLowInvalidValue, MFS_LOW_XI64_HIGH_INVALID_VAL, MFS_LOW_XI64_LOW_INVALID_VAL);

	/* initialize the variable for packet size */
	XI64SetLong(&packetSize64, 0, (XULONG)META_MFS_PACKET_SIZE);

	metaStatus = getPlayDesc (playConHandle, &pPlayDesc);

	META_GO_ERROR_1(metaStatus == META_SUCCESS, "can't find a context for p.con=0x%lx", playConHandle);

	if (pPlayDesc->playConHandle != playConHandle)
	{
		META_PRINT_WARN_1( "can't find a context at meta_mfs to p.con=0x%lx, assuming the we are in the middle of deviceman_open, returnign boundaries inf:0 (no range)",
			playConHandle);

		startPacket = Invalid64;
		startTime = Invalid64;
		endPacket = Zero64;
		endTime = Zero64;
		META_GO_IMMEDIATE();
	}

	metaStatus = MetaSupGetPlaybackPosition(playConHandle, &currentPositionPacket, NULL);

	/* It's a patch to the CQ171847
	It should be fixed by openning a session with MFS. For the moment, MFS is in charge to check that the request
	is in the vfile boundaries when calling convert shrec to time and vice versa */
	META_GO_SET(metaStatus == META_SUCCESS, metaStatus, META_SUCCESS);

	META_PRINT_TRACE_2( "MetaMfsGetPlaybackBoundaries: MetaSupGetPlaybackPosition(con=0x%lx) returned currentPkt=%s ",
		playConHandle,
		MetaUtlXi64ToHex(currentPositionPacket, hex64Buffer));

	/* if meta_sup returned a invalid value, it means that there
	still wasn't any set position to MDI. In this case call MFS
	with the mfs_low invalid value. */
	if (MetaUtlTestInvalidUI64(&currentPositionPacket) == XTRUE)
	{
		XI64SetLong(&currentPositionBytes, MFS_LOW_XI64_HIGH_INVALID_VAL, MFS_LOW_XI64_LOW_INVALID_VAL);
	}
	else
	{
		META_PRINT_TRACE_2( "MetaMfsGetPlaybackBoundaries(con=0x%lx) packeySize=%s ",
			playConHandle,
			MetaUtlXi64ToHex(packetSize64, hex64Buffer));

		XI64Mul(&currentPositionBytes, &currentPositionPacket, &packetSize64);
	}

	META_PRINT_TRACE_2( "MetaMfsGetPlaybackBoundaries(con=0x%lx) calls MFS_LOW_SRVS_Get_Boundaries_BySession with pos=%s ",
		playConHandle,
		MetaUtlXi64ToHex(currentPositionBytes, hex64Buffer));

	mfsLowStatus = MFS_LOW_SRVS_Get_Boundaries_BySession(
		pPlayDesc->sessionHandle,
		currentPositionBytes,
		&startBytes,
		&startTime,
		&endBytes,
		&endTime);

	META_GO_SET_ERROR_2(mfsLowStatus == MSM_MFS_STATUS_OK, metaStatus,  META_FAILURE,
						"(con=0x%lx): MFS_LOW_SRVS_Get_Boundaries_BySession returned with status %d",
						playConHandle,
						mfsLowStatus);

	if (XI64Equal(&startBytes, &mfsLowInvalidValue))
	{
		MetaUtlSetInvalidUI64(&startPacket);
	}
	else
	{
		XI64Div(&startPacket, &startBytes, &packetSize64);
	}

	if (XI64Equal(&startTime, &mfsLowInvalidValue))
	{
		MetaUtlSetInvalidUI64(&startTime);
	}

	if (XI64Equal(&endBytes, &mfsLowInvalidValue))
	{
		MetaUtlSetInvalidUI64(&endPacket);
	}
	else
	{
		XI64Div(&endPacket, &endBytes, &packetSize64);
	}

	if (XI64Equal(&endTime, &mfsLowInvalidValue))
	{
		MetaUtlSetInvalidUI64(&endTime);
	}

META_EXIT_POINT:
	if (pPlayDesc != NULL)
	{
		if (	XI64GR(&pPlayDesc->endTime, &endTime)
			||	XI64GR(&pPlayDesc->endPkt, &endPacket))
		{
			META_PRINT_WARN_5( "Milestone : the boundaries (playConHandle=%#x) were decresed time %s->%s, packet %s->%s",
				playConHandle,
				MetaUtlXi64ToHex(pPlayDesc->endTime, hex64Buffer),
				MetaUtlXi64ToHex(endTime, hex64Buffer2),
				MetaUtlXi64ToHex(pPlayDesc->endPkt, hex64Buffer3),
				MetaUtlXi64ToHex(endPacket, hex64Buffer4));
		}

		pPlayDesc->endTime = endTime;
		pPlayDesc->endPkt = endPacket;
	}

	if (pStartPkt != NULL)
	{
		*pStartPkt = startPacket;
	}
	if (pStartTime != NULL)
	{
		*pStartTime = startTime;
	}
	if (pEndPkt != NULL)
	{
		*pEndPkt = endPacket;
	}
	if (pEndTime != NULL)
	{
		*pEndTime = endTime;
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsGetPlaySpan(	META_CONTEXT			playConHandle,
								META_PACKET_NUM 		requestedPkt,
								XBOOL					*pbIsGc,
								META_PACKET_NUM			*pStartPkt,
								META_TIME				*pStartTime,
								META_PACKET_NUM			*pEndPkt,
								META_TIME				*pEndTime,
								XBOOL					*pIsStartBOF,
								XBOOL					*pIsEndEOF)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsGetPlaySpan");

	META_STATUS 			metaStatus;
	SYSTEM_STATUS			mfsLowStatus;
	XI64					packetSize64;
	XI64					requestedPositionBytes;
	META_MFS_PLAY_DESC	   *pPlayDesc;
	XI64					startBytes;
	XI64					startTime;
	XI64					endBytes;
	XI64					endTime;
	MFS_LOW_REQUEST_STATUS	reqStatus;
	XI64                    mfsLowInvalidValue;
	XBOOL					bIsGc;

#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
#endif

	META_PRINT_TRACE_1( "MetaMfsGetPlaySpan(con=%#x)", playConHandle);

	/* initialize the variable for invalid value */
	XI64SetLong(&mfsLowInvalidValue, MFS_LOW_XI64_HIGH_INVALID_VAL, MFS_LOW_XI64_LOW_INVALID_VAL);

	XI64SetLong(&packetSize64, 0, (XULONG)META_MFS_PACKET_SIZE);

	metaStatus = getPlayDesc (playConHandle, &pPlayDesc);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "can't find a context for p.con=0x%lx", playConHandle);

	XI64Mul(&requestedPositionBytes, &requestedPkt, &packetSize64);

	META_PRINT_TRACE_2( "(con=%#x) calls MFS_LOW_SRVS_Get_SpanEx with pos=%s ",
		playConHandle, MetaUtlXi64ToHex(requestedPositionBytes, hex64Buffer));

	mfsLowStatus = MFS_LOW_SRVS_Get_SpanEx(pPlayDesc->sourceLocator,
											requestedPositionBytes,
											XTRUE,
											&bIsGc,
											&startBytes,
											&startTime,
											&endBytes,
											&endTime,
											&reqStatus);

	META_GO_SET_ERROR_2(mfsLowStatus == MSM_MFS_STATUS_OK, metaStatus,  META_FAILURE,
						"(con=0x%lx): MFS_LOW_SRVS_Get_SpanEx returned with status %d",
						playConHandle,
						mfsLowStatus);

	if (pStartPkt != NULL)
	{
		if (XI64Equal(&startBytes, &mfsLowInvalidValue))
		{
			MetaUtlSetInvalidUI64(pStartPkt);
		}
		else
		{
			XI64Div(pStartPkt, &startBytes, &packetSize64);
		}
	}
	if (pStartTime != NULL)
	{
		if (XI64Equal(&startTime, &mfsLowInvalidValue))
		{
			MetaUtlSetInvalidUI64(pStartTime);
		}
		else
		{
			XI64Set(pStartTime, &startTime);
		}
	}
	if (pEndPkt != NULL)
	{
		if (XI64Equal(&endBytes, &mfsLowInvalidValue))
		{
			MetaUtlSetInvalidUI64(pEndPkt);
		}
		else
		{
			XI64Div(pEndPkt, &endBytes, &packetSize64);
		}
	}
	if (pEndTime != NULL)
	{
		if (XI64Equal(&endTime, &mfsLowInvalidValue))
		{
			MetaUtlSetInvalidUI64(pEndTime);
		}
		else
		{
			XI64Set(pEndTime, &endTime);
		}
	}
	if (pIsStartBOF != NULL)
	{
		if ((reqStatus & MFS_LOW_REQUEST_STATUS_BOF) == MFS_LOW_REQUEST_STATUS_BOF)
		{
			*pIsStartBOF = XTRUE;
		}
		else
		{
			*pIsStartBOF = XFALSE;
		}
	}
	if (pIsEndEOF != NULL)
	{
		if ((reqStatus & MFS_LOW_REQUEST_STATUS_EOF) == MFS_LOW_REQUEST_STATUS_EOF)
		{
			*pIsEndEOF = XTRUE;
		}
		else
		{
			*pIsEndEOF = XFALSE;
		}
	}
	if (pbIsGc != NULL)
		{
		*pbIsGc = bIsGc;
		}
META_EXIT_POINT:
	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaMfsGetVfileBoundaries (
				META_FILE_DIR			directoryHandle,
				SYSTEMLOCATOR_Handle	vfileLocator,
				XI64					*pBytesLength,
				META_TIME				*pStartTime,
				META_TIME				*pTimeLength)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsGetVfileBoundaries");

	META_STATUS			    metaStatus;
	SYSTEM_STATUS           mfsLowStatus;
	MSM_MFS_VFILE_INFO      vfileInfo;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	metaStatus = META_SUCCESS;

	if ((pBytesLength == NULL) && (pStartTime == NULL) && (pTimeLength == NULL))
	{
		META_PRINT_ERROR_1 ("directoryHandle=%s, all out parameters are NULL", (char*)directoryHandle);
		metaStatus = META_FAILURE;
	}

	if (metaStatus == META_SUCCESS)
	{
		mfsLowStatus = MSM_MFS_VFile_GetInfo(vfileLocator, &vfileInfo);

		if (mfsLowStatus != MSM_MFS_STATUS_OK)
		{
			META_PRINT_ERROR_2("MSM_MFS_VFile_GetInfo failed [vfileLocator = 0x%x, dir=%s]", vfileLocator, (char*)directoryHandle);

			metaStatus = META_FAILURE;
		}
	}

	/* update the output parameters */
	if (metaStatus == META_SUCCESS)
	{
		if (pBytesLength != NULL)
		{

			xint64_t_to_XI64(&(vfileInfo.vfile_size_bytes), pBytesLength);
			META_PRINT_DEBUG_2 ("directoryHandle=%s, byte length=%s",
									(char*)directoryHandle,
									MetaUtlXi64ToHex(*pBytesLength, hex64Buffer));
		}

		if (pStartTime != NULL)
		{
			xint64_t_to_XI64(&(vfileInfo.vfile_start_time), pStartTime);
			META_PRINT_DEBUG_2 ("directoryHandle=%s, start time=%s",
									(char*)directoryHandle,
									MetaUtlXi64ToHex(*pStartTime, hex64Buffer));
		}

		if (pTimeLength != NULL)
		{
			xint64_t_to_XI64(&(vfileInfo.vfile_duration), pTimeLength);
			META_PRINT_DEBUG_2 ("directoryHandle=%s, time length=%s",
									(char*)directoryHandle,
									MetaUtlXi64ToHex(*pTimeLength, hex64Buffer));
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsGetRootDir (char*	rootDir)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsGetRootDir");

	META_STATUS 		metaStatus;
	SYSTEM_STATUS		mfsLowStatus;

	metaStatus = META_SUCCESS;

	mfsLowStatus = MFS_LOW_GetRootDir((MFS_LOW_FILE_PATH *)rootDir);

	if (SYSTEM_STATUS_IS_OK(mfsLowStatus))
	{
		META_PRINT_DEBUG_1("MFS_LOW_GetRootDir returns %s", rootDir);
	}
	else
	{
		META_PRINT_ERROR_1("MFS_LOW_GetRootDir failed. return status = 0x%x", mfsLowStatus);
		metaStatus = META_FAILURE;
	}

	return metaStatus;
}

/******************************************************************************\
\meta_mfs.h functions
\******************************************************************************/
/*===========================================================================*/
META_STATUS MetaMfsGetUtcByShrecTime(
	META_FILE_DIR			directoryHandle,
	xint64_t				shrecTime,
	SYSTEMTIME_TIMEDATE    *pUtcTime)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsGetUtcByShrecTime");

	META_STATUS metaStatus;
	XBOOL		bUtcCalculated;

	metaStatus = MetaUtcGetUtcByShrecTime(directoryHandle,
		shrecTime,
		&bUtcCalculated,
		pUtcTime);

	if (	(	(META_SUCCESS == metaStatus)
		||	(META_WARN_AFTER_END == metaStatus)
		)
		&&	(XTRUE == bUtcCalculated)
		)
	{
		META_PRINT_DEBUG_2(
			"MetaMfsGetUtcByShrecTime:"
			" utc time=%d status=%d, calculate based on UTC cache",
			*pUtcTime,
			metaStatus);
	}
	else
	{
		metaStatus = getUtcByShrecTime(directoryHandle,
			shrecTime,
			pUtcTime);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsGetShrecTimeByUtc(
	META_FILE_DIR			directoryHandle,
	SYSTEMTIME_TIMEDATE	utcTime,
	xint64_t			   *pShrecTime)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsGetShrecTimeByUtc");

	META_STATUS metaStatus;
	XBOOL		bTimeCalculated;

	metaStatus = MetaUtcGetShrecTimeByUtc(directoryHandle,
		utcTime,
		&bTimeCalculated,
		pShrecTime);
	if (	(	(META_SUCCESS == metaStatus)
		||	(META_WARN_AFTER_END == metaStatus)
		)
		&&	(XTRUE == bTimeCalculated)
		)
	{
		META_PRINT_DEBUG_3(
			"MetaMfsGetShrecTimeByUtc(dir=%s): utc=%d "
			" status=%u based on UTC cache",
			(char *)directoryHandle,
			utcTime,
			metaStatus);
	}
	else
	{
		metaStatus = getShrecTimeByUtc(directoryHandle,
			utcTime,
			pShrecTime);
	}
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsGetCurrentRecordPosition (META_FILE_DIR	 directoryHandle,
	XBOOL			 bNeedAccuracy,
	XI64		    *pShrecTime,
	XI64           *pBytes)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsGetCurrentRecordPosition");

	META_STATUS         metaStatus;
	META_TIME			lastTime;
	META_PACKET_NUM		lastPacket;
	XI64				packetSize64;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64                  hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	XI64SetLong(&packetSize64, 0, META_MFS_PACKET_SIZE);

	metaStatus = MetaSupGetLastTimeAndPacket (directoryHandle,
		0u,
		bNeedAccuracy,
		&lastTime,
		&lastPacket);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_2(
			"MetaMfsGetCurrentRecordPosition: failed to get last time and"
			" packet for DIR= %s (metaStatus=%d).",
			(char *)directoryHandle,
			metaStatus);
	}
	else
	{
		META_PRINT_DEBUG_3(
			"MetaMfsGetCurrentRecordPosition: dir (%s) return time %s and"
			" packet %s",
			(char *)directoryHandle,
			MetaUtlXi64ToHex(lastTime, hex64Buffer),
			MetaUtlXi64ToHex(lastPacket, hex64Buffer2));

		if (bNeedAccuracy == XTRUE)
		{
			META_PRINT_WARN_3(
			"Milestone : MetaMfsGetCurrentRecordPosition: bNeedAccuracy=true dir (%s) return time %s and"
			" packet %s",
			(char *)directoryHandle,
			MetaUtlXi64ToHex(lastTime, hex64Buffer),
			MetaUtlXi64ToHex(lastPacket, hex64Buffer2));
		}

		if (MetaUtlTestInvalidUI64(&lastPacket) != XTRUE)
		{
			if(pShrecTime != NULL)
			{
				*pShrecTime = lastTime;
			}
			if(pBytes != NULL)
			{

				XI64Mul(pBytes, &lastPacket, &packetSize64);
				/*
				We must return the number of bytes written, so
				add packetSize64 to the product above to include
				the number of bytes written in the last packet
				(since packet numbering starts at 0, but bytes
				numbering begins at 1 (# of bytes written)).

				XI64Add(pBytes, pBytes, &packetSize64);*/
			}
		}
		else
		{
			META_PRINT_WARN_0(
				"MetaMfsGetCurrentRecordPosition: got invalid set to 0");
			/*
			If MetaSupGetLastTimeAndPacket returned invalid
			values, that means that we haven't gotten any
			events from the rasp yet, so return bytes = 0
			and time = 0.
			*/
			if(pBytes != NULL)
			{
				XI64SetLong(pBytes, 0, 0U);
			}
			if(pShrecTime != NULL)
			{
				XI64SetLong(pShrecTime, 0, 0U);
			}
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsConvertBytesToTime (META_FILE_DIR	 directoryHandle,
	XI64              bytes,
	XI64             *pAbsTime)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsConvertBytesToTime");

	META_STATUS			metaStatus;
	META_STATUS			tempMetaStatus;
	META_PACKET_NUM		packetNum;
	XI64				packetSize64;
	unsigned int		packetSize;
	META_URL			dest_url;
	META_CONTEXT		playConHandle;
	XBOOL				bNewPlayOpened;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus		= META_SUCCESS;
	playConHandle	= META_NULL_HANDLE;


	META_PRINT_DEBUG_2(
		"dir=%s, bytes=%s.",
		(char *)directoryHandle,
		MetaUtlXi64ToHex(bytes, hex64Buffer)
		);

	strcpy(dest_url, "localhost");

	metaStatus = MetaSupGetPlaybackByDirByTimeOrBytes(
		directoryHandle,
		dest_url,
		Invalid64,
		bytes,
		&playConHandle,
		&bNewPlayOpened);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
			"MetaSupGetPlaybackByDirByTimeOrBytes failed (metaStatus=%d).",
			metaStatus);
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupGetTransportPacketSize(playConHandle, &packetSize);

		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaMfsConvertBytesToTime: MetaSupGetTransportPacketSize"
				" failed (metaStatus=%d).",
				metaStatus);
		}
		else
		{
			XI64SetLong(&packetSize64, 0, (XULONG)packetSize);
			XI64Div(&packetNum, &bytes, &packetSize64);
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/* the variable packetNum was initialized */
		/*lint -save -e645 -e644 */
		metaStatus = MetaSupConvertPacket (playConHandle,packetNum,pAbsTime, NULL);
		/*lint +e645 +e644 */
	}

	if (   (metaStatus != META_SUCCESS)
		&& (metaStatus != META_WARN_BEFORE_BEGIN)
		&& (metaStatus != META_WARN_AFTER_END)
		)
	{
		META_PRINT_FATAL_2(
			"MetaSupConvertPacket packetNum=%s failed (metaStatus=%d).",
			MetaUtlXi64ToHex(packetNum, hex64Buffer),
			metaStatus);
	}

	if (playConHandle != META_NULL_HANDLE)
	{
		tempMetaStatus = MetaSupReleasePlayback(playConHandle, bNewPlayOpened);
		if(tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaSupReleasePlayback failed (tempMetaStatus=%d).",
				tempMetaStatus);
			metaStatus = tempMetaStatus;
		}
	}

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_WARN_AFTER_END)
		)
	{
		META_PRINT_DEBUG_4(
			"dir (%s): offset =%s bytes converted to time=%s msec, metaStatus[%s]",
			(char *)directoryHandle,
			MetaUtlXi64ToHex(bytes, hex64Buffer),
			MetaUtlXi64ToHex(*pAbsTime, hex64Buffer2),
			MetaUtlStatusToString(metaStatus));
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMfsConvertTimeToBytes (META_FILE_DIR	 directoryHandle,
	XI64              absTime,
	XI64             *pBytes)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsConvertTimeToBytes");

	META_STATUS    metaStatus;
	META_STATUS    tempMetaStatus;

	META_PACKET_NUM		packetNum;
	XI64				packetSize64;
	META_URL				dest_url;
	META_CONTEXT			playConHandle;
	unsigned int			packetSize;
	XBOOL				bNewPlayOpened;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus		= META_SUCCESS;
	playConHandle	= META_NULL_HANDLE;

	META_PRINT_DEBUG_2(
		"dir=%s, time=%s.",
		(char *)directoryHandle,
		MetaUtlXi64ToHex(absTime, hex64Buffer)
		);

	strcpy(dest_url, "localhost");

	metaStatus = MetaSupGetPlaybackByDirByTimeOrBytes(
		directoryHandle,
		dest_url,
		absTime,
		Invalid64,
		&playConHandle,
		&bNewPlayOpened);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
			"MetaSupGetPlaybackByDirByTimeOrBytes failed (metaStatus=%d).",
			metaStatus);
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupGetTransportPacketSize(playConHandle, &packetSize);

		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaSupGetTransportPacketSize failed (metaStatus=%d).",
				metaStatus);
		}
		else
		{
			XI64SetLong(&packetSize64, 0, (XULONG)packetSize);
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupConvertTime (playConHandle,
			(int)META_ORIGIN_RECORD_BEGIN,
			absTime,
			NULL,
			&packetNum);
	}


	if (   (metaStatus != META_SUCCESS)
		&& (metaStatus != META_WARN_BEFORE_BEGIN)
		&& (metaStatus != META_WARN_AFTER_END)
		)
	{
		META_PRINT_FATAL_1(
			"MetaSupConvertTime failed (metaStatus=%d).",
			metaStatus);
	}

	if (playConHandle != META_NULL_HANDLE)
	{
		tempMetaStatus = MetaSupReleasePlayback(playConHandle, bNewPlayOpened);
		if(tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaSupReleasePlayback failed (tempMetaStatus=%d).",
				tempMetaStatus);
			metaStatus = tempMetaStatus;
		}
	}

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_WARN_AFTER_END)
		)
	{
		/* the variables packetNum and packetSize64 were initialized */
		/*lint -save -e645 –e644*/
		XI64Mul(pBytes, &packetNum, &packetSize64);
		/*lint +e645 –e644 */

		META_PRINT_DEBUG_4(
			"dir (%s): time=%s converted to bytes=%s, metaStatus[%s]",
			(char *)directoryHandle,
			MetaUtlXi64ToHex(absTime, hex64Buffer),
			MetaUtlXi64ToHex(*pBytes, hex64Buffer2),
			MetaUtlStatusToString(metaStatus));
	}

	return (metaStatus);
}
/*lint -save -e818 PC lint is wrong for this warning */
/*===========================================================================*/
META_STATUS MetaMfsGetByteAndTimeStartEnd (META_FILE_DIR    directoryHandle,
	XI64            *pShrecTimeStart,
	XI64            *pShrecTimeEnd,
	XI64            *pBytesStart,
	XI64            *pBytesEnd)
{

#ifdef LEGACY_MIGRATION
	META_DEBUG_DEFINE_FUNC("MetaMfsGetByteAndTimeStartEnd");

	META_STATUS		metaStatus;
	META_STATUS		tempMetaStatus;

	XI64			packetSize64;
	META_TIME       startTime;
	META_TIME       endTime;
	META_PACKET_NUM	startPacket;
	META_PACKET_NUM	endPacket;
	META_URL		dest_url;
	META_CONTEXT	playConHandle;
	unsigned int	packetSize;

#ifndef META_NON_DEBUG
	META_HEX64		hex64Buffer;
	META_HEX64		hex64Buffer2;
	META_HEX64		hex64Buffer3;
	META_HEX64		hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	metaStatus = META_SUCCESS;
	playConHandle = META_NULL_HANDLE;


	META_PRINT_DEBUG_1(
		"MetaMfsGetByteAndTimeStartEnd: dir=%s",
		(char *)directoryHandle);

	strcpy(dest_url, "localhost");

	metaStatus = MetaSupOpenPlayback(
		NULL,
		directoryHandle,
		dest_url,
		NULL,
		NULL,
		META_ACTION_TYPE_GENERAL,
		NULL,
		NULL,
		&playConHandle);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1(
			"MetaMfsGetByteAndTimeStartEnd: MetaSupOpenPlayback"
			" failed (metaStatus=%s).",
			MetaUtlStatusToString(metaStatus));
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupGetTransportPacketSize(playConHandle, &packetSize);

		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1(
				"MetaMfsGetByteAndTimeStartEnd: MetaSupGetTransportPacketSize"
				" failed (metaStatus=%s).",
				MetaUtlStatusToString(metaStatus));
		}
		else
		{
			XI64SetLong(&packetSize64, 0, (XULONG)packetSize);
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupConvertTime (
			playConHandle,
			(int)META_ORIGIN_RECORD_BEGIN,
			Zero64,
			&startTime,
			&startPacket);

		if (   (metaStatus != META_SUCCESS)
			&& (metaStatus != META_WARN_BEFORE_BEGIN)
			&& (metaStatus != META_WARN_AFTER_END)
			)
		{
			META_PRINT_ERROR_1(
				"MetaMfsGetByteAndTimeStartEnd: MetaSupConvertTime"
				" failed (metaStatus=%s).",
				MetaUtlStatusToString(metaStatus));
		}
		else
		{
			metaStatus = META_SUCCESS;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSupConvertTime(playConHandle,
			(int)META_ORIGIN_END,
			Zero64,
			&endTime,
			&endPacket);

		if (   (metaStatus != META_SUCCESS)
			&& (metaStatus != META_WARN_BEFORE_BEGIN)
			&& (metaStatus != META_WARN_AFTER_END)
			)
		{
			META_PRINT_ERROR_1(
				"MetaMfsGetByteAndTimeStartEnd: MetaSupConvertTime"
				" failed (metaStatus=%s).",
				MetaUtlStatusToString(metaStatus));
		}
		else
		{
			metaStatus = META_SUCCESS;
		}
	}
	if (playConHandle != META_NULL_HANDLE)
	{
		tempMetaStatus = MetaSupClosePlayback(playConHandle);
		if(tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaMfsGetByteAndTimeStartEnd: MetaSupClosePlayback"
				" failed (tempMetaStatus=%s).",
				MetaUtlStatusToString(tempMetaStatus));
			metaStatus = tempMetaStatus;
		}
	}

	if (metaStatus == META_SUCCESS)

	{
		/* the variables packetNum and packetSize64 were initialized */
		/*lint -save -e645 –e644*/
		if(pBytesStart != NULL)
		{
			XI64Mul(pBytesStart, &startPacket, &packetSize64);
		}
		if(pBytesEnd != NULL)
		{
			XI64Mul(pBytesEnd,   &endPacket,   &packetSize64);
		}
		if(pShrecTimeStart != NULL)
		{
			*pShrecTimeStart = startTime;
		}
		if(pShrecTimeEnd != NULL)
		{
			*pShrecTimeEnd = endTime;
		}

		/*lint +e645 –e644 */

		META_PRINT_DEBUG_5(
			"MetaMfsGetByteAndTimeStartEnd dir (%s): Start time=%s, End Time=%s,"
			" Start Byte=%s, End Byte=%s",
			(char *)directoryHandle,
			MetaUtlXi64ToHex(*pShrecTimeStart, hex64Buffer),
			MetaUtlXi64ToHex(*pShrecTimeEnd,   hex64Buffer2),
			MetaUtlXi64ToHex(*pBytesStart,   hex64Buffer3),
			MetaUtlXi64ToHex(*pBytesEnd,     hex64Buffer4));
	}

	return (metaStatus);

#else
	return META_FAILURE;
#endif

}

/*lint +e818 */

/*===========================================================================*/
META_STATUS	MetaMfsDeleteMDIPFiles (META_FILE_DIR directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaMfsDeleteMDIPFiles");

	META_STATUS    metaStatus;

	metaStatus = META_SUCCESS;

	metaStatus = MetaSupDeleteFiles(directoryHandle);

	if(metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_1(
			"MetaMfsDeleteMDIPFiles(dir=%s):MDI files deleted successfully",
			(char *)directoryHandle);
	}
	else
	{
		META_PRINT_ERROR_2(
			"MetaMfsDeleteMDIPFiles(dir=%s): failed to delete MDI files"
			" status =%d",
			(char *)directoryHandle,
			metaStatus);
	}

	return(metaStatus);
}

/******************************************************************************\
\Local functions
\******************************************************************************/
/*---------------------------------------------------------------------------*/
static META_STATUS getUtcByShrecTime(META_FILE_DIR			directoryHandle,
	xint64_t				shrecTime,
	SYSTEMTIME_TIMEDATE    *pUtcTime)
{
	META_DEBUG_DEFINE_FUNC("getUtcByShrecTime");

	META_STATUS             metaStatus;
	META_STATUS             tempMetaStatus;
	META_TIME				timeOffset;
	XUCHAR                  utcTimeData[8];
	XULONG                  dataLength;
	META_TIME               assignTime;
	META_TIME               absTimeOffset;
	XI64					temp64;
	XLONG					tmpHigh;
	XULONG                  msSecDiff;
	int32_t					seconds;
	META_URL				dest_url;
	META_CONTEXT			playConHandle;
	META_PACKET_NUM			pktNum;
	META_TIME				endTime;
	XBOOL					bNewPlayOpened;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64              hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	playConHandle = META_NULL_HANDLE;

	/* We don't need the function's return value, so we ignore it */
	/*lint -save -e534 */
	xint64_t_to_XI64(&shrecTime, &timeOffset);
	/*lint +e534 */

	META_PRINT_DEBUG_2(
		"dir=%s, shrec time=%s.",
		(char *)directoryHandle,
		MetaUtlXi64ToHex(timeOffset, hex64Buffer));

	strcpy(dest_url, "localhost");

	metaStatus = MetaSupGetPlaybackByDirByTimeOrBytes(
		directoryHandle,
		dest_url,
		timeOffset,
		Invalid64,
		&playConHandle,
		&bNewPlayOpened);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
			"MetaSupGetPlaybackByDirByTimeOrBytes failed (metaStatus=%d).",
			metaStatus);
	}

	/* check if the parameter shrecTime is past the end of the shrec */
	MetaUtlSetInvalidUI64(&pktNum);
	/* the variable playConHandle has been initialized */
	/*lint -save -e644 */
	tempMetaStatus = MetaIndexGetTime(playConHandle, pktNum, &endTime);
	/*lint +e644 */

	if (   (tempMetaStatus != META_SUCCESS)
		&& (tempMetaStatus != META_WARN_BEFORE_BEGIN)
		&& (tempMetaStatus != META_WARN_AFTER_END)
		)
	{
		metaStatus = tempMetaStatus;
	}
	else
	{
		/* compare endTime with timeOffset(which is really shrecTime)*/
		if (XI64GR(&timeOffset, &endTime))
		{
			/*
			ShrecTime is past the end of the shrec, so give back
			utc time of end of shrec and warning META_WARN_AFTER_END
			*/
			metaStatus = META_WARN_AFTER_END;
			XI64Set(&timeOffset, &endTime);
		}
	}

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_WARN_AFTER_END)
		)
	{
		dataLength = sizeof(utcTimeData);
		tempMetaStatus = MetaSrvGetUtcTimeByTime(playConHandle,
			(int)META_ORIGIN_RECORD_BEGIN,
			timeOffset,
			utcTimeData,
			&dataLength,
			&absTimeOffset,
			&assignTime);
		if (   (tempMetaStatus != META_SUCCESS)
			&& (tempMetaStatus != META_WARN_BEFORE_BEGIN)
			&& (tempMetaStatus != META_WARN_AFTER_END)
			)
		{
			metaStatus = tempMetaStatus;
		}
	}

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_WARN_AFTER_END)
		)
	{
		META_PRINT_DEBUG_2(
			"MetaSrvGetUtcTimeByTime returned abs time off=%s for req offset=%s",
			MetaUtlXi64ToHex(absTimeOffset, hex64Buffer),
			MetaUtlXi64ToHex(timeOffset, hex64Buffer2));

		/* the variables utcTimeData and dataLength have been initialized */
		/*lint -save -e645 -e644*/
		tempMetaStatus = MetaDarConvertMsbUtcToNum (utcTimeData, (unsigned int)dataLength, pUtcTime);
		/*lint +e645 +e644 */
		if (   (tempMetaStatus != META_SUCCESS)
			&& (tempMetaStatus != META_WARN_BEFORE_BEGIN)
			&& (tempMetaStatus != META_WARN_AFTER_END)
			)
		{
			metaStatus = tempMetaStatus;
		}
	}
	else
	{
		META_PRINT_FATAL_1(
			"MetaSrvGetUtcTimeByTime failed (metaStatus=%d) ",
			metaStatus);
	}

	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_WARN_AFTER_END)
		)
	{
		META_PRINT_DEBUG_3(
			"offset=%s, relevant assign utc time=%d assigned at time =%s",
			MetaUtlXi64ToHex(timeOffset, hex64Buffer),
			*pUtcTime,
			MetaUtlXi64ToHex(assignTime, hex64Buffer2));

		/*
		there is a problem with the conversion in meta_sup, for the moment
		don't use the abs time which come back from there.
		*/
		/* the variables assignTimeOffset and assignTime have been initialized */
		/*lint -save -e645 */
		XI64Sub(&temp64, &absTimeOffset, &assignTime);
		/*lint +e645 */

		XI64GetLong(&temp64, &tmpHigh, &msSecDiff);

		seconds = (int32_t)((int32_t)msSecDiff / 1000);

		META_PRINT_DEBUG_2(
			"number of seconds to add to the original utc time (%d) is %d",
			*pUtcTime,
			seconds);

		*pUtcTime += (SYSTEMTIME_TIMEDATE)seconds;

		META_PRINT_DEBUG_1(
			"utc time returned = %d",
			*pUtcTime);
	}
	else
	{
		META_PRINT_FATAL_1(
			"MetaDarConvertMsbUtcToNum failed (metaStatus=%d) ",
			metaStatus);
	}

	if (playConHandle != META_NULL_HANDLE)
	{
		tempMetaStatus = MetaSupReleasePlayback(playConHandle, bNewPlayOpened);
		if(tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaSupReleasePlayback failed (tempMetaStatus=%d).",
				tempMetaStatus);
			metaStatus = tempMetaStatus;
		}
	}

	return(metaStatus);
}

/*---------------------------------------------------------------------------*/
static META_STATUS getShrecTimeByUtc(	META_FILE_DIR			directoryHandle,
										SYSTEMTIME_TIMEDATE		utcTime,
										xint64_t			   *pShrecTime)
{
	META_DEBUG_DEFINE_FUNC("getShrecTimeByUtc");

	META_STATUS				metaStatus;
	META_STATUS				tempMetaStatus;
	XUCHAR                  timeData[sizeof(SYSTEMTIME_TIMEDATE)];
	XULONG                  timeDataLength;
	META_TIME				assignTimeOffset;
	META_URL				dest_url;
	META_CONTEXT			playConHandle;
	XBOOL				bNewPlayOpened;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_DEBUG_2(
		"dir=%s, utc=%d.",
		(char *)directoryHandle,
		utcTime);

	timeDataLength = sizeof(SYSTEMTIME_TIMEDATE);

	strcpy(dest_url, "localhost");

	playConHandle = META_NULL_HANDLE;

	metaStatus = MetaSupGetPlaybackByDirByTimeOrBytes(
		directoryHandle,
		dest_url,
		Invalid64,
		Invalid64,
		&playConHandle,
		&bNewPlayOpened);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
			"MetaSupGetPlaybackByDirByTimeOrBytes failed (metaStatus=%d).",
			metaStatus);
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaDarConvertNumUtcToMsb (utcTime, timeData);
	}

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
			"MetaDarConvertNumUtcToMsb failed (metaStatus=%d).",
			metaStatus);
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSrvGetTimeByUtc (playConHandle,
			(void *)timeData,
			timeDataLength,
			&assignTimeOffset);

		if (   (metaStatus != META_SUCCESS)
			&& (metaStatus != META_WARN_BEFORE_BEGIN)
			&& (metaStatus != META_WARN_AFTER_END)
			&& (metaStatus != META_WARN_IN_APPEND_GAP)
			)
		{
			META_PRINT_FATAL_1(
				"MetaSrvGetTimeByUtcTime failed (metaStatus=%d).",
				metaStatus);
		}
	}
	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_WARN_AFTER_END)
		|| (metaStatus == META_WARN_IN_APPEND_GAP)
		)
	{
		/* the variable assignTimeOffset has been initialized */
		/* We don't need the function's return value, so we ignore it */
		/*lint -save -e645 -e534 */
		XI64_to_xint64_t(&assignTimeOffset, pShrecTime);
		/*lint +e645 +e534 */
	}

	if (playConHandle != META_NULL_HANDLE)
	{
		tempMetaStatus = MetaSupReleasePlayback(playConHandle, bNewPlayOpened);
		if(tempMetaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaSupReleasePlayback failed (tempMetaStatus=%d).",
				tempMetaStatus);
			metaStatus = tempMetaStatus;
		}
	}
	if (   (metaStatus == META_SUCCESS)
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_WARN_AFTER_END)
		|| (metaStatus == META_WARN_IN_APPEND_GAP)
		)
	{
		META_PRINT_DEBUG_4(
			"(dir=%s): utc=%d converted to"
			" shrec time=%s, status=%u ",
			(char *)directoryHandle,
			utcTime,
			MetaUtlXi64ToHex(assignTimeOffset, hex64Buffer),
			metaStatus);
	}

	return(metaStatus);
}
/*---------------------------------------------------------------------------*/
static void fnCloseMfsLowSessionNotify (XULONG session_handle)
{
	META_DEBUG_DEFINE_FUNC("fnCloseMfsLowSessionNotify");

	SYSTEM_STATUS			mfsLowStatus;

	mfsLowStatus = MFS_LOW_MGMT_CloseSession(
		(MFS_LOW_SESSION_HANDLE)session_handle,
		MFS_LOW_CLIENT_ID_MDI);

	if(mfsLowStatus != MSM_MFS_STATUS_OK)
	{
		META_PRINT_ERROR_2(
			"fnCloseMfsLowSessionNotify(MFS_LOW_SESSION_HANDLE=0x%lx): "
			"MFS_LOW_MGMT_CloseSession returned with status %d",
			session_handle,
			mfsLowStatus);
	}
}

/*---------------------------------------------------------------------------*/
/*
The variable NAME isn’t declare as constant because this function has
a prototype that may not be changed
*/
/*lint -save -e818 */
static META_STATUS compareUtcData(void	   *pDataBuffer1,
	XULONG	dataLen1,
	void	   *pDataBuffer2,
	XULONG    dataLen2,
	int	   *pResult)
{
	META_DEBUG_DEFINE_FUNC("compareUtcData");

	META_STATUS				metaStatus;
	SYSTEMTIME_TIMEDATE     utc1;
	SYSTEMTIME_TIMEDATE     utc2;
	int32_t					result;

	/* convert from msb to int and then compare it */
	metaStatus = MetaDarConvertMsbUtcToNum ((XUCHAR*)pDataBuffer1,
		(unsigned int)dataLen1,
		&utc1);
	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaDarConvertMsbUtcToNum ((XUCHAR*)pDataBuffer2,
			(unsigned int)dataLen2,
			&utc2);

		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"compareUtcData: MetaDarConvertMsbUtcToNum for"
				" buffer2 failed (metaStatus=%d).",
				metaStatus);
		}
	}
	else
	{
		META_PRINT_FATAL_1(
			"compareUtcData: MetaDarConvertMsbUtcToNum for buffer1"
			" failed (metaStatus=%d).",
			metaStatus);
	}

	if(metaStatus == META_SUCCESS)
	{
		/* the variable utc2 has been initialized */
		/*lint -save -e644 */
		result = (int32_t)utc1 - (int32_t)utc2;
		/*lint +e644 */

		*pResult = (int)result;

		META_PRINT_DEBUG_1( "compareUtcData: result = %d!",
			*pResult);
	}
	else
	{
		META_PRINT_FATAL_0( "compareUtcData failed!");
	}


	return(metaStatus);
}
/*lint +e818 */

/*---------------------------------------------------------------------------*/
static META_STATUS getMasterDesc (META_CONTEXT			   masterConHandle,
	META_MFS_MASTER_DESC   **ppMasterContext)
{
	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	Get the Master Context's Offset, returning failure if the Handle is not in the
	array.
	*/

	status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	if (status == META_SUCCESS)
	{
		*ppMasterContext = &(MetaMfsMasterDesc[contextOff]);
	}
	else
	{
		*ppMasterContext = NULL;
	}

	return(status);
}

/*---------------------------------------------------------------------------*/
static META_STATUS getPlayDesc (
	META_CONTEXT		   playConHandle,
	META_MFS_PLAY_DESC   **ppPlayContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff);

	if (metaStatus == META_SUCCESS)
	{
		*ppPlayContext = &(MetaMfsPlayDesc[contextOff]);
	}
	else
	{
		*ppPlayContext = NULL;
	}

	return (metaStatus);
}


