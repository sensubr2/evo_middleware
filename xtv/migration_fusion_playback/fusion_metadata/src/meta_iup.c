/******************************************************************************
 *
 * meta_iup.c -- Meta Manager MPEG2 I-Frame detection for DRM source file
 *
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *
 ******************************************************************************/


/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_iup.c"
#endif

#include <stddef.h>
#include <string.h>
#include "rasp_hil.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_stb.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_rsp.h"
#include "meta_sup.h"
#include "meta_iup.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_IUP_FILE_ID, "META_IUP");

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

/******************** TYPE DEFINITIONS ****************************************/

/*
  Frame type
*/

typedef struct _FRAME_TYPE
{
	META_PACKET_NUM		start;			/* Starting packet of the frame*/
	unsigned long		size;			/* Size of frame in packets */
	META_TIME			IFrameTime;			/* The time of the frame */
	META_PTS			pts;			/* The PTS of the frame */
} FRAME_TYPE;


 /*
  Define the different STATE for the I-Frame detection
 */

typedef enum _DETECTION_STATE
{
	DETECTION_STATE_IDLE,
	DETECTION_STATE_WAITING_FOR_SEQUENCE_START,
	DETECTION_STATE_WAITING_FOR_I_PIC,
	DETECTION_STATE_WAITING_FOR_SECOND_PIC,
	DETECTION_STATE_WAITING_FOR_THIRD_PIC
} DETECTION_STATE;

#ifndef META_NON_DEBUG
static char *DETECTION_STATE_STR[] =
{
	"IDLE",
	"WAITING_FOR_SEQ_START",
	"WAITING_FOR_I_PIC",
	"WAITING_FOR_SECOND_PIC",
	"WAITING_FOR_THIRD_PIC"
};
#endif


/*
  Define the different EVENTS for the I-Frame detection
 */


typedef enum _DETECTION_EVENT
{
	DETECTION_EVENT_STOP_NOTIFY,
	DETECTION_EVENT_START_NOTIFY,
	DETECTION_EVENT_SEQUENCE_START,
	DETECTION_EVENT_I_PIC_START,
	DETECTION_EVENT_P_PIC_START,
	DETECTION_EVENT_B_PIC_START,
	DETECTION_EVENT_PTS
} DETECTION_EVENT;


#ifndef META_NON_DEBUG
static char *DETECTION_EVENT_STR[] =
{
	"STOP_NOTIFY_EVENT",
	"START_NOTIFY_EVENT",
	"SEQUENCE_START_ARRIVED_EVENT",
	"I_PIC_START_ARRIVED_EVENT",
	"P_PIC_START_ARRIVED_EVENT",
	"B_PIC_START_ARRIVED_EVENT",
	"PTS_ARRIVED_EVENT"
};
#endif

/*
   Entire detection context
 */


typedef struct _DETECTION_CONTEXT
{
	META_CONTEXT				contextHandle;			/* Metadata context */
	XCONNECTION					connectionHandle;		/* Xconnection */
	RASP_HIGH_CONTEXT           raspHighConHandle;      /* Rasp High Context Handle */
	META_PID					videoPid;				/* PID to filter for SEQ, PIC, and PTS events */
	DETECTION_STATE				detectionState;			/* Step in the detection state machine*/
	FRAME_TYPE					Iframe;					/* The I-Frame detected*/
	XBOOL						isFirstRecorded;		/* first i frame was specially debugged */
	META_PTS					maxUnreportedPts;		/* The PTS value of the largest unreported PTS event (i.e not saved yet in MDI) in the current GOP	*/
	META_PTS					lastSavedPts;			/* The PTS value of the last PTS event saved in MDI */
	XI64						lastPtsValue;			/* The PTS value of the last PTS event received from RASP */
	META_PACKET_NUM				lastPtsPacket;			/* The packet number of the last PTS event received from RASP */
	META_TIME					lastPtsTime;			/* The time of the last PTS event received from RASP */
	XBOOL						bStreamTypeMpeg2;		/* if the stream type is mpeg2 or not */
} DETECTION_CONTEXT;


/******************** LOCAL FUNCTION PROTOTYPES *******************************/


static META_STATUS openRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url);

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity);

static META_STATUS freeRecordNotify	(META_CONTEXT		masterConHandle);

static META_STATUS closeRecordNotify	(META_CONTEXT		masterConHandle);

static int raspPayloadQueueNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_PAYLOAD_QUEUE_EVENT   *pMetaRaspPayloadEvent);

static int lastUnreportedPtsNotify (META_CONTEXT		contextHandle,
									META_PTS			*pLastUnreportedPts);

static void detectFSM (DETECTION_CONTEXT         *pContext,
					  DETECTION_EVENT            detectedEvent,
                      const META_RASP_PAYLOAD_QUEUE_EVENT     *pMetaRaspPayloadEvent);

static void setState (DETECTION_CONTEXT   *pContext,
							 DETECTION_STATE      state);

static void savePtsInIFrameIfNoPtsYet(DETECTION_CONTEXT   *pContext,
						const META_RASP_PAYLOAD_QUEUE_EVENT     *pMetaRaspPayloadEvent);

static void initIFrame (DETECTION_CONTEXT   *pContext,
						META_PACKET_NUM		sequenceStartPkt,
						META_TIME			sequenceStartTime);

static void updateIFrameSize (DETECTION_CONTEXT   *pContext,
								 META_PACKET_NUM		  picEventPktNum);

static void resetPtsFieldsOfContext(DETECTION_CONTEXT   *pContext);

static void resetIframeFieldsOfContext(DETECTION_CONTEXT   *pContext);

static XULONG  computeSize(META_PACKET_NUM  firstPacket,
						   META_PACKET_NUM  secondPacket);

static META_STATUS recordIFrame (DETECTION_CONTEXT  *pContext,
                                  FRAME_TYPE          IFrame);

static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext);

static void savePtsInContext	(
					DETECTION_CONTEXT 						*pContext,
                    const META_RASP_PAYLOAD_QUEUE_EVENT     *pMetaRaspPayloadEvent);


/******************** MODULE-LEVEL DATA ***************************************/
static DETECTION_CONTEXT		*DetectContext;
static XULONG					*PMaxContexts;


static META_REC_STATE_NOTIFY_FUNCS	recNotifyFuncs	= {
														openRecordNotify,
														prepareRecordNotify,
														NULL,
														NULL,
														freeRecordNotify,
														closeRecordNotify,
														XFALSE /* Do not wait for callback */
													   };

static XBOOL	bPtsIndexingSupported 	= XFALSE;

static XBOOL	bIframeIndexingSupported 	= XFALSE;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaIFrameUPCInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaIFrameUPCInit");

	META_STATUS					status;

	META_PRINT_DEBUG_0( "started...");
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(DETECTION_STATE_STR);
	UNUSED_ARGUMENT(DETECTION_EVENT_STR);
#endif

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);

	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for DetectionContext.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(DETECTION_CONTEXT)));

	META_PRINT_DEBUG_2(	"sizeof(DETECTION_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(DETECTION_CONTEXT), (*PMaxContexts * sizeof(DETECTION_CONTEXT)));

	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	/*
	  Register for notification of record start and stop, and for notification
	  of RASP events.
	 */

	META_PRINT_DEBUG_0( "calling MetaRegAppRecordNotify...");
	if ((status = MetaRegAppRecordNotify(&recNotifyFuncs)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaRegAppRecordNotify returned status %d", status);
		return(status);
	}

	META_PRINT_DEBUG_0( "calling MetaRaspRegPayloadQueueEventNotify...");
	if ((status = MetaRaspRegPayloadQueueEventNotify(raspPayloadQueueNotify)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaRaspRegPayloadQueueEventNotify returned status %d", status);
		return(status);
	}

	META_PRINT_DEBUG_0( "calling MetaRaspRegLastUnreportedPtsNotify...");
	if ((status = MetaRaspRegLastUnreportedPtsNotify(lastUnreportedPtsNotify)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaRaspRegLastUnreportedPtsNotify returned status %d", status);
		return(status);
	}

META_EXIT_POINT:
	return(status);
}

/*===========================================================================*/
META_STATUS MetaIFrameUPCSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaIFrameUPCSecondInit");

	META_STATUS					status;
	DETECTION_CONTEXT			*pContext;
	unsigned int				i;

	/*	  Allocate and initialize the DetectContext.	 */
	status = META_MEM_ALLOC((*PMaxContexts * sizeof(DETECTION_CONTEXT)), META_NULL_HANDLE, (void **) &DetectContext);

	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	for (i=0U; i < *PMaxContexts; i++)
	{
		pContext = &DetectContext[i];

		pContext->contextHandle 	= META_NULL_HANDLE;
		pContext->detectionState 	= DETECTION_STATE_IDLE;
		pContext->raspHighConHandle = (XULONG)RASP_NULL_HANDLE;
		pContext->videoPid 			= META_INVALID_PID;
		pContext->isFirstRecorded	= XFALSE;
		resetIframeFieldsOfContext(pContext);
		resetPtsFieldsOfContext(pContext);
		MetaUtlSetInvalidUI64(&pContext->lastSavedPts);
		MetaUtlSetInvalidUI64(&pContext->maxUnreportedPts);
	}

META_EXIT_POINT:
	return (status);
}


/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * openRecordNotify -- Opens an I-Frame detection recording session
 *
 * This function is called when the metadata starts a recording and needs
 * I-Frame detection indecies
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording or playback
 *		connectionHandle	X-Connection for the Record/Play
 *		src_url				source of data
 *
 * OUTPUTS
 *		none
 *
 *		returns	META_SUCCESS
 *
 ******************************************************************************/

static META_STATUS openRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url)
{
	META_DEBUG_DEFINE_FUNC("openRecordNotify");

	DETECTION_CONTEXT		   *pContext;
	META_STATUS					metaStatus;
	MASTER_CONTEXT_INFO			masterConInfo;
	static XBOOL				firstTime = XTRUE;

	META_PRINT_DEBUG_0( "started...");

	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "failed MetaUtlGetMasterContextInfo on context 0x%lx", masterConHandle);
	}

	/* get context */
	if (	(metaStatus == META_SUCCESS)
		 && (META_IS_I_FRAME_DETECTION_USED_IN_REC(masterConInfo.actionType))
	   )
	{
		metaStatus = getContextByMeta(masterConHandle, &pContext);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "failed getContextByMeta on context 0x%lx", masterConHandle);
		}
		else	/* initiallize context */
		{
			pContext->contextHandle		= masterConHandle;
			pContext->connectionHandle	= connectionHandle;
			pContext->detectionState 	= DETECTION_STATE_IDLE;
			pContext->raspHighConHandle = (XULONG)RASP_NULL_HANDLE;
			pContext->videoPid 			= META_INVALID_PID;
			pContext->isFirstRecorded	= XFALSE;
			pContext->bStreamTypeMpeg2  = XFALSE;
			resetIframeFieldsOfContext(pContext);
			resetPtsFieldsOfContext(pContext);
		}
	}

	/*
		Check here if Iframe indexing for MPTEG and if
		PTS indexing is supported (ideally it
		should be done during init, but the rasp is only
		queried when moving to PVR, so do it here).

		Note that all rasps have the same capabilities
		so this information is not specific per record,
		but we have no better place to get this info...
	*/
	if (firstTime == XTRUE)
	{
		metaStatus = MetaRspIsPtsIndexingSupported(&bPtsIndexingSupported);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_WARN_0("Failed call to MetaRspIsPtsIndexingSupported. "
								"Assuming it is not supported!");
			bPtsIndexingSupported = XFALSE;
		}
		else
		{
			metaStatus = MetaRspIsIframeIndexingSupported(&bIframeIndexingSupported);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_WARN_0("Failed call to MetaRspIsIframeIndexingSupported. "
									"Assuming it is supported!");
				bIframeIndexingSupported = XTRUE;
			}
			firstTime = XFALSE;
		}
	}


	return(metaStatus);
}


 /******************************************************************************
 *
 * prepareRecordNotify --
 *
 * INPUTS
 *		masterConHandle
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity)
{
	 META_DEBUG_DEFINE_FUNC("prepareRecordNotify");

	DETECTION_CONTEXT				*pContext;
	META_STATUS						metaStatus;
	XSTATUS							raspStatus;
	META_TRANSPORT_STREAM_TYPE		tsType;
	META_ENCODING_STREAM_TYPE		encType;
	MASTER_CONTEXT_INFO				masterConInfo;

	metaStatus			= META_SUCCESS;
	tsType				= META_TRANSPORT_STREAM_UNDEF;
	encType				= META_ENCODING_STREAM_UNDEF;

	if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP)
	{
		META_PRINT_DEBUG_1( "con=0x%lx started...", masterConHandle);

		if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"failed MetaUtlGetMasterContextInfo"
				" on context 0x%lx",
				masterConHandle);
		}

		/* get context */
		if (	(metaStatus == META_SUCCESS)
			 && (META_IS_I_FRAME_DETECTION_USED_IN_REC(masterConInfo.actionType))
		   )
		{
			metaStatus = getContextByMeta(masterConHandle, &pContext);
			if(metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_1( "failed on context 0x%lx", masterConHandle);
			}

			/* Check if the stream type (encoding and transport) is appropriate */
			if (metaStatus == META_SUCCESS)
			{
				if	(	((metaStatus=MetaMwGetTransportStreamType (masterConHandle, &tsType)) != META_SUCCESS)
					 || (tsType == META_TRANSPORT_STREAM_UNDEF)
					)
				{
					META_PRINT_FATAL_0( "Transport Stream unknown!");
					if (metaStatus == META_SUCCESS)
					{
						metaStatus = META_FAILURE;
					}
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				if	(	((metaStatus=MetaMwGetEncodingStreamType (masterConHandle, &encType)) != META_SUCCESS)
					 || (encType == META_ENCODING_STREAM_UNDEF)
					)
				{
					META_PRINT_FATAL_0( "Encoding Stream unknown!");
					if (metaStatus == META_SUCCESS)
					{
						metaStatus = META_FAILURE;
					}
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_MPEG2) )
				{
					META_PRINT_DEBUG_0( "Irrelevant stream.");
					META_PRINT_WARN_1(
							"Milestone : con=0x%lx is NOT MPEG 2 ",
							masterConHandle);
					pContext->bStreamTypeMpeg2 = XFALSE;
				}
				else
				{
					META_PRINT_WARN_1(
							"Milestone : con=0x%lx is MPEG 2 ",
							masterConHandle);
					pContext->bStreamTypeMpeg2 = XTRUE;
				}
			}

			/*
			  Set SEQ, PIC, and PTS filter for video Pid
			 */
			if (   (metaStatus == META_SUCCESS)
				&& (pContext->bStreamTypeMpeg2 == XTRUE)
				&& (bIframeIndexingSupported == XTRUE)
				&& (bPtsIndexingSupported == XTRUE)
			   )
			{
				setState (pContext,DETECTION_STATE_WAITING_FOR_SEQUENCE_START);

				metaStatus = MetaMwGetPid(masterConHandle, META_VIDEO_PID, &pContext->videoPid);
				if	(metaStatus != META_SUCCESS)
				{
					META_PRINT_FATAL_1( "(con=0x%lx) MetaMwGetPid failed for video pid", masterConHandle);
				}
				else
				{
					if (pContext->videoPid == META_INVALID_PID)
					{
						META_PRINT_WARN_1("(con=0x%lx) Video PID is unknown - return SUCCESS WITHOUT configuring rasp!", masterConHandle);
					}
				}
			}

			if (   (metaStatus == META_SUCCESS)
				&& (pContext->videoPid != META_INVALID_PID)
				&& (pContext->bStreamTypeMpeg2 == XTRUE)
				&& (bIframeIndexingSupported == XTRUE)
				&& (bPtsIndexingSupported == XTRUE)
			   )
			{
				META_PRINT_DEBUG_2( "call to get a rasp handle. xCon = %lu, mdiCon = %lu .",
							  pContext->connectionHandle,
							  masterConHandle);

				if ((metaStatus = MetaRaspGetRaspHighConHandle(
										pContext->connectionHandle,
										masterConHandle,
										&pContext->raspHighConHandle)) != META_SUCCESS)
				{
					META_PRINT_FATAL_2( "MetaRaspGetRaspHighConHandle(con=0x%lx) returned status %u!",
								  masterConHandle,
								  metaStatus);
				}
			}

			if (   (metaStatus == META_SUCCESS)
				&& (pContext->videoPid != META_INVALID_PID)
				&& (pContext->bStreamTypeMpeg2 == XTRUE)
				&& (bIframeIndexingSupported == XTRUE)
				&& (bPtsIndexingSupported == XTRUE)
			   )
			{
				META_PRINT_DEBUG_3( "call to add pid filter. xCon = %lu, mdi con = %lu, rasp con = %lu.",
							  pContext->connectionHandle,
							  masterConHandle,
							  pContext->raspHighConHandle);

				raspStatus = RaspAddTpPayloadPidFilter(	pContext->connectionHandle,
														pContext->raspHighConHandle,
														pContext->videoPid,
														(XULONG)RASP_PAYLOAD_PES_EVENT_PTS,
														(	  (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START
															| (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START
															| (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START
															| (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START));
				if (raspStatus != XSTATUS_OK)
				{
					META_PRINT_FATAL_1( "RaspAddTpPayloadPidFilter for returned status = %u!",
								  raspStatus);
					metaStatus = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle, masterConHandle);

					/* overwriting the return value MetaRaspRelRaspHighConHandle  */
					metaStatus = META_FAILURE;
				}
			}

			if (   (metaStatus == META_SUCCESS)
				&& (pContext->videoPid != META_INVALID_PID)
				&& (pContext->bStreamTypeMpeg2 == XTRUE)
				&& (bIframeIndexingSupported == XTRUE)
				&& (bPtsIndexingSupported == XTRUE)
			   )
			{

				META_PRINT_DEBUG_2( "Record context %lu, video PID %lu",
							  masterConHandle,
							  pContext->videoPid);
			}
		}
	} /* if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP)*/

	return(metaStatus);
}



/******************************************************************************
 *
 * freeRecordNotify --
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording or playback
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 *		Detection context is freed
 *
 ******************************************************************************/

static META_STATUS freeRecordNotify	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("freeRecordNotify");

	DETECTION_CONTEXT				*pContext;
	META_STATUS						metaStatus;
	XSTATUS							raspStatus;
	MASTER_CONTEXT_INFO				masterConInfo;

	META_PRINT_DEBUG_1( "con=0x%lx started...", masterConHandle);

	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "failed MetaUtlGetMasterContextInfo on context 0x%lx", masterConHandle);
	}

	/*
	  Get the Context, returning failure on error.
	 */
	if (	(metaStatus == META_SUCCESS)
		 && (META_IS_I_FRAME_DETECTION_USED_IN_REC(masterConInfo.actionType))
	   )
	{
		metaStatus = getContextByMeta(masterConHandle, &pContext);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "failed on context 0x%lx", masterConHandle);
		}

		if (metaStatus == META_SUCCESS)
		{
			if(pContext->contextHandle != masterConHandle)
			{
				META_PRINT_DEBUG_1( "Not active for Context 0x%lx", masterConHandle);
				metaStatus=META_FAILURE;
			}
		}

		if (	(metaStatus == META_SUCCESS)
			 && (pContext->videoPid != META_INVALID_PID)
			 && (pContext->bStreamTypeMpeg2 == XTRUE)
			 && (bIframeIndexingSupported == XTRUE)
			 && (bPtsIndexingSupported == XTRUE)
		   )
		{
			raspStatus = RaspRemoveTpPayloadPidFilter(	pContext->connectionHandle,
														pContext->raspHighConHandle,
														pContext->videoPid,
														(XULONG)RASP_PAYLOAD_PES_EVENT_PTS,
														(	  (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START
															| (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START
															| (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START
															| (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START));
			if (raspStatus != XSTATUS_OK)
			{
				META_PRINT_FATAL_2( "RaspRemoveTpPayloadPidFilter for pid 0x%lx returned status = %u!",
							  pContext->videoPid,
							  raspStatus);
				metaStatus=META_FAILURE;
			}
		}

		/* do the following even if the previous call to RaspRemovePidFilter failed */
		if (	(pContext->videoPid != META_INVALID_PID)
			 &&	(bIframeIndexingSupported == XTRUE)
			 && (bPtsIndexingSupported == XTRUE)
			 && (pContext->bStreamTypeMpeg2 == XTRUE)
		   )
		{
			META_PRINT_DEBUG_3( "call to release the rasp handle. xCon = %lu, mdiCon = %lu, raspCon = %lu .",
						  pContext->connectionHandle,
						  pContext->contextHandle,
						  pContext->raspHighConHandle);

			if ((metaStatus = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle, masterConHandle)) != META_SUCCESS)
			{
				META_PRINT_FATAL_2( "MetaRaspRelRaspHighConHandle(con=0x%lx) returned status %u!",
							  masterConHandle,
							  metaStatus);
			}
			pContext->raspHighConHandle = (XULONG)RASP_NULL_HANDLE;
		}

		/* do the following even if the previous calls to RaspRemovePidFilter and MetaRaspRelRaspHighConHandle failed */
		if (	(bIframeIndexingSupported == XTRUE)
			 && (bPtsIndexingSupported == XTRUE)
			 && (pContext->bStreamTypeMpeg2 == XTRUE)
		   )
		{
			detectFSM(pContext,DETECTION_EVENT_STOP_NOTIFY,NULL );

			pContext->detectionState	= DETECTION_STATE_IDLE;
			pContext->videoPid			= META_INVALID_PID;
			pContext->isFirstRecorded	= XFALSE;
			resetIframeFieldsOfContext(pContext);
			resetPtsFieldsOfContext(pContext);

			META_PRINT_DEBUG_1( "Stopped record on context 0x%lx", masterConHandle);
		}
	}


	return(metaStatus);
}
 /******************************************************************************
 *
 * closeRecordNotify --
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording or playback
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 *		Detection context is freed
 *
 ******************************************************************************/

static META_STATUS closeRecordNotify	(META_CONTEXT		masterConHandle)
{
	 META_DEBUG_DEFINE_FUNC("closeRecordNotify");

	DETECTION_CONTEXT		*pContext;
	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_PRINT_DEBUG_0( "started...");

	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "failed MetaUtlGetMasterContextInfo on context 0x%lx", masterConHandle);
	}

	/*
	  Get the Context, returning failure on error.
	 */
	if (	(metaStatus == META_SUCCESS)
		 && (META_IS_I_FRAME_DETECTION_USED_IN_REC(masterConInfo.actionType))
	   )
	{
		metaStatus = getContextByMeta(masterConHandle, &pContext);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "failed on context 0x%lx", masterConHandle);
		}

		if (metaStatus == META_SUCCESS)
		{
			if(pContext->contextHandle != masterConHandle)
			{
				META_PRINT_DEBUG_1( "Not active for Context 0x%lx", masterConHandle);
				metaStatus = META_FAILURE;
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			META_PRINT_DEBUG_1( "resetting context 0x%lx", masterConHandle);

			pContext->contextHandle = META_NULL_HANDLE;
		}

	}
	return(metaStatus);
}

/******************************************************************************
 *
 * raspPayloadQueueNotify -- Registered notification function called by meta_rsp.c
 *
 * This function is called by meta_rsp.c module when a rasp notification arrives
 * and activates the detection processes .
 *
 * INPUTS
 *		contextHandle	The Metadata Context handle
 *		pMetaRaspPayloadEvent	The rasp event descriptor
 *
 * OUTPUTS
 *		return		1 if we are performing I-Frame detection
 *					0 if we aren't (time based)
 *
 ******************************************************************************/
static int raspPayloadQueueNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_PAYLOAD_QUEUE_EVENT   *pMetaRaspPayloadEvent)
{

	META_DEBUG_DEFINE_FUNC("raspPayloadQueueNotify");

	DETECTION_CONTEXT			*pContext;
	XULONG						sequenceStartEvent;
	XULONG						iPicStartEvent;
	XULONG						pPicStartEvent;
	XULONG						bPicStartEvent;
	XULONG						ptsEvent;
	XULONG						firstRecordedPktEvent;
	int							status;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
#endif

	META_PRINT_TRACE_7( "(con=0x%lx): pesEventDescriptor=0x%lx, esEventDescriptor=0x%lx, "
					"pid=0x%lx, pkt=%s, pts=%s, time=%s",
					contextHandle,
					pMetaRaspPayloadEvent->pesEventDescriptor,
					pMetaRaspPayloadEvent->esEventDescriptor,
				  	pMetaRaspPayloadEvent->pid,
					MetaUtlXi64ToHex(pMetaRaspPayloadEvent->packetNumber, hex64Buffer),
					MetaUtlXi64ToHex(pMetaRaspPayloadEvent->pts, hex64Buffer2),
					MetaUtlXi64ToHex(pMetaRaspPayloadEvent->eventTime, hex64Buffer3));

	status = 1;
	sequenceStartEvent 	= 0U;
	iPicStartEvent 		= 0U;
	pPicStartEvent 		= 0U;
	bPicStartEvent 		= 0U;
	ptsEvent 			= 0U;
	firstRecordedPktEvent = 0U;

	/*
	 Get the detection context using the Metadata context
	 */
	if (getContextByMeta(contextHandle, &pContext ) != META_SUCCESS)
	{
		META_PRINT_ERROR_0("getContextByMeta(contextHandle, &pContext ) != META_SUCCESS");
	}
	else if (pContext->contextHandle != contextHandle)
	{
		if (pContext->contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_ERROR_2(
						"pContext->contextHandle=0x%lx != contextHandle=0x%lx",
						pContext->contextHandle,
						contextHandle);
		}
	}
	else if (pContext->raspHighConHandle == (XULONG)RASP_NULL_HANDLE)
	{
		if (pContext->bStreamTypeMpeg2 == XTRUE)
		{
			META_PRINT_ERROR_0("pContext->raspHighConHandle == RASP_NULL_HANDLE");
		}
	}
	else
	{
		/*Check whether this is an event for us */
		if (pMetaRaspPayloadEvent->pid != pContext->videoPid)
		{
			META_PRINT_DEBUG_2(
						"pMetaRaspPayloadEvent->pid=0x%lx != pContext->videoPid=0x%lx",
						pMetaRaspPayloadEvent->pid,
						pContext->videoPid);

			sequenceStartEvent 	= 0U;
			iPicStartEvent 		= 0U;
			pPicStartEvent 		= 0U;
			bPicStartEvent 		= 0U;
			ptsEvent 			= 0U;
		}
		else
		{
			sequenceStartEvent = (pMetaRaspPayloadEvent->esEventDescriptor & (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START);
			iPicStartEvent = (pMetaRaspPayloadEvent->esEventDescriptor & (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START);
			pPicStartEvent = (pMetaRaspPayloadEvent->esEventDescriptor & (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START);
			bPicStartEvent = (pMetaRaspPayloadEvent->esEventDescriptor & (XULONG)MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START);
			ptsEvent = (pMetaRaspPayloadEvent->pesEventDescriptor & (XULONG)RASP_PAYLOAD_PES_EVENT_PTS);
		}

		/* Since this is a PID independent event it may arrive on any pid */
		firstRecordedPktEvent = (pMetaRaspPayloadEvent->pesEventDescriptor & (XULONG)COMMON_FIRST_RECORDED_PACKET);

 		/*
 			If PTS comes in the same packet as the I-pic, send the PTS to the state
 			machine first as the state machine assumes that the PTS comes before
 			the Pic event it relates to.
 		*/
		if(ptsEvent != 0U)
		{
			detectFSM (pContext,DETECTION_EVENT_PTS,pMetaRaspPayloadEvent);
			if (	XI64GR(&pMetaRaspPayloadEvent->pts, &pContext->maxUnreportedPts)
				||	MetaUtlTestInvalidUI64(&pContext->maxUnreportedPts)
				)
			{
				pContext->maxUnreportedPts = pMetaRaspPayloadEvent->pts;
			}
		}

		if(sequenceStartEvent != 0U)
		{
			detectFSM (pContext,DETECTION_EVENT_SEQUENCE_START,pMetaRaspPayloadEvent);
		}

		if(iPicStartEvent != 0U)
		{
			detectFSM (pContext,DETECTION_EVENT_I_PIC_START,pMetaRaspPayloadEvent);
		}

		if(pPicStartEvent != 0U)
		{
			detectFSM (pContext,DETECTION_EVENT_P_PIC_START,pMetaRaspPayloadEvent);
		}

		if(bPicStartEvent != 0U)
		{
			detectFSM (pContext,DETECTION_EVENT_B_PIC_START,pMetaRaspPayloadEvent);
		}

		/*	if firstRecordedPktEvent != 0U it will return 1
			so NO index entry will be saved by meta_rsp.
			If the first I frame recorded by meta_iup is
			not at packet = 0, meta_iup will save a time base entry at
			packet = 0 before saving the first I-frame
		*/

		META_PRINT_TRACE_7(
					"con=0x%lx, sequenceStartEvent=0x%lx, iPicStartEvent=0x%lx, pPicStartEvent=0x%lx, "
					"bPicStartEvent=0x%lx, ptsEvent=0x%lx, firstRecordedPktEvent=0x%lx ",
					contextHandle,
					sequenceStartEvent,
					iPicStartEvent,
					pPicStartEvent,
					bPicStartEvent,
					ptsEvent,
					firstRecordedPktEvent);

		if(		(sequenceStartEvent == 0U)
			&& 	(iPicStartEvent == 0U)
			&& 	(pPicStartEvent == 0U)
			&& 	(bPicStartEvent == 0U)
			&& 	(ptsEvent == 0U)
            && 	(firstRecordedPktEvent == 0U)
		  )
		{
			META_PRINT_WARN_3("con=0x%lx, Got unexpected event pesEventDescriptor=0x%lx esEventDescriptor=0x%lx",
							contextHandle,
							pMetaRaspPayloadEvent->pesEventDescriptor,
							pMetaRaspPayloadEvent->esEventDescriptor);
			status = 0;
		}

	}

	return (status);
}

/******************************************************************************
*
* lastUnreportedPtsNotify -- Registered notification function called by meta_rsp.c
*
* This function is called by meta_rsp.c module before saving last time & packet
*
* INPUTS
*		contextHandle	The Metadata Context handle
*
* OUTPUTS
*		pLastUnreportedPts	The last pts
*		return		1 if we have a valid last pts, 0 if not
*
******************************************************************************/
static int lastUnreportedPtsNotify (META_CONTEXT		contextHandle,
									META_PTS			*pLastUnreportedPts)
{
	META_DEBUG_DEFINE_FUNC("lastUnreportedPtsNotify");

	DETECTION_CONTEXT		   *pContext;
	int							status;

	status = 0;

	/*
	Get the detection context using the Metadata context
	*/
	if (getContextByMeta(contextHandle, &pContext ) != META_SUCCESS)
	{
		META_PRINT_ERROR_0("getContextByMeta(contextHandle, &pContext ) != META_SUCCESS");
	}
	else if(pContext->contextHandle != contextHandle)
	{
		if(pContext->contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_ERROR_2(
				"pContext->contextHandle=0x%lx != contextHandle=0x%lx",
				pContext->contextHandle,
				contextHandle);
		}
	}
	else if(pContext->raspHighConHandle == RASP_NULL_HANDLE)
	{
		if	(	(pContext->bStreamTypeMpeg2 == XTRUE)
			&&	(bIframeIndexingSupported == XTRUE)
			&&  (bPtsIndexingSupported == XTRUE)
			)
		{
			META_PRINT_ERROR_0("pContext->raspHighConHandle == RASP_NULL_HANDLE");
		}
	}
	else
	{
		if(		(!MetaUtlTestInvalidUI64(&pContext->maxUnreportedPts))
			&&	(!MetaUtlTestInvalidUI64(&pContext->lastSavedPts))
			&&	(XI64GR(&pContext->maxUnreportedPts, &pContext->lastSavedPts))
			)
		{
			*pLastUnreportedPts = pContext->maxUnreportedPts;
			status = 1;
		}
		else
		{
			MetaUtlSetInvalidUI64(pLastUnreportedPts);
		}
	}

	return(status);
}

/******************************************************************************
 *
 * detectFSM -- detect an I-Frame
 *
 * This function is in charge of the I-Frame detection procedure .
 * This is the implementation of the state machine .
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		pMetaRaspPayloadEvent  -> the event descriptor
 *		detectecEvent      the event that was detected
 *
 * OUTPUTS
 *		returns			1  if we are performing I-Frame detection,
 *						0  if we aren't (time based)
 *
 * If there are changes to make in the state machine,please check out
 * the following functions :
 *     - startNotify
 *     - MetaIFrameAVCInit
 *
 *
 ******************************************************************************/
static void detectFSM (DETECTION_CONTEXT         *pContext,
					  DETECTION_EVENT            detectedEvent,
                      const META_RASP_PAYLOAD_QUEUE_EVENT     *pMetaRaspPayloadEvent)
{
	META_DEBUG_DEFINE_FUNC("detectFSM");

	/*	For internal usage as a return status from recordIframe.
		Will be used for printing in case of an error	*/
	META_STATUS		metaStatus;

	META_PRINT_TRACE_3  ("(con=0x%lx): state = %s, detected event = %s.",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_EVENT_STR[detectedEvent]);

	metaStatus = META_SUCCESS;
	switch (pContext->detectionState)
	{
		case DETECTION_STATE_WAITING_FOR_SEQUENCE_START:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					setState(pContext,DETECTION_STATE_IDLE);
					break;
				}
				case DETECTION_EVENT_SEQUENCE_START:
				{
					initIFrame(pContext, pMetaRaspPayloadEvent->packetNumber, pMetaRaspPayloadEvent->eventTime);

					setState(pContext,DETECTION_STATE_WAITING_FOR_I_PIC);

					break;
				}
				case DETECTION_EVENT_I_PIC_START:
				{
					/*
						Got I-pic without sequence header,
						ignore this event and print to log
					*/
					META_PRINT_WARN_1( "con=0x%lx: Got I-Pic without SequenceStart, not recording it.",
									pContext->contextHandle);

					/*
						If there is a PTS in the context, it is that of the I-pic that
						we are not recording, so clear the PTS
					*/
					resetPtsFieldsOfContext(pContext);

					break;
				}
				case DETECTION_EVENT_P_PIC_START:
				case DETECTION_EVENT_B_PIC_START:
				{
					/* Ignore this event */
					/*
						If there is a PTS in the context, it is that of the B/P-pic that
						we are not recording, so clear the PTS
					*/
					resetPtsFieldsOfContext(pContext);

					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						PTS of i-frame can come before the sequence header
						or between the sequence header and the I-Pic.  This case
						here may be when it comes between the sequence header and
						the I-pic (or it might be the PTS of a B/P-Pic).  Save it in the
						context since only later we will know if it was the PTS of
						the I-frame.
					*/
					savePtsInContext(pContext, pMetaRaspPayloadEvent);
					break;
				}
				default:
				{
					META_PRINT_WARN_2( "detectFSM : state = %s, unexpected event %d.",
					 DETECTION_STATE_STR[pContext->detectionState],
					 detectedEvent);

					break;
				}
			}
			break;
		}
		case DETECTION_STATE_WAITING_FOR_I_PIC:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					setState(pContext,DETECTION_STATE_IDLE);
					break;
				}
				case DETECTION_EVENT_SEQUENCE_START:
				{
					/*
						Got a SequenceStart immediately after SequenceStart,
						Print WARN to log and ignore this SequenceStart
						(since we are not sure which is the correct one, so keep
						it is better to have extra information than be missing
						information
					*/
					META_PRINT_WARN_1( "con=0x%lx: Got SequenceStart immediately after SequenceStart; "
										" ingoring the second SequenceStart" ,
									pContext->contextHandle);
					break;
				}
				case DETECTION_EVENT_I_PIC_START:
				{
					setState(pContext,DETECTION_STATE_WAITING_FOR_SECOND_PIC);
					break;
				}
				case DETECTION_EVENT_P_PIC_START:
				case DETECTION_EVENT_B_PIC_START:
				{
					/*
						Got P-pic or B-Pic immediately after sequence header,
						but we expect I-pic immediate after sequence header
						Print WARN to log
						Note that according to mpeg spec it is legal to have P-Pic
						right after sequence header (but not B-Pic), but we don't
						expect such streams
					*/
					META_PRINT_WARN_2( "con=0x%lx: Got %s-Pic immediately after SequenceStart "
										" waiting for new SequenceStart" ,
									pContext->contextHandle,
									(detectedEvent==DETECTION_EVENT_P_PIC_START)?"P":"B");

					/* Get rid of the packet/time of the previous SequenceStart */
					resetIframeFieldsOfContext(pContext);

					/* Get rid of PTS?? RONNI - TBD - NO - pts in context can be for next seq header */

					setState(pContext,DETECTION_STATE_WAITING_FOR_SEQUENCE_START);
					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						PTS of I-frame can come before the sequence header
						or between the sequence header and the I-Pic.  This case
						here is when it comes between the sequence header and
						the I-pic.
					*/
					savePtsInIFrameIfNoPtsYet(pContext, pMetaRaspPayloadEvent);
					break;
				}
				default:
				{
					META_PRINT_WARN_2( "state = %s, unexpected event %d.",
					 DETECTION_STATE_STR[pContext->detectionState],
					 detectedEvent);

					break;
				}
			}
			break;
		}
		case DETECTION_STATE_WAITING_FOR_SECOND_PIC:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					setState(pContext,DETECTION_STATE_IDLE);
					break;
				}
				case DETECTION_EVENT_SEQUENCE_START:
				{
					/*
						If we got here, that means that there is
						one I-frame followed by another I-frame.
						This means the previous I-pic was really an
						I-frame, and it ends at the packet of this
						SequenceStart.  So calculate its length
						and then record it.
					*/
					updateIFrameSize(pContext, pMetaRaspPayloadEvent->packetNumber);

					metaStatus = recordIFrame(pContext,pContext->Iframe);

					/*
						Start detection for the new I-frame.
					*/
					initIFrame(pContext, pMetaRaspPayloadEvent->packetNumber, pMetaRaspPayloadEvent->eventTime);

					setState(pContext,DETECTION_STATE_WAITING_FOR_I_PIC);
					break;
				}
				case DETECTION_EVENT_I_PIC_START:
				case DETECTION_EVENT_P_PIC_START:
				{
					/*
						This means that the first I-pic we got was an I-field
						so we must wait for the next pic to know the length
					*/
					setState(pContext,DETECTION_STATE_WAITING_FOR_THIRD_PIC);
					/*
						If we have PTS information saved in context, delete
						it as it was the PTS for this I/P and is not needed
					*/
					resetPtsFieldsOfContext(pContext);
					break;
				}
				case DETECTION_EVENT_B_PIC_START:
				{
					/*
						This means that the first I-pic we got was an I-frame
						and now that we have the next pic, we can calculate the
						length and record the I-frame.
					*/
					updateIFrameSize(pContext, pMetaRaspPayloadEvent->packetNumber);

					metaStatus = recordIFrame(pContext,pContext->Iframe);

					resetPtsFieldsOfContext(pContext);
					/*
						Start waiting for the next I-frame.
					*/
					setState(pContext,DETECTION_STATE_WAITING_FOR_SEQUENCE_START);
					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						If a PTS arrives here, it can be the PTS of the following field,
						or if there are two consecutive I-frames, it could be the PTS
						of the next iframe.  In the latter case, we will need it so
						save it now in context for possible future use.
					*/
					savePtsInContext(pContext, pMetaRaspPayloadEvent);
					break;
				}
				default:
				{
					META_PRINT_WARN_2( "state = %s, unexpected event %d.",
					 DETECTION_STATE_STR[pContext->detectionState],
					 detectedEvent);

					break;
				}
			}
			break;
		}
		case DETECTION_STATE_WAITING_FOR_THIRD_PIC:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					setState(pContext,DETECTION_STATE_IDLE);
					break;
				}
				case DETECTION_EVENT_SEQUENCE_START:
				{
					/*
						This indicates that the I-frame we are
						detecting has finished.  So calculate its length
						and then record it.
					*/
					updateIFrameSize(pContext, pMetaRaspPayloadEvent->packetNumber);

					metaStatus = recordIFrame(pContext,pContext->Iframe);

					/*
						Start detection for the new I-frame.
					*/
					initIFrame(pContext, pMetaRaspPayloadEvent->packetNumber, pMetaRaspPayloadEvent->eventTime);

					setState(pContext,DETECTION_STATE_WAITING_FOR_I_PIC);
					break;
				}
				case DETECTION_EVENT_I_PIC_START:
				case DETECTION_EVENT_P_PIC_START:
				case DETECTION_EVENT_B_PIC_START:
				{
					/*
						The third Pic event has arrived, indicating that the
 						I-frame we are detecting has finished.  So calculate
  						its length and then record it.
					*/
					updateIFrameSize(pContext, pMetaRaspPayloadEvent->packetNumber);

					metaStatus = recordIFrame(pContext,pContext->Iframe);

					resetPtsFieldsOfContext(pContext);
					/*
						If this was an I-Pic, we don't expect an I-pic
						without a sequence header, so send a warning
						to log
					*/
					if (detectedEvent == DETECTION_EVENT_I_PIC_START)
					{
						META_PRINT_WARN_1( "con=0x%lx: Got I-Pic without SequenceStart, not recording it.",
									pContext->contextHandle);
					}

					/*
						Start waiting for the next I-frame.
					*/
					setState(pContext,DETECTION_STATE_WAITING_FOR_SEQUENCE_START);

					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						If we got a PTS here, it is the PTS of
						the next Pic, so we will need to save this if the next
						event is a Sequence Start,  so save it until we know
						what is next
					*/
					savePtsInContext(pContext, pMetaRaspPayloadEvent);
					break;
				}
				default:
				{
					META_PRINT_WARN_2( "state = %s, unexpected event %d.",
					 DETECTION_STATE_STR[pContext->detectionState],
					 detectedEvent);

					break;
				}
			}
			break;
		}
		default:
			break;
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_3("con=0x%lx: recordIFrame failed at state = %s, detected event = %s.",
						  pContext->contextHandle,
						  DETECTION_STATE_STR[pContext->detectionState],
						  DETECTION_EVENT_STR[detectedEvent]);
	}
}

/******************************************************************************
 *
 * setState-- set the State for the context
 *
 * This function receives the detection context and the new state and have to set
 * the new state in the context.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		state           -> the new state
 *
 ******************************************************************************/
static void setState (DETECTION_CONTEXT   *pContext,
							 DETECTION_STATE      state)

{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("setState");
#endif

	META_PRINT_TRACE_3  ("con=0x%lx: The FSM passed from %s to %s",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_STATE_STR[state]);

	pContext->detectionState = state ;
}

/******************************************************************************
 *
 * savePtsInIFrameIfNoPtsYet-- saves PTS in the I-Frame
 *
 * This function receives the detection context of the I-Frame
 * and have to set it.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *
 *
 ******************************************************************************/
static void savePtsInIFrameIfNoPtsYet(
							DETECTION_CONTEXT						*pContext,
							const META_RASP_PAYLOAD_QUEUE_EVENT	  *pMetaRaspPayloadEvent)
{
	META_DEBUG_DEFINE_FUNC("savePtsInIFrameIfNoPtsYet");

	/*
		The PTS of the I-frame can come before the Sequence Header or between
		the Sequence Header and the I-Pic.
		We expect to get here when it is between the sequence header and the I-pic,
		in which case we expect that there is not PTS yet in the frame.
		So if there is already a PTS, it means there was one before the Sequence Header
		and one after the sequence header, an error in the stream  (keep the one from before
		the sequence header)
	*/

	if (MetaUtlTestInvalidUI64(&pContext->Iframe.pts))
	{
		pContext->Iframe.pts = pMetaRaspPayloadEvent->pts;
	}
	else
	{
		META_PRINT_WARN_1  ("con=0x%lx: IFrame already has PTS value saved!! Not saving",
					  pContext->contextHandle);
	}

	resetPtsFieldsOfContext(pContext);
}

/******************************************************************************
 *
 * initIFrame-- initializes the parameters  of the I-Frame
 *
 * This function receives the detection context of the I-Frame
 * and have to set it.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *
 *
 ******************************************************************************/
static void initIFrame (DETECTION_CONTEXT   *pContext,
						META_PACKET_NUM		sequenceStartPkt,
						META_TIME			sequenceStartTime)
{
	/*
		The PTS of the I-frame can come before the Sequence Header or between
		the Sequence Header and the I-Pic.
		The start packet of the I-frame should be recorded as the earlier of the
		packet of the Sequence Header and the packet of the PTS relating to this
		I-pic.

		This is called upon sequenceStart, at which point we may or may not
		have the relevant PTS.  If lastPtsPacket is invalid, we won't have the
		relevant PTS yet (and it will be updated later).
	*/

	if (MetaUtlTestInvalidUI64(&pContext->lastPtsPacket))
	{
		pContext->Iframe.start 	= sequenceStartPkt;
		pContext->Iframe.IFrameTime= sequenceStartTime;
	}
	else
	{
		if (XI64GR(&sequenceStartPkt, &pContext->lastPtsPacket))
		{
			pContext->Iframe.start 	= pContext->lastPtsPacket;
			pContext->Iframe.IFrameTime 	= pContext->lastPtsTime;
		}
		else
		{
			pContext->Iframe.start 	= sequenceStartPkt;
			pContext->Iframe.IFrameTime 	= sequenceStartTime;
		}
		pContext->Iframe.pts = pContext->lastPtsValue;
	}

	resetPtsFieldsOfContext(pContext);

}


/******************************************************************************
 *
 * updateIFrameSize-- updates the size parameter of the I-Frame
 *					Since we don't know if the I-pic is a frame or field, we take worst case
 *					and assume it is a field and thus calculate the length based on the
 *					third Pic event (where the I-pic event was the first), or the Second
 *					Pic event if the second was a B-pic (since an I frame cannot have a
 *					B field
 *
 * This function receives the detection context of the I-Frame
 * and has to set its size.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *
 *
 ******************************************************************************/
static void updateIFrameSize (DETECTION_CONTEXT   *pContext,
								 META_PACKET_NUM		  picEventPktNum)
{
	unsigned long	size;
	/*
		The size is known only once the 3rd pic event (or 2nd if 2nd is B) arrives.
		The pic event may be preceded by a PTS, which is part of it.  If there
		was a PTS before that pic event, then the PTS is also part of the
		pic event and thus shouldn't be included in the size of the previous
		iframe
	*/

	if (MetaUtlTestInvalidUI64(&pContext->lastPtsPacket))
	{
		/*
			There is no PTS, compute size based on new Pic Event
		*/
		size = computeSize(pContext->Iframe.start, picEventPktNum);
	}
	else
	{
		/*
			There is a PTS, compute size based on PTS pkt
		*/
		size = computeSize(pContext->Iframe.start, pContext->lastPtsPacket);
	}

	pContext->Iframe.size = size;
}

/******************************************************************************
 *
 * resetPtsFieldsOfContext-- reset the fields used to detect i-frame.
 *								This is called after the fields have been stored in the
 *								iframe to initialize them for the next i-frame.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *
 ******************************************************************************/
static void resetPtsFieldsOfContext(DETECTION_CONTEXT   *pContext)
{
	MetaUtlSetInvalidUI64(&pContext->lastPtsPacket);
	MetaUtlSetInvalidUI64(&pContext->lastPtsTime);
	MetaUtlSetInvalidUI64(&pContext->lastPtsValue);
}


/******************************************************************************
 *
 * resetIframeFieldsOfContext-- reset the fields of the i-frame in the context.
 *								This is called after the i-frame has been recorded
 *								to initialize them for the next i-frame.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *
 ******************************************************************************/
static void resetIframeFieldsOfContext(DETECTION_CONTEXT   *pContext)
{
	MetaUtlSetInvalidUI64(&pContext->Iframe.start);
	MetaUtlSetInvalidUI64(&pContext->Iframe.pts);
	MetaUtlSetInvalidUI64(&pContext->Iframe.IFrameTime);
	pContext->Iframe.size = 0U;
}

/******************************************************************************
 *
 * computeSize--compute the size of the Frame
 *
 *
 * INPUTS
 *		firstPacket		the first packet number
 *		secondPacket    the second packet number
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static XULONG  computeSize(META_PACKET_NUM  firstPacket,
						   META_PACKET_NUM  secondPacket)
{
	XI64	frameSize;
	long	empty;
	XULONG  size;

	XI64Sub(&frameSize,&secondPacket, &firstPacket);
	XI64GetLong(&frameSize, &empty, &size);

	return(size);
}

/******************************************************************************
 *
 * recordIFrame -- record an I-Frame
 *
 * This function receives reports of I-Frames and decides whether to write them
 * to the index file or not.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		IFrame          -> the IFrame descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS recordIFrame (DETECTION_CONTEXT  *pContext,
                                  FRAME_TYPE          IFrame)
{
	META_DEBUG_DEFINE_FUNC("recordIFrame");

	META_STATUS             status = META_SUCCESS;
	META_PACKET_NUM         zeroPacket;
    META_TIME               zeroTime;
	XBOOL					bFirstEntryWasRecorded;
	META_ENTRY_TYPE			entryType;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer3);
#endif
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	META_PRINT_TRACE_3  ("recordIFrame(con=0x%lx): time=%s, pkt=%s.",
					  pContext->contextHandle,
					  MetaUtlXi64ToHex(IFrame.IFrameTime,hex64Buffer),
					  MetaUtlXi64ToHex(IFrame.start,hex64Buffer2));

	/* Check if this is the first Iframe being recorded
        if indeed this is the first entry, we need to check
        it's packet number. For time-based activities (jumping to a position)
        we need to have an index entry at packet number zero.
        If this entry's packet is greater then zero, we will
        manually add a META_ENTRY_TYPE_TIME entry at time zero
        and packet zero
      */
	if ( pContext->isFirstRecorded == XFALSE )
	{
		 /* check if the request to index packet number is different then zero */
		 if ( !(XI64Equal0(&IFrame.start)) )
		 {
			/*	Check whether there is an entry already at packet zero.
			It could be that meta_rsp already saved an entry,
			in case the first recorded packet arrived at PID FFFF
			and this module didn't handle the event.
			If there is no entry at packet zero - record one.	*/

			bFirstEntryWasRecorded = XFALSE;
			status = MetaIndexWasFirstEntryRecordedAfterStart(
								 pContext->contextHandle,
								 &bFirstEntryWasRecorded);

			if (status != META_SUCCESS)
			{
				META_PRINT_ERROR_1( "(con=0x%lx): MetaIndexWasFirstEntryRecordedAfterStart failed.",
					pContext->contextHandle);
			}
			else if (bFirstEntryWasRecorded == XFALSE)
			{
				 /* create zero time and packet, and index first time entry */
				 XI64SetLong(&zeroTime, 0, 0U);
				 XI64SetLong(&zeroPacket, 0, 0U);

				 status = MetaIndexRecordEntry (pContext->contextHandle,
											 zeroTime,
											 zeroPacket,
											 (XULONG)META_ENTRY_TYPE_TIME,
											 0U,
											 Invalid64);
				if (status != META_SUCCESS)
				{
					META_PRINT_ERROR_1( "con=0x%lx: failed to record the first event.",
								  pContext->contextHandle);
				}
			}
			else
			{
				META_PRINT_DEBUG_1( "(con=0x%lx): bFirstEntryWasRecorded is XTRUE, "
									"not saving time base entry at packet zero",
									pContext->contextHandle);
			}
		 } /* first entry packet is different then zero */

		 /* flag that first entry was recorded */
		 pContext->isFirstRecorded = XTRUE;
	} /* handle first index entry */


	/*
		If we get here and the iframe has no PTS then there is a
		bug in the i-frame detection state machine or a bug in
		the stream (that no PTS was sent) or a bug in the rasp
		(that it didn't notify us about the PTS)
	*/
	if (MetaUtlTestInvalidUI64(&IFrame.pts))
	{
		META_PRINT_WARN_3( "con=0x%lx: recording iframe time=%s pkt=%s without PTS!!",
					   pContext->contextHandle,
						MetaUtlXi64ToHex(IFrame.IFrameTime,hex64Buffer),
						MetaUtlXi64ToHex(IFrame.start,hex64Buffer2));

		entryType = (unsigned int)META_ENTRY_TYPE_IFRAME | (unsigned int)META_ENTRY_TYPE_APOINT;

	}
	else
	{
		entryType = (unsigned int)META_ENTRY_TYPE_IFRAME | (unsigned int)META_ENTRY_TYPE_APOINT | (unsigned int)META_ENTRY_TYPE_PTS;
	}

	META_PRINT_TRACE_6("con=0x%lx: recording iframe time=%s pkt=%s size=%d pts=%s entryType=0x%lx",
				   pContext->contextHandle,
					MetaUtlXi64ToHex(IFrame.IFrameTime,hex64Buffer),
					MetaUtlXi64ToHex(IFrame.start,hex64Buffer2),
					IFrame.size,
					MetaUtlXi64ToHex(IFrame.pts,hex64Buffer3),
					entryType);

	status = MetaIndexRecordEntry (pContext->contextHandle,
									   IFrame.IFrameTime,
									   IFrame.start,
									   entryType,
									   IFrame.size,
									   IFrame.pts);

	MetaUtlSetInvalidUI64(&pContext->maxUnreportedPts);
	pContext->lastSavedPts = IFrame.pts;
	resetIframeFieldsOfContext(pContext);

	return(status);
}

/******************************************************************************
 *
 * getContextByMeta -- get Metadata's Detection Context
 *
 * This function returns a pointer to a Context Descriptor, using a Metadata
 * Context Handle to find it in the Descriptor Array.  If it isn't found, an
 * error status is returned.
 *
 * INPUTS
 *		contextHandle		the Metadata Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppContext			-> Context Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(contextHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	*ppContext = &DetectContext[contextOff];
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * savePtsInContext -- saves the PTS information in the context
 *
 *
 * INPUTS
 *		pContext					the Metadata Context Handle
 *		pMetaRaspPayloadEvent		the payload queue event with the PTS
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *
 ******************************************************************************/
static void savePtsInContext	(
					 DETECTION_CONTEXT 						*pContext,
					 const META_RASP_PAYLOAD_QUEUE_EVENT     *pMetaRaspPayloadEvent)
{
	pContext->lastPtsPacket = pMetaRaspPayloadEvent->packetNumber;
	pContext->lastPtsTime = pMetaRaspPayloadEvent->eventTime;
	pContext->lastPtsValue = pMetaRaspPayloadEvent->pts;
}


/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaIFrameUPCStat	(META_CONTEXT		contextHandle,
								 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaIFrameUPCStat");

	DETECTION_CONTEXT		   *pContext;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_STATUS					status;


	/*	get master context info -
		to extract the action type for this context */
	status = MetaUtlGetMasterContextInfo(
										contextHandle,
										XTRUE,
										&masterConInfo);

	if(status == META_SUCCESS)
	{
		/* if progressive download - should not print status */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(META_SUCCESS);
		}
	}

	/*
	  Get the Context, returning failure on error.
	 */
	if ( getContextByMeta(contextHandle, &pContext) != META_SUCCESS )
	{
		META_PRINT_FATAL_1( "failed on context 0x%lx", contextHandle);
		return(META_FAILURE);
	}

	if(pContext->contextHandle != contextHandle)
	{
		return(META_SUCCESS);
	}

	return(META_SUCCESS);
}
#endif

