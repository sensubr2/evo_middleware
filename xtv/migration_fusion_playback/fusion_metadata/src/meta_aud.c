/******************************************************************************
 *
 * meta_aud.c -- Meta Manager Audio only and PTS detection for UPC source file
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 ******************************************************************************/


/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_aud.c"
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
#include "meta_aud.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_AUD_FILE_ID, "META_AUD");

/******************** TYPE DEFINITIONS ****************************************/

/*
   Entire detection context
 */


typedef struct _DETECTION_CONTEXT
{
	META_CONTEXT				contextHandle;			/* Metadata context */
	XCONNECTION					connectionHandle;		/* Xconnection */
	RASP_HIGH_CONTEXT           raspHighConHandle;      /* Rasp High Context Handle */
	META_PID					audioPid;				/* PID to filter for PTS events */
	XBOOL						isFirstRecorded;		/* first i frame was specially debugged */
	XBOOL						bStreamTypeAudioOnly;	/* if the stream type is audio-only or not */
	META_PTS					lastPts;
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

static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext);


/******************** MODULE-LEVEL DATA ***************************************/
static DETECTION_CONTEXT	*DetectContext;
static XULONG				*PMaxContexts;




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

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaAudInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaAudInit");

	META_STATUS					status;

	META_PRINT_DEBUG_0( "started...");

	/*
	  Register for notification of record start and stop, and for notification
	  of RASP events.
	 */

	META_PRINT_DEBUG_0( "calling MetaRegAppRecordNotify...");
	status = MetaRegAppRecordNotify(&recNotifyFuncs);

	META_GO_ERROR_1(status == META_SUCCESS, "MetaRegAppRecordNotify returned status %d", status);

	META_PRINT_DEBUG_0( "calling MetaRaspRegPayloadQueueEventNotify...");
	status = MetaRaspRegPayloadQueueEventNotify(raspPayloadQueueNotify);

	META_GO_ERROR_1(status == META_SUCCESS, "MetaRaspRegPayloadQueueEventNotify returned status %d", status);

	META_PRINT_DEBUG_0( "calling MetaRaspRegLastUnreportedPtsNotify...");
	status = MetaRaspRegLastUnreportedPtsNotify(lastUnreportedPtsNotify);

	META_GO_ERROR_1(status == META_SUCCESS, "MetaRaspRegLastUnreportedPtsNotify returned status %d", status);

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);

	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for DetecContext.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(DETECTION_CONTEXT)));

	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	META_PRINT_DEBUG_2(	"sizeof(DETECTION_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(DETECTION_CONTEXT), (*PMaxContexts * sizeof(DETECTION_CONTEXT)));

META_EXIT_POINT:
	return (status);
}

/*===========================================================================*/
META_STATUS MetaAudSecondInit (void)
{
	META_DEBUG_DEFINE_FUNC("MetaAudSecondInit");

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
		pContext->raspHighConHandle = (XULONG)RASP_NULL_HANDLE;
		pContext->audioPid			= META_INVALID_PID;
		pContext->isFirstRecorded	= XFALSE;
		MetaUtlSetInvalidUI64(&pContext->lastPts);
	}

META_EXIT_POINT:
	return(status);
}



/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * openRecordNotify -- Opens audio pts detection recording session
 *
 * This function is called when the metadata starts a recording and needs
 * audio pts indicies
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
			pContext->contextHandle			= masterConHandle;
			pContext->connectionHandle		= connectionHandle;
			pContext->raspHighConHandle		= (XULONG)RASP_NULL_HANDLE;
			pContext->audioPid 				= META_INVALID_PID;
			pContext->isFirstRecorded		= XFALSE;
			pContext->bStreamTypeAudioOnly  = XFALSE;
		}
	}

	/*
		Check here if PTS indexing is supported (ideally it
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
		firstTime = XFALSE;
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
				if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_AUDIO) )
				{
					META_PRINT_DEBUG_0( "Irrelevant stream.");
					META_PRINT_WARN_1(	"Milestone : con=0x%lx is NOT Audio only ",
										masterConHandle);
					pContext->bStreamTypeAudioOnly = XFALSE;
				}
				else
				{
					META_PRINT_WARN_1(	"Milestone : con=0x%lx is Audio Only ",
										masterConHandle);
					pContext->bStreamTypeAudioOnly = XTRUE;
				}
			}

			/*
			  Set PTS filter for audio Pid
			 */
			if (   (metaStatus == META_SUCCESS)
				&& (pContext->bStreamTypeAudioOnly == XTRUE)
				&& (bPtsIndexingSupported == XTRUE)
			   )
			{
				/*
					Note that MetaMwGetPid gets only the FIRST audio pid, even if there are multiple audio pids!
	       		*/
				metaStatus = MetaMwGetPid(masterConHandle, META_AUDIO_PID, &pContext->audioPid);
				META_GO_FATAL_1(metaStatus == META_SUCCESS,"(con=0x%lx) MetaMwGetPid failed for audio pid", masterConHandle);
				if (pContext->audioPid == META_INVALID_PID)
				{
					META_PRINT_WARN_1("(con=0x%lx) Audio PID is unknown - return SUCCESS WITHOUT configuring rasp!", masterConHandle);
				}
			}

			if (   (metaStatus == META_SUCCESS)
				&& (pContext->audioPid != META_INVALID_PID)
				&& (pContext->bStreamTypeAudioOnly == XTRUE)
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
				&& (pContext->audioPid != META_INVALID_PID)
				&& (pContext->bStreamTypeAudioOnly == XTRUE)
				&& (bPtsIndexingSupported == XTRUE)
			   )
			{
				META_PRINT_DEBUG_3( "call to add pid filter. xCon = %lu, mdi con = %lu, rasp con = %lu.",
							  pContext->connectionHandle,
							  masterConHandle,
							  pContext->raspHighConHandle);

				raspStatus = RaspAddTpPayloadPidFilter(	pContext->connectionHandle,
														pContext->raspHighConHandle,
														(pContext->audioPid),
														(XULONG)RASP_PAYLOAD_PES_EVENT_PTS,
														0U);

				if (raspStatus != XSTATUS_OK)
				{
					META_PRINT_FATAL_1( "RaspAddTpPayloadPidFilter for returned status = %u!",
								  raspStatus);
					metaStatus = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle, masterConHandle);

					/* overwriting the return value of MetaRaspRelRaspHighConHandle  */
					metaStatus = META_FAILURE;
				}
			}

			if (   (metaStatus == META_SUCCESS)
				&& (pContext->audioPid != META_INVALID_PID)
				&& (pContext->bStreamTypeAudioOnly == XTRUE)
				&& (bPtsIndexingSupported == XTRUE)
			   )
			{

				META_PRINT_DEBUG_2( "Record context %lu, audio PID %lu",
							  masterConHandle,
							  pContext->audioPid);
			}
		}
	} /* if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP)*/
META_EXIT_POINT:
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
			 && (pContext->audioPid != META_INVALID_PID)
			 && (pContext->bStreamTypeAudioOnly == XTRUE)
			 && (bPtsIndexingSupported == XTRUE)
		   )
		{
			raspStatus = RaspRemoveTpPayloadPidFilter(	pContext->connectionHandle,
														pContext->raspHighConHandle,
														(pContext->audioPid),
				  										(XULONG)RASP_PAYLOAD_PES_EVENT_PTS,
														0U);
			if (raspStatus != XSTATUS_OK)
			{
				META_PRINT_FATAL_2( "RaspRemoveTpPayloadPidFilter for pid 0x%lx returned status = %u!",
							  pContext->audioPid,
							  raspStatus);
				metaStatus=META_FAILURE;
			}
		}

		/* do the following even if the previous call to RaspRemovePidFilter failed */
		if (	(pContext->audioPid != META_INVALID_PID)
			&&	(pContext->bStreamTypeAudioOnly == XTRUE)
			&& 	(bPtsIndexingSupported == XTRUE)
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
		if (	(pContext->bStreamTypeAudioOnly == XTRUE)
			&& 	(bPtsIndexingSupported == XTRUE)
			)
		{
			/*
				Do not initialize pContext->isFirstRecorded to XFALSE since
				if it is append, we don't have the issue of not having an
				assignment at packet 0 ???
				Or do we want to make sure to have an assignment at the
				append point itself?
			*/
	/*		pContext->isFirstRecorded	= XFALSE;		*/
			pContext->audioPid = META_INVALID_PID;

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
	XULONG						ptsEvent;
	XULONG						firstRecordedPktEvent;
	META_STATUS					metaStatus;
	int							status;
#ifdef META_FULL_MODULE_DEBUG
		META_HEX64				hex64Buffer;
		META_HEX64				hex64Buffer2;
		META_HEX64				hex64Buffer3;
#endif


	META_PRINT_TRACE_6( "Payload Queue Event: pesEventDescriptor=0x%lx, esEventDescriptor=0x%lx, "
					"pid=0x%lx, pkt=%s, pts=%s, time=%s",
					pMetaRaspPayloadEvent->pesEventDescriptor,
					pMetaRaspPayloadEvent->esEventDescriptor,
				  	pMetaRaspPayloadEvent->pid,
					MetaUtlXi64ToHex(pMetaRaspPayloadEvent->packetNumber, hex64Buffer),
					MetaUtlXi64ToHex(pMetaRaspPayloadEvent->pts, hex64Buffer2),
					MetaUtlXi64ToHex(pMetaRaspPayloadEvent->eventTime, hex64Buffer3));

	metaStatus = META_SUCCESS;
	status = 0;
	ptsEvent = 0U;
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
		if(pContext->bStreamTypeAudioOnly == XTRUE)
		{
			META_PRINT_ERROR_0("pContext->raspHighConHandle == RASP_NULL_HANDLE");
		}
	}
	else
	{
		/*Check whether this is an event for us */
		if (pMetaRaspPayloadEvent->pid != pContext->audioPid)
		{
			META_PRINT_DEBUG_2(
						"pMetaRaspPayloadEvent->pid=0x%lx != pContext->audioPid=0x%lx",
						pMetaRaspPayloadEvent->pid,
						pContext->audioPid);
			ptsEvent = 0U;
		}
		else
		{
			ptsEvent = (pMetaRaspPayloadEvent->pesEventDescriptor & (XULONG)RASP_PAYLOAD_PES_EVENT_PTS);
		}

		/* Since this is a PID independent event it may arrive on any pid */
		firstRecordedPktEvent = (pMetaRaspPayloadEvent->pesEventDescriptor & (XULONG)COMMON_FIRST_RECORDED_PACKET);

		if (	(firstRecordedPktEvent != 0U)
			 ||	(ptsEvent != 0U)
			)
		{
			META_PRINT_TRACE_1(	"con=0x%lx: Got ptsEvent, calling meta_ind to save "
								"if it is time to save one",
								pContext->contextHandle);

			if (ptsEvent != 0U)
			{
				pContext->lastPts = pMetaRaspPayloadEvent->pts;
			}

			metaStatus = MetaIndexRaspEvent(pContext->contextHandle,
										pMetaRaspPayloadEvent->eventTime,
										pMetaRaspPayloadEvent->packetNumber,
										pMetaRaspPayloadEvent->pts);
			if (metaStatus == META_SUCCESS)
			{
				/*
					This is to let meta_rsp know that this module has
					taken care of this event.
				*/
				status = 1;
			}
			else
			{
				/*
					Since MetaIndexRaspEvent failed, that means meta_aud didn't
					take care of this event.  Thus we want to return status=0
					so meta_rsp will know that this event hasn't been taken care
					of (note that this should never happen under normal
					circumstances)
				*/
				status = 0;
				META_PRINT_ERROR_1(	"con=0x%lx: MetaIndexRaspEvent failed, didn't save an entry!",
									pContext->contextHandle);
			}

		}

		if(	    (ptsEvent == 0U)
            && 	(firstRecordedPktEvent == 0U)
		  )
		{
			META_PRINT_WARN_2("Got unexpected event pesEventDescriptor=0x%lx esEventDescriptor=0x%lx",
							pMetaRaspPayloadEvent->pesEventDescriptor,
							pMetaRaspPayloadEvent->esEventDescriptor);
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
	if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS)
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
	else if(pContext->raspHighConHandle == (XULONG)RASP_NULL_HANDLE)
	{
		if	(	(pContext->bStreamTypeAudioOnly == XTRUE)
			&&  (bPtsIndexingSupported == XTRUE)
			)
		{
			META_PRINT_ERROR_0("pContext->raspHighConHandle == RASP_NULL_HANDLE");
		}
	}
	else
	{
		if(!MetaUtlTestInvalidUI64(&pContext->lastPts))
		{
			*pLastUnreportedPts = pContext->lastPts;
			status = 1;
		}
	}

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
META_STATUS MetaAudStat	(META_CONTEXT		contextHandle,
								 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaIFrameAudStat");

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
