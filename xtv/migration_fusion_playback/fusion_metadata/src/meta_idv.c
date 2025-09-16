/******************************************************************************
 *
 * meta_idv.c -- Meta Manager A3 (AVC encoding) I-Frame detection source file
 *
 * This file contains the source code that implements the Meta Manager's I-Frame
 * detection facility for A3 (AVC encoding) streams.
 *
 * The detection is based on RASP events : when the RASP will send PUSI event
 * and RAI or ESPI event we'll know that's an I-Frame. With a third PUSI event
 * we'll know its size.
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 $Date:14-02-05$
 *					 $Revision: 1 $
 *
 ******************************************************************************/


/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_idv.c"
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
#include "meta_idv.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_IDV_FILE_ID, "META_IDV");

/*
  Defines the delay in miliseconds that if it exceeded without detection of PUSI Packet, RAI packet,
  or ESPI packet we should fall back to time-based Index File generation.
*/

#define I_FRAME_DETECTION_DELAY	3000



/******************** TYPE DEFINITIONS ****************************************/

/*
  Frame type
*/

typedef struct _FRAME_TYPE
{
	META_PACKET_NUM		start;			/* Starting packet of the frame*/
	unsigned long		size;			/* Size of frame in packets */
	META_TIME			time;			/* The time of the frame */
	META_PTS			pts;			/* The PTS of the frame */
} FRAME_TYPE;


 /*
  Define the different STATE for the I-Frame detection
 */

typedef enum _DETECTION_STATE
{
	DETECTION_STATE_IDLE,
	DETECTION_STATE_WAITING_FOR_FIRST_PUSI,
	DETECTION_STATE_WAITING_FOR_RAI,
	DETECTION_STATE_WAITING_FOR_SECOND_PUSI,
	DETECTION_STATE_WAITING_FOR_THIRD_PUSI,
	DETECTION_STATE_TIME_BASED_INDEXING
} DETECTION_STATE;

#ifndef META_NON_DEBUG
static char *DETECTION_STATE_STR[] =
{
	"IDLE",
	"WAITING_FOR_FIRST_PUSI",
	"WAITING_FOR_RAI",
	"WAITING_FOR_SECOND_PUSI",
	"WAITING_FOR_THIRD_PUSI",
	"TIME_BASED_INDEXING"
};
#endif


/*
  Define the different EVENTS for the I-Frame detection
 */


typedef enum _DETECTION_EVENT
{
	DETECTION_EVENT_STOP_NOTIFY,
	DETECTION_EVENT_START_NOTIFY,
	DETECTION_EVENT_PUSI,
	DETECTION_EVENT_RAI,
	DETECTION_EVENT_PTS,
	DETECTION_EVENT_OTHER
} DETECTION_EVENT;


#ifdef META_FULL_MODULE_DEBUG
static char *DETECTION_EVENT_STR[] =
{
	"STOP_NOTIFY_EVENT",
	"START_NOTIFY_EVENT",
	"PUSI_ARRIVED_EVENT",
	"RAI_ARRIVED_EVENT",
	"PTS_ARRIVED_EVENT",
	"OTHER_EVENT"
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
	META_PID					videoPid;				/* PID to filter for PUSI, RAI and ESPI events */
	META_TIME					firstPusiTime;			/* The time of the last PUSI packet */
	META_PACKET_NUM				firstPusiPacket;		/* The packet number of the last PUSI packet*/
	META_PACKET_NUM				secondPusiPacket;		/* The packet number of the second pusi in the state machine*/
	META_TIME					secondPusiTime;			/* The time of the second pusi in the state machine*/
	META_TIME					lastEventTime;			/* The time of the last PUSI, RAI or ESPI event*/
	DETECTION_STATE				detectionState;			/* Step in the detection state machine*/
	FRAME_TYPE					Iframe;					/* The I-Frame detected*/
    unsigned int				IFrameType;				/* Precises if it's an I-Frame or an RAP*/
	XBOOL						isFirstRecorded;		/* first i frame was specially debugged */
	XBOOL						bStreamTypeMpeg4;		/* if the stream type is mpeg4 or not */
	META_PTS					maxUnreportedPts;		/* The PTS value of the largest unreported PTS event (i.e not saved yet in MDI) in the current GOP	*/
	META_PTS					lastSavedPts;			/* The PTS value of the last PTS event saved in MDI */
} DETECTION_CONTEXT;


/******************** LOCAL FUNCTION PROTOTYPES *******************************/


static META_STATUS openRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url);

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity);


static META_STATUS freeRecordNotify	(META_CONTEXT				masterConHandle);

static META_STATUS closeRecordNotify	(META_CONTEXT				masterConHandle);


static int raspNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_EVENT   *pMetaRaspEvent);

#ifdef META_BUILD_ES_PES_INDEXING
static int raspPayloadQueueNotify (META_CONTEXT 			contextHandle,
						const META_RASP_PAYLOAD_QUEUE_EVENT   *pMetaRaspPayloadEvent);
#endif
static int lastUnreportedPtsNotify (META_CONTEXT		contextHandle,
									META_PTS			*pLastUnreportedPts);

static void setState (DETECTION_CONTEXT   *pContext,
					  DETECTION_STATE      state);


static void savePtsInIFrame(DETECTION_CONTEXT	*pContext,
							META_PTS			pts);

static void initIFrame (DETECTION_CONTEXT   *pContext,
						unsigned long        size);


static void setLastEventTime (DETECTION_CONTEXT   *pContext,
							  META_TIME            packetTime);



static void setSecondPusi (DETECTION_CONTEXT   *pContext,
						   META_TIME            packetTime,
						   META_PACKET_NUM      packetNumber);



static void savePusi (DETECTION_CONTEXT   *pContext,
					  META_TIME            packetTime,
					  META_PACKET_NUM      packetNum);


static void resetIframeFieldsOfContext(DETECTION_CONTEXT   *pContext);


static XULONG  computeSize(META_PACKET_NUM  firstPacket,
						   META_PACKET_NUM  secondPacket);


static int checkTimeDiff(DETECTION_CONTEXT   *pContext,
					     META_TIME            packetTime);


static int handleOtherEvent(DETECTION_CONTEXT             *pContext,
									META_TIME		eventTime);


static void setIFrameType (DETECTION_CONTEXT   *pContext,
						   unsigned int	       type);



static META_STATUS recordIFrame (DETECTION_CONTEXT  *pContext,
                                 FRAME_TYPE          IFrame);



static int detectFSM (DETECTION_CONTEXT      *pContext,
					  DETECTION_EVENT            detectedEvent,
                      META_PACKET_NUM     		eventPkt,
                      META_TIME					eventTime,
                      META_PTS					eventPts);


static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext);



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
static XBOOL	bTickEventSupported 	= XFALSE;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaIFrameAVCInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaIFrameAVCInit");

	META_STATUS					status;
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(DETECTION_STATE_STR);
#endif

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);

	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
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

	META_PRINT_DEBUG_0( "calling MetaRaspRegEventNotify...");
	if ((status = MetaRaspRegEventNotify(raspNotify)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaRaspRegEventNotify returned status %d", status);
		return(status);
	}
#ifdef META_BUILD_ES_PES_INDEXING
	META_PRINT_DEBUG_0( "calling MetaRaspRegPayloadQueueEventNotify...");
	if ((status = MetaRaspRegPayloadQueueEventNotify(raspPayloadQueueNotify)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaRaspRegPayloadQueueEventNotify returned status %d", status);
		return(status);
	}
#endif

	META_PRINT_DEBUG_0( "calling MetaRaspRegLastUnreportedPtsNotify...");
	if ((status = MetaRaspRegLastUnreportedPtsNotify(lastUnreportedPtsNotify)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaRaspRegLastUnreportedPtsNotify returned status %d", status);
		return(status);
	}

	/*
		Cannot check here if PTS indexing is supported since
		rasp capabilities are only gotten when going to PVR
		state, and this Init function is called before that.
	*/

META_EXIT_POINT:
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaIFrameAVCSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaIFrameAVCSecondInit");

	META_STATUS 				status;
	DETECTION_CONTEXT			*pContext;
	unsigned int				i;

	/*	  Allocate and initialize the DetectContext.	 */
	status = META_MEM_ALLOC((*PMaxContexts * sizeof(DETECTION_CONTEXT)), META_NULL_HANDLE, (void **) &DetectContext);

	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	for (i=0U; i < *PMaxContexts; i++)
	{
		pContext = &DetectContext[i];

		pContext->contextHandle = META_NULL_HANDLE;
		pContext->detectionState = DETECTION_STATE_IDLE;
		pContext->raspHighConHandle = RASP_NULL_HANDLE;
		resetIframeFieldsOfContext(pContext);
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

		/* initiallize context */
		if (metaStatus == META_SUCCESS)
		{
			pContext->contextHandle		= masterConHandle;
			pContext->connectionHandle	= connectionHandle;
			pContext->raspHighConHandle = (XULONG)RASP_NULL_HANDLE;

			MetaUtlSetInvalidUI64(&pContext->firstPusiTime);
			MetaUtlSetInvalidUI64(&pContext->firstPusiPacket);
			MetaUtlSetInvalidUI64(&pContext->secondPusiPacket);
			MetaUtlSetInvalidUI64(&pContext->secondPusiTime);

			pContext->isFirstRecorded = XFALSE;

			pContext->bStreamTypeMpeg4 = XFALSE;

			XI64SetLong(&pContext->lastEventTime, 0 ,0);
		}
	}

	/*
		Check here if Tick events are supported and if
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
			META_PRINT_WARN_3(	"xCon=0x%lx, con=0x%lx, rasp con=0x%lx. Failed call to MetaRspIsPtsIndexingSupported. "
								"Assuming it is not supported!",
								pContext->contextHandle,
								pContext->connectionHandle,
								pContext->raspHighConHandle);
			bPtsIndexingSupported = XFALSE;
		}
		else
		{
			metaStatus = MetaRspIsTickEventSupported(&bTickEventSupported);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_WARN_3(	"xCon=0x%lx, con=0x%lx, rasp con=0x%lx. Failed call to MetaRspIsTickEventSupported. "
									"Assuming it is supported!",
									pContext->contextHandle,
									pContext->connectionHandle,
									pContext->raspHighConHandle);
				bTickEventSupported = XTRUE;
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
				if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_AVC) )
				{
					META_PRINT_DEBUG_0( "Irrelevant stream.");
					META_PRINT_WARN_1("Milestone : con=0x%lx is NOT MPEG 4 ",	masterConHandle);
					pContext->bStreamTypeMpeg4 = XFALSE;
				}
				else
				{
					META_PRINT_WARN_1("Milestone : con=0x%lx is MPEG 4 ",	masterConHandle);
					pContext->bStreamTypeMpeg4 = XTRUE;
				}
			}

			/*
			  Set PUSI and RAI filter for video Pid
			 */
			if (   (metaStatus == META_SUCCESS)
				&& (pContext->bStreamTypeMpeg4 == XTRUE)
			   )
			{
				setState (pContext,DETECTION_STATE_WAITING_FOR_FIRST_PUSI);

				metaStatus = MetaMwGetPid(masterConHandle, META_VIDEO_PID, &pContext->videoPid);
				if	(metaStatus != META_SUCCESS)
				{
					META_PRINT_FATAL_1( "(con=0x%lx) MetaMwGetPid failed for video pid", masterConHandle);
				}
				else if (pContext->videoPid == META_INVALID_PID)
				{
					META_PRINT_WARN_1("(con=0x%lx) Video PID is unknown - return SUCCESS WITHOUT configuring rasp!", masterConHandle);
				}
			}

			if (   (metaStatus == META_SUCCESS)
				&& (pContext->videoPid != META_INVALID_PID)
				&& (pContext->bStreamTypeMpeg4 == XTRUE)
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
				&& (pContext->bStreamTypeMpeg4 == XTRUE)
			   )
			{
				META_PRINT_DEBUG_3( "call to add pid filter. xCon = %lu, mdi con = %lu, rasp con = %lu.",
							  pContext->connectionHandle,
							  masterConHandle,
							  pContext->raspHighConHandle);

				raspStatus = RaspAddPidFilter(	pContext->connectionHandle,
												pContext->raspHighConHandle,
												(XUSHORT)(pContext->videoPid),
												(	  (unsigned int)COMMON_PAYLOAD_UNIT_START_INDICATOR \
													| (unsigned int)COMMON_RANDOM_ACCESS_INDICATOR ),
												RASP_EVENT_TYPE);
				if (raspStatus != XSTATUS_OK)
				{
					META_PRINT_FATAL_1( "RaspAddPidFilter for returned status = %u!",
								  raspStatus);

					metaStatus = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle, masterConHandle);

					/* overwriting the return value of MetaRaspRelRaspHighConHandle  */
					metaStatus = META_FAILURE;
				}
			}
#ifdef META_BUILD_ES_PES_INDEXING
			if (   (metaStatus == META_SUCCESS)
				&& (pContext->videoPid != META_INVALID_PID)
				&& (pContext->bStreamTypeMpeg4 == XTRUE)
				&& (bPtsIndexingSupported == XTRUE)
			   )
			{
				META_PRINT_DEBUG_3( "call to add tp payload pid filter. xCon = %lu, mdi con = %lu, rasp con = %lu.",
							  pContext->connectionHandle,
							  masterConHandle,
							  pContext->raspHighConHandle);

				if ((raspStatus = RaspAddTpPayloadPidFilter(pContext->connectionHandle,
															pContext->raspHighConHandle,
															pContext->videoPid,
															RASP_PAYLOAD_PES_EVENT_PTS,
															0)) != XSTATUS_OK)
				{
					META_PRINT_FATAL_1( "RaspAddTpPayloadPidFilter for returned status = %u!",
								  raspStatus);

					metaStatus = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle, masterConHandle);

					/* overwriting the return value of MetaRaspRelRaspHighConHandle  */
					metaStatus = META_FAILURE;
				}
			}
#endif
			if (   (metaStatus == META_SUCCESS)
				&& (pContext->videoPid != META_INVALID_PID)
				&& (pContext->bStreamTypeMpeg4 == XTRUE)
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
			 && (pContext->bStreamTypeMpeg4 == XTRUE)
		   )
		{
			if ((raspStatus = RaspRemovePidFilter(	pContext->connectionHandle,
													pContext->raspHighConHandle,
													 pContext->videoPid,
													(   (unsigned int)COMMON_PAYLOAD_UNIT_START_INDICATOR
														| (unsigned int)COMMON_RANDOM_ACCESS_INDICATOR ),
													RASP_EVENT_TYPE)) != XSTATUS_OK)
			{
				META_PRINT_FATAL_2( "RaspRemovePidFilter for pid 0x%lx returned status = %u!",
							  pContext->videoPid,
							  raspStatus);
				metaStatus=META_FAILURE;
			}

			if(bPtsIndexingSupported == XTRUE)
			{
				if ((raspStatus = RaspRemoveTpPayloadPidFilter(	pContext->connectionHandle,
																pContext->raspHighConHandle,
																pContext->videoPid,
																(XULONG)RASP_PAYLOAD_PES_EVENT_PTS,
																0)) != XSTATUS_OK)
				{
					META_PRINT_FATAL_2( "RaspRemoveTpPayloadPidFilter for pid 0x%lx returned status = %u!",
									pContext->videoPid,
									raspStatus);
					metaStatus=META_FAILURE;
				}
			}
		}

		/*	Do the following even if the previous call to
			RaspRemovePidFilter or RaspRemoveTpPayloadPidFilter failed */
		if (	(pContext->videoPid != META_INVALID_PID)
			&&	(pContext->bStreamTypeMpeg4 == XTRUE))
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
			pContext->raspHighConHandle = RASP_NULL_HANDLE;
		}

		/* do the following even if the previous calls to RaspRemovePidFilter and MetaRaspRelRaspHighConHandle failed */
		if (pContext->bStreamTypeMpeg4 == XTRUE)
		{
			META_PRINT_DEBUG_1( "Stopping record on context 0x%lx", masterConHandle);

			detectFSM(pContext,DETECTION_EVENT_STOP_NOTIFY, Invalid64, Invalid64, Invalid64);

			MetaUtlSetInvalidUI64(&pContext->firstPusiTime);
			MetaUtlSetInvalidUI64(&pContext->firstPusiPacket);
			MetaUtlSetInvalidUI64(&pContext->secondPusiPacket);
			MetaUtlSetInvalidUI64(&pContext->secondPusiTime);

			pContext->isFirstRecorded = XFALSE;

			XI64SetLong(&pContext->lastEventTime, 0 ,0);

			pContext->videoPid			= META_INVALID_PID;
			resetIframeFieldsOfContext(pContext);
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
				META_PRINT_ERROR_1( "Not active for Context 0x%lx", masterConHandle);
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
 * raspNotify -- Registered notification function called by meta_rsp.c
 *
 * This function is called by meta_rsp.c module when a rasp notification arrives
 * and activates the detection processes .
 *
 * INPUTS
 *		contextHandle	The Metadata Context handle
 *		pMetaRaspEvent	The rasp event descriptor
 *
 * OUTPUTS
 *		return		1 if we are performing I-Frame detection
 *					0 if we aren't (time based)
 *
 ******************************************************************************/
static int raspNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_EVENT   *pMetaRaspEvent)
{
	META_DEBUG_DEFINE_FUNC("raspNotify");

	DETECTION_CONTEXT		*pContext;
	XULONG					pusiEvent;
	XULONG					raiEvent;
	XULONG					firstRecordedPktEvent;
	int						status;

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
		if(pContext->bStreamTypeMpeg4 == XTRUE)
		{
			META_PRINT_ERROR_0("pContext->raspHighConHandle == RASP_NULL_HANDLE");
		}
	}
	else
	{
		/*Check whether this is an event for us */
		if (pMetaRaspEvent->pid != pContext->videoPid)
		{
			pusiEvent = 0U;
			raiEvent = 0U;
		}
		else
		{
			pusiEvent = (pMetaRaspEvent->eventDescriptor & (XULONG)COMMON_PAYLOAD_UNIT_START_INDICATOR);
			raiEvent =	(pMetaRaspEvent->eventDescriptor & (XULONG)COMMON_RANDOM_ACCESS_INDICATOR);
		}

		/* Since this is a PID independent event it may arrive on any pid */
		firstRecordedPktEvent = (pMetaRaspEvent->eventDescriptor & (XULONG)COMMON_FIRST_RECORDED_PACKET);

		/* If , in the same packet, the PUSI bit is set and
		  also the RAI , the RASP send just one event which includes all the events*/
		if (pusiEvent != 0U)
		{
			status += detectFSM (pContext,DETECTION_EVENT_PUSI,pMetaRaspEvent->packetNumber,pMetaRaspEvent->eventTime,Invalid64);
		}

		if(raiEvent != 0U)
		{
			status += detectFSM (pContext,DETECTION_EVENT_RAI,pMetaRaspEvent->packetNumber,pMetaRaspEvent->eventTime,Invalid64);
		}

		if(firstRecordedPktEvent != 0U)
		{
			/*	return 1 so no index entry will be saved by meta_rsp.
				If the first I frame recorded by meta_idv is
				not at packet = 0, meta_idv will save a time base entry at
				packet = 0 before saving the first I-frame	*/
			status += 1;
		}

		if(		(pusiEvent == 0U)
			&&	(raiEvent == 0U)
			&&	(firstRecordedPktEvent == 0U)
		   )
		{
			status = detectFSM (pContext,DETECTION_EVENT_OTHER,pMetaRaspEvent->packetNumber,pMetaRaspEvent->eventTime,Invalid64);
		}
	}

	return (status);
}

#ifdef META_BUILD_ES_PES_INDEXING
/******************************************************************************
 *
 * raspPayloadQueueNotify -- Registered notification function called by meta_rsp.c
 *
 * This function is called by meta_rsp.c module when a rasp notification arrives
 * and activates the detection processes .
 *
 * INPUTS
 *		contextHandle	The Metadata Context handle
 *		pMetaRaspEvent	The rasp event descriptor
 *
 * OUTPUTS
 *		return		1 if we are performing I-Frame detection
 *					0 if we aren't (time based)
 *
 ******************************************************************************/
static int raspPayloadQueueNotify (META_CONTEXT 			contextHandle,
						const META_RASP_PAYLOAD_QUEUE_EVENT   *pMetaRaspPayloadEvent)
{
	META_DEBUG_DEFINE_FUNC("raspPayloadQueueNotify");

	DETECTION_CONTEXT		   *pContext;
	int 					   ptsEvent;
	int 					   status;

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
		if(pContext->bStreamTypeMpeg4 == XTRUE)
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

			ptsEvent = 0;
		}
		else
		{
			ptsEvent = (int)(pMetaRaspPayloadEvent->pesEventDescriptor & (unsigned int)RASP_PAYLOAD_PES_EVENT_PTS);
		}

		if (ptsEvent != 0)
		{
			status = detectFSM (pContext,DETECTION_EVENT_PTS,pMetaRaspPayloadEvent->packetNumber,pMetaRaspPayloadEvent->eventTime, pMetaRaspPayloadEvent->pts);
			if (	XI64GR(&pMetaRaspPayloadEvent->pts, &pContext->maxUnreportedPts)
				||	MetaUtlTestInvalidUI64(&pContext->maxUnreportedPts)
				)
			{
				pContext->maxUnreportedPts = pMetaRaspPayloadEvent->pts;
			}

		}
		else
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
#endif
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
		if	(	(pContext->bStreamTypeMpeg4 == XTRUE)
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
 *		pMetaRaspEvent  -> the event descriptor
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
static int detectFSM (DETECTION_CONTEXT      *pContext,
					  DETECTION_EVENT            detectedEvent,
                      META_PACKET_NUM     		eventPkt,
                      META_TIME					eventTime,
                      META_PTS					eventPts)
{
	META_DEBUG_DEFINE_FUNC("detectFSM");

	/*If we are performing I-Frame detection status = 1 otherwise status=0 */
	int status = 1;

	unsigned long size;


	META_PRINT_TRACE_3  ("(con=%u): state = %s, detected event = %s.",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_EVENT_STR[detectedEvent]);



	switch (pContext->detectionState)
	{

		case DETECTION_STATE_WAITING_FOR_FIRST_PUSI:
		{

			switch(detectedEvent)
			{
				case DETECTION_EVENT_PUSI:
				{
					/* save the Pusi packet because it's the first packet of the I-Frame if that's one */
					savePusi(pContext,eventTime,eventPkt);

					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI);

					/* we always save the last event for time computing between the events */
					setLastEventTime(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					setState(pContext,DETECTION_STATE_IDLE);

					status = 0;

					break;
				}
				case DETECTION_EVENT_RAI:
				{
					setLastEventTime(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_OTHER:
				{
					status = handleOtherEvent(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						Do nothing here, this is not the PTS of the iframe as
						the PTS of the iframe will come after the PUSI and
						RAI
					*/

					break;
				}
				default:
				{
					META_PRINT_FATAL_1( "state = %s, unexpected event .",
					 DETECTION_STATE_STR[pContext->detectionState]);

					break;
				}
			}
			break;
		}


		case DETECTION_STATE_WAITING_FOR_RAI:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_PUSI:
				{

					savePusi(pContext,eventTime,eventPkt);

					setLastEventTime(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					status = 0;

					break;
				}
				case DETECTION_EVENT_RAI:
				{

					setState(pContext,DETECTION_STATE_WAITING_FOR_SECOND_PUSI);

					setLastEventTime(pContext,eventTime);

					/* RAI bit = Random Access point and I-Frame */
					setIFrameType (pContext,(META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT) );

					break;
				}
				case DETECTION_EVENT_OTHER:
				{

					status = handleOtherEvent(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						Do nothing here, this is not the PTS of the iframe as
						the PTS of the iframe will come after the PUSI and
						RAI
					*/

					break;
				}
				default:
				{

					META_PRINT_FATAL_1( "state = %s, unexpected event .",
					 DETECTION_STATE_STR[pContext->detectionState]);

					break;
				}
			}

			break;
		}

		case DETECTION_STATE_WAITING_FOR_SECOND_PUSI:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_PUSI:
				{

					setState(pContext,DETECTION_STATE_WAITING_FOR_THIRD_PUSI);

					setLastEventTime(pContext,eventTime);

					setSecondPusi(pContext,eventTime,eventPkt);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					status = 0;

					break;
				}
				case DETECTION_EVENT_RAI:
				{
					setLastEventTime(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_OTHER:
				{
					status = handleOtherEvent(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						Do nothing here, this is not the PTS of the iframe as
						the PTS of the iframe will come after the PUSI and
						RAI
					*/
					savePtsInIFrame(pContext, eventPts);
					break;
				}
				default:
				{

					META_PRINT_FATAL_1( "state = %s, unexpected event .",
					 DETECTION_STATE_STR[pContext->detectionState]);

					break;
				}
			}

			break;
		}

		case DETECTION_STATE_WAITING_FOR_THIRD_PUSI:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_PUSI:
				{

					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI);

					/* size of the I(DR)-Frame =
					   First packet of the next frame - First packet of the I(DR)Frame
					   (we wait to the third pusi because the stream could be PES per field)
					*/
					size = computeSize(pContext->firstPusiPacket,eventPkt);

					initIFrame (pContext,size);

					recordIFrame (pContext,pContext->Iframe);

					savePusi(pContext,eventTime,eventPkt);

					setLastEventTime(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					status = 0;

					break;
				}
				case DETECTION_EVENT_RAI:
				{

					setState(pContext,DETECTION_STATE_WAITING_FOR_SECOND_PUSI);

					/* size of the I(DR)-Frame =
					   First packet of the next frame - First packet of the I(DR)Frame
					   (we wait to the third pusi because the stream could be PES per field)
					*/
					size = computeSize(pContext->firstPusiPacket,pContext->secondPusiPacket);

					initIFrame (pContext,size);

					recordIFrame (pContext,pContext->Iframe);

					/*It's the Pusi that arrived in the state "waiting for Second Pusi"*/
					savePusi(pContext,pContext->secondPusiTime,pContext->secondPusiPacket);

					setLastEventTime(pContext,eventTime);

					/* RAI bit = Random Access Point and I-Frame */
					setIFrameType (pContext,META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT);

					break;
				}
				case DETECTION_EVENT_OTHER:
				{

					status = handleOtherEvent(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						Do nothing here, this is not the PTS of the iframe as
						the PTS of the iframe will come after the PUSI and
						RAI but before the next PUSI
					*/

					break;
				}
				default:
				{

					META_PRINT_FATAL_1( "state = %s, unexpected event .",
					 DETECTION_STATE_STR[pContext->detectionState]);

					break;
				}

			}

			break;
		}

		case DETECTION_STATE_TIME_BASED_INDEXING:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_PUSI:
				{

					savePusi(pContext,eventTime,eventPkt);

					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI);

					setLastEventTime(pContext,eventTime);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					status = 0;

					break;
				}
				case DETECTION_EVENT_RAI:
				case DETECTION_EVENT_OTHER:
				{
					status = 0;

					break;
				}
				case DETECTION_EVENT_PTS:
				{
					/*
						This is an error, currently UPC is the only project
						supporting PTSs but it doesn't support tick events,
						so we should never have gotten to this state!!!
					*/
					META_PRINT_ERROR_0( "Got PTS event when in TimeBasedIndexing!!!  "
										"Something is wrong with the state machine ");
					break;
				}
				default:
				{

					META_PRINT_FATAL_1( "state = %s, unexpected event .",
					 DETECTION_STATE_STR[pContext->detectionState]);

					status = 0;

					break;
				}

			}
			break;
		}

		default:
			break;
	}

	return(status);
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

	META_PRINT_TRACE_3  ("(con=%u): The FSM passed from %s to %s",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_STATE_STR[state]);

	pContext->detectionState = state ;
}

/******************************************************************************
 *
 * savePtsInIFrame-- saves PTS in the I-Frame
 *
 * This function receives the detection context of the I-Frame
 * and have to set it.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *
 *
 ******************************************************************************/
static void savePtsInIFrame(DETECTION_CONTEXT	*pContext,
							META_PTS			pts)
{
/*	META_DEBUG_DEFINE_FUNC("savePtsInIFrame");*/

	pContext->Iframe.pts = pts;
	pContext->IFrameType |= META_ENTRY_TYPE_PTS;
}



/******************************************************************************
 *
 * initIFrame-- initializes the parameters  of the I-Frame
 *
 * This function receives the detection context and the size of the I-Frame
 * and have to set it.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		size            the size of the I-Frame
 *
 ******************************************************************************/
static void initIFrame (DETECTION_CONTEXT   *pContext,
						unsigned long        size)
{

	pContext->Iframe.start = pContext->firstPusiPacket;

	pContext->Iframe.time = pContext->firstPusiTime;

	pContext->Iframe.size = size;
}

/******************************************************************************
 *
 * setLastEventTime-- update the time value of the last (PUSI,RAI or ESPI) event
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		packetTime       time of the last event
 *
 ******************************************************************************/
static void setLastEventTime (DETECTION_CONTEXT   *pContext,
							  META_TIME            packetTime)

{
	pContext->lastEventTime = packetTime;
}

/***********************************************************************************
 *
 * setSecondPusi -- update the packet number and the time of the second pusi
 *                        in the state machine.
 *
 * INPUTS
 *		pContext		  -> the Detection Context
 *		packetNumber      the packet number of the second pusi
 *      packetTime        the time of the second Pusi
 *
 ************************************************************************************/
static void setSecondPusi (DETECTION_CONTEXT   *pContext,
						   META_TIME            packetTime,
						   META_PACKET_NUM      packetNumber)


{
	pContext->secondPusiPacket = packetNumber;
	pContext->secondPusiTime = packetTime;
}

/******************************************************************************
 *
 * savePusi -- save the time and packet values of the last PUSI packet
 *			   so if it's really a I(DR)Frame we have saved its beginning.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		packetTime       time of the PUSI packet
 *		packetNum        packet number of the PUSI packet
 *
 *
 ******************************************************************************/
static void savePusi (DETECTION_CONTEXT   *pContext,
					  META_TIME            packetTime,
					  META_PACKET_NUM      packetNum)
{

	pContext->firstPusiPacket = packetNum;

	pContext->firstPusiTime = packetTime;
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
	MetaUtlSetInvalidUI64(&pContext->Iframe.time);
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
 * checkTimeDiff -- verifies if the maximal time defined between the last event
 *              and this one has exceeded.
 *
 *
 * INPUTS
 *		pContext     	the detection context
 *		packetTime      time of the current event
 *
 *
 * OUTPUTS
 *		returns		    1 if the time exceeded.
 *						0 if not.
 *
 ******************************************************************************/
static int checkTimeDiff(DETECTION_CONTEXT   *pContext,
						 META_TIME            packetTime)
{
	META_DEBUG_DEFINE_FUNC("checkTimeDiff");

	XI64	 delay64;
	XULONG   delay;
	long	 empty;
	int status = 0;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif


	XI64Sub(&delay64,&packetTime,&(pContext->lastEventTime));
	XI64GetLong(&delay64, &empty, &delay);

	if( delay > I_FRAME_DETECTION_DELAY )
	{
		META_PRINT_ERROR_4(	"con=0x%lx: delay=%lu > I_FRAME_DETECTION_DELAY. "
							"lastEventTime=%s, packetTime=%s",
							pContext->contextHandle,
							delay,
							MetaUtlXi64ToHex(pContext->lastEventTime,hex64Buffer),
							MetaUtlXi64ToHex(packetTime,hex64Buffer2));
		status = 1;
	}

	return (status);
}

/******************************************************************************
 *
 * handleOtherEvent -- if DETECTED_EVENT_OTHER arrived , this function will
 *                     check out the time that elapsed and will passe to
 *                     Time Based indexing if needed.
 *
 *
 * INPUTS
 *		pContext     	the detection context
 *		pMetaRaspEvent  pointer on the rasp event
 *
 *
 * OUTPUTS
 *		returns		    status = 1 if the time didn't exceed
 *                      status = 0 if the time exceeded ,
 *						that means we don't perform more I-Frame detection.
 *
 *
 ******************************************************************************/
static int handleOtherEvent(DETECTION_CONTEXT       *pContext,
									META_TIME		eventTime)
{
	META_DEBUG_DEFINE_FUNC("handleOtherEvent");

	int delay;
	int status = 1;

	/*
		In UPC, the RASP does not support tick events, so we
		never want to go to time-based indexing
	*/
	if (bTickEventSupported == XTRUE)
	{
		/* we compute the time from the last event and if the maximal time exceeded
		   checkTimeDiff returns 1 and the state change into Time Based .
		*/
		delay = checkTimeDiff(pContext,eventTime);

		if (delay)
		{
			META_PRINT_ERROR_4( "xCon=0x%lx, con=0x%lx, rasp con=0x%lx. state = %s, delay is exceeded, we are moving to timeBased indexing.",
								pContext->connectionHandle,
								pContext->contextHandle,
								pContext->raspHighConHandle,
								DETECTION_STATE_STR[pContext->detectionState]);

			setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);

			status = 0;
		}
	}
	else
	{
		/*
			Tick event is not supported, we should not have gotten here
		*/
			META_PRINT_WARN_4( "xCon=0x%lx, con=0x%lx, rasp con=0x%lx. got to handleOtherEvent when tick event is not supported! "
								" There is a problem!!!  state = %s, ",
								pContext->connectionHandle,
								pContext->contextHandle,
								pContext->raspHighConHandle,
								DETECTION_STATE_STR[pContext->detectionState]);
	}
	return(status);
}

/******************************************************************************
 *
 * setIFrameType -- set the type of the current I-frame : I-Frame or IDR-Frame
 *
 *
 * INPUTS
 *		pContext     	the detection context
 *		type            the type of the current I-frame
 *
 ******************************************************************************/
static void setIFrameType (DETECTION_CONTEXT   *pContext,
						   unsigned int	       type)
{
	pContext->IFrameType = type;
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
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer3;
#endif
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_TRACE_3  ("(con=%u): time=%s, pkt=%s.",
					  pContext->contextHandle,
					  MetaUtlXi64ToHex(IFrame.time,hex64Buffer),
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
				 META_PRINT_ERROR_1( "(con=%lu): MetaIndexWasFirstEntryRecordedAfterStart failed.",
									 pContext->contextHandle);
			 }
			 else if(bFirstEntryWasRecorded == XFALSE)
			 {
				 /* create zero time and packet, and index first time entry */
				 XI64SetLong(&zeroTime, 0, 0U);
				 XI64SetLong(&zeroPacket, 0, 0U);

				 if (MetaIndexRecordEntry (pContext->contextHandle,
										   zeroTime,
										   zeroPacket,
										   (XULONG)META_ENTRY_TYPE_TIME,
										   0U,
										   Invalid64) != META_SUCCESS)
				{
					META_PRINT_ERROR_3( "(xCon=0x%lx, con=0x%lx, rasp con=0x%lx): failed to record the first event.",
										pContext->contextHandle,
										pContext->connectionHandle,
										pContext->raspHighConHandle);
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

	if (	(MetaUtlTestInvalidUI64(&IFrame.pts))
		&&	(bPtsIndexingSupported == XTRUE)
		)
	{
		META_PRINT_WARN_5( "xCon=0x%lx, con=0x%lx, rasp con=0x%lx: recording iframe time=%s pkt=%s without PTS!!",
							pContext->contextHandle,
							pContext->connectionHandle,
							pContext->raspHighConHandle,
							MetaUtlXi64ToHex(IFrame.time,hex64Buffer),
							MetaUtlXi64ToHex(IFrame.start,hex64Buffer2));
	}

	META_PRINT_TRACE_6("con=0x%lx: recording iframe time=%s pkt=%s size=%d pts=%s entryType=0x%lx",
				   pContext->contextHandle,
					MetaUtlXi64ToHex(IFrame.time,hex64Buffer),
					MetaUtlXi64ToHex(IFrame.start,hex64Buffer2),
					IFrame.size,
					MetaUtlXi64ToHex(IFrame.pts,hex64Buffer3),
					pContext->IFrameType);

	status = MetaIndexRecordEntry (pContext->contextHandle,
									   IFrame.time,
									   IFrame.start,
									   pContext->IFrameType,
									   IFrame.size,
									   IFrame.pts);

	MetaUtlSetInvalidUI64(&pContext->maxUnreportedPts);
	pContext->lastSavedPts = IFrame.pts;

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

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaIFrameAVCStat	(META_CONTEXT		contextHandle,
										 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaIFrameAVCStat");

	DETECTION_CONTEXT		   *pContext;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_STATUS					status;


	/*	get master context info -
		to extract the action type for this context */
	status = MetaUtlGetMasterContextInfo(
										contextHandle,
										XTRUE,
										&masterConInfo);

	if(		(status == META_SUCCESS)
		&& 	(!META_IS_I_FRAME_DETECTION_USED_IN_REC(masterConInfo.actionType)))
		{
			/* if progressive download or broadcast download - should not print status */
			return(META_SUCCESS);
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

