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
static const char *helloString	= FILE_NAME;
#define FILE_VERSION		"$Revision:$"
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
	META_PTS					lastPts;
} DETECTION_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/


static void startRecordNotify (META_CONTEXT           contextHandle,                                    
							   XCONNECTION            connectionHandle,
							   META_FILE_DIR		  src_url);

static void stopRecordNotify	(META_CONTEXT			contextHandle);

static int raspPayloadQueueNotify (
					META_CONTEXT							contextHandle,
                    const META_RASP_PAYLOAD_QUEUE_EVENT		*pMetaRaspPayloadEvent);

static int lastUnreportedPtsNotify (META_CONTEXT		contextHandle,
									META_PTS			*pLastUnreportedPts);

static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		**ppContext);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  moduleDebug may be set to 0, at run time, to suppress printing of debug
  messages from this module.
  audioDebug may be set to META_MESSAGE_DEBUG to print debug messages
  that we normally don't bother with.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		audioDebug = META_MESSAGE_NONE;
#endif

static DETECTION_CONTEXT		DetectContext[META_MAX_CONTEXTS];


static XBOOL	bPtsIndexingSupported 	= XFALSE;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaAudInit	(void)
{
	META_STATUS					status;
	DETECTION_CONTEXT		   *pContext;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Initialize the Context Descriptors.
	 */
	for (pContext = &DetectContext[0];
		 pContext < &DetectContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		pContext->contextHandle		= META_NULL_HANDLE;
		pContext->raspHighConHandle = RASP_NULL_HANDLE;
		pContext->audioPid			= META_INVALID_PID; 
		pContext->isFirstRecorded	= XFALSE;	
		MetaUtlSetInvalidUI64(&pContext->lastPts);
	} 

	/* 
	  Register for notification of record start and stop, and for notification
	  of RASP events.
	 */

	META_PRINT_0(moduleDebug, "calling MetaRegAppRecordNotify...");
	if ((status = MetaRegAppRecordNotify(startRecordNotify, stopRecordNotify)) != META_SUCCESS)
	{
		META_PRINT_1(META_MESSAGE_ERROR, "MetaRegAppRecordNotify returned status %d", status);
		return(status);
	}

	META_PRINT_0(moduleDebug, "calling MetaRaspRegPayloadQueueEventNotify...");
	if ((status = MetaRaspRegPayloadQueueEventNotify(raspPayloadQueueNotify)) != META_SUCCESS)
	{
		META_PRINT_1(META_MESSAGE_ERROR, "MetaRaspRegPayloadQueueEventNotify returned status %d", status);
		return(status);
	}

	META_PRINT_0(moduleDebug, "calling MetaRaspRegLastUnreportedPtsNotify...");
	if ((status = MetaRaspRegLastUnreportedPtsNotify(lastUnreportedPtsNotify)) != META_SUCCESS)
	{
		META_PRINT_1( META_MESSAGE_ERROR, "MetaRaspRegLastUnreportedPtsNotify returned status %d", status);
		return(status);
	}

	return(META_SUCCESS);
} 



/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * startRecordNotify -- Starts audio pts detection recording session
 *
 * This function is called when the metadata starts a recording and needs
 * audio pts indicies
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording or playback
 *		connectionHandle	X-Connection for the Record/Play
 *		src_url				source of data
 *
 * OUTPUTS
 *		none
 *		
 *
 ******************************************************************************/
static void startRecordNotify	(META_CONTEXT			contextHandle,
						    	 XCONNECTION			connectionHandle,
							     META_FILE_DIR			src_url)

{
	DETECTION_CONTEXT		   *pContext;
	META_STATUS					metaStatus;
	XSTATUS						raspStatus;
	META_TRANSPORT_STREAM_TYPE	tsType;
	META_ENCODING_STREAM_TYPE	encType;
	XBOOL                       needStartStopSem = XFALSE;
	MASTER_CONTEXT_INFO			masterConInfo;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(src_url);

	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										contextHandle, 
										XTRUE, 
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if	(	(masterConInfo.actionType == META_ACTION_TYPE_PDL)
			||	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING))
		{
			return;
		}	 
	}
	else
	{
		return;
	}


	/*	Check here if PTS indexing is supported. */
	metaStatus = MetaRspIsPtsIndexingSupported(&bPtsIndexingSupported);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_0(META_MESSAGE_WARN, "Failed call to MetaRspIsPtsIndexingSupported. "
							"Assuming it is not supported!");
		bPtsIndexingSupported = XFALSE;
	}

	/* Check if pts indexing is not supported and return!!!*/
	if (bPtsIndexingSupported== XTRUE)
	{	
		/* Check out if the stream type (encoding and transport) is appropriate */    
	    if( (metaStatus=MetaMwGetTransportStreamType (contextHandle, &tsType)) != META_SUCCESS || 
		    (tsType == META_TRANSPORT_STREAM_UNDEF))
	    {
		    META_PRINT_0  (META_MESSAGE_FATAL, "meta_aud startNotify: Transport Stream unknown!");
		    return;
	    } 
    
	    if( (metaStatus=MetaMwGetEncodingStreamType (contextHandle, &encType)) != META_SUCCESS || 
		    (encType == META_ENCODING_STREAM_UNDEF))
	    {
		    META_PRINT_0  (META_MESSAGE_FATAL, "meta_aud startNotify: Encoding Stream unknown!");
		    return;
	    } 

	    if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_AUDIO) )
	    {
		    META_PRINT_0  (moduleDebug, "meta_aud startNotify: Irrelevant stream.");		
		    return;
	    }
    
	    /* If it's a relevant stream , get a context. */
	    if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS)
	    {
		    META_PRINT_1  (META_MESSAGE_FATAL, "meta_aud startNotify failed on context %#x", pContext->contextHandle);
		    return;
	    }	
    
	    /* 
		    Note that MetaMwGetPid gets only the FIRST audio pid, even if there are multiple audio pids!
	    */
	    if (((metaStatus = MetaMwGetPid(contextHandle, META_AUDIO_PID, &pContext->audioPid)) != META_SUCCESS) ||
		    (pContext->audioPid == META_INVALID_PID))
	    {
		    META_PRINT_0  (META_MESSAGE_FATAL, "meta_aud startNotify: Audio PID unknown!");
		    return;
	    }
    
	    META_PRINT_2  (moduleDebug, 
				       "meta_aud startNotify: call to get a rasp handle. xCon = %u, mdiCon = %u .",
				       connectionHandle,
				       contextHandle);
    
	    if ((metaStatus = MetaRaspGetRaspHighConHandle(connectionHandle, contextHandle, needStartStopSem, &pContext->raspHighConHandle)) != META_SUCCESS)
	    {
		    META_PRINT_2  (META_MESSAGE_FATAL, 
					       "meta_aud startRecordNotify: MetaRaspGetRaspHighConHandle(con=%#x) returned status %u!",
					       contextHandle,
					       metaStatus);
		    return;
	    }

		META_PRINT_3  (moduleDebug, 
				       "meta_aud startRecordNotify: call to RaspAddTpPayloadPidFilter. xCon = %u, mdi con = %u, rasp con = %u.",
					   connectionHandle,
					   contextHandle,
					   pContext->raspHighConHandle);

		raspStatus = RaspAddTpPayloadPidFilter(
									pContext->raspHighConHandle, 
									pContext->audioPid, 
									RASP_PAYLOAD_PES_EVENT_PTS,
									0);

		if (raspStatus != XSTATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, 
						   "meta_aud startNotify: RaspAddTpPayloadPidFilter for returned status = %u!",
						   raspStatus);
			MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle);
			return;
		}

	    META_PRINT_2  (moduleDebug, 
				       "meta_aud startNotify: Record context %#x, audio PID %u",
				       contextHandle,
				       pContext->audioPid);
    
    
	    pContext->contextHandle		= contextHandle;
	    pContext->connectionHandle	= connectionHandle;
	    pContext->isFirstRecorded	= XFALSE;		
	}
	else
	{
		META_PRINT_2(moduleDebug,
						"meta_iup startRecordNotify: con = 0x%lx, xcon = %u, "
						"bPtsIndexingSupported = XFALSE returning",
						contextHandle,
						connectionHandle);
	}
	return;
}

/******************************************************************************
 *
 * stopRecordNotify -- 
 *
 * This function is called when the metadata stops a recording 
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording or playback
 *
 * OUTPUTS
 *		returns			none
 *
 *		Detection context is freed
 *
 ******************************************************************************/
static void stopRecordNotify	(META_CONTEXT			contextHandle)
{
	DETECTION_CONTEXT		   *pContext;
	META_STATUS					status;
	XSTATUS						raspStatus;
	MASTER_CONTEXT_INFO			masterConInfo;

	/*	get master context info - 
		to extract the action type for this context */
	status = MetaUtlGetMasterContextInfo(
										contextHandle, 
										XTRUE, 
										&masterConInfo);

	if(status == META_SUCCESS)
	{
		/* if progressive download - no un-configuration is needed here */
		if	(	(masterConInfo.actionType == META_ACTION_TYPE_PDL)
			||	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING))
		{		
			return;
		}
	}
	else
	{
		return;
	}

/*TBD Ronni - check if ptss are supported and return otherwise!!!*/
	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getContextByMeta(contextHandle, &pContext)) != META_SUCCESS )
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_aud stopNotify failed on context %#x", contextHandle);
		return;
	}
	if(pContext->contextHandle != contextHandle)
	{
		META_PRINT_1  (moduleDebug, "meta_aud stopNotify: Not active for Context %#x", contextHandle);
		return;
	}

	raspStatus = RaspRemoveTpPayloadPidFilter(
									pContext->raspHighConHandle, 
									(XUSHORT)(pContext->audioPid), 
									RASP_PAYLOAD_PES_EVENT_PTS,
									0);

	if (raspStatus != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_aud stopNotify: RaspRemovePidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_aud stopNotify: call to release the rasp handle. xCon = %u, mdiCon = %u, raspCon = %u .",
				  pContext->connectionHandle,
				  pContext->contextHandle,
				  pContext->raspHighConHandle);

	if ((status = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_aud stopRecordNotify: MetaRaspRelRaspHighConHandle(con=%#x) returned status %u!",
					  contextHandle,
					  status);
		return;
	}
	
	pContext->contextHandle		= META_NULL_HANDLE;	
	pContext->raspHighConHandle = RASP_NULL_HANDLE;
	pContext->audioPid			= META_INVALID_PID;	 

	META_PRINT_1  (moduleDebug, "meta_aud stopNotify stopped record on context %#x", contextHandle);

	return;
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
	DETECTION_CONTEXT		   *pContext;
	XULONG						ptsEvent;
	XULONG						firstRecordedPktEvent;
	META_STATUS					metaStatus;
	int						   	status;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
#endif
			

	META_PRINT_6(audioDebug, 
				"Payload Queue Event: pesEventDescriptor=%#x, esEventDescriptor=%#x,"
				"pid=%#x, pkt=%s, pts=%s, time=%s",
				pMetaRaspPayloadEvent->pesEventDescriptor,
				pMetaRaspPayloadEvent->esEventDescriptor,
				pMetaRaspPayloadEvent->pid,
				MetaUtlXi64ToHex(pMetaRaspPayloadEvent->packetNumber, hex64Buffer),
				MetaUtlXi64ToHex(pMetaRaspPayloadEvent->pts, hex64Buffer2),
				MetaUtlXi64ToHex(pMetaRaspPayloadEvent->time, hex64Buffer3));

	metaStatus = META_SUCCESS;
	status = 0;
	ptsEvent = 0U;
	firstRecordedPktEvent = 0U;

	/*
	 Get the detection context using the Metadata context
	 */
	if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS)
	{
		META_PRINT_0(META_MESSAGE_ERROR,"getContextByMeta(contextHandle, &pContext ) != META_SUCCESS");
	}
	else if(pContext->contextHandle != contextHandle)
	{
		if(pContext->contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_2(META_MESSAGE_ERROR,
						"pContext->contextHandle=%#x != contextHandle=%#x",
						pContext->contextHandle,
						contextHandle);
		}
	}
	else if(pContext->raspHighConHandle == (XULONG)RASP_NULL_HANDLE)
	{
		if(pContext->contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_0(META_MESSAGE_ERROR,"pContext->raspHighConHandle == RASP_NULL_HANDLE");
		}
	}
	else
	{
		/*Check whether this is an event for us */
		if (pMetaRaspPayloadEvent->pid != pContext->audioPid)
		{
			META_PRINT_2(moduleDebug,
						"pMetaRaspPayloadEvent->pid=%#x != pContext->audioPid=%#x",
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
			META_PRINT_1(audioDebug, 
						"con=%#x: Got ptsEvent, calling meta_ind to save if it is time to save one",
						pContext->contextHandle);

			if (ptsEvent != 0U)
			{
				pContext->lastPts = pMetaRaspPayloadEvent->pts;
			}

			metaStatus = MetaIndexRaspEvent(pContext->contextHandle, 
											pMetaRaspPayloadEvent->time, 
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
				META_PRINT_1(META_MESSAGE_ERROR, 
							"con=%#x: MetaIndexRaspEvent failed, didn't save an entry!",
							pContext->contextHandle);
			}
		}

		if(	    (ptsEvent == 0U)
			&& 	(firstRecordedPktEvent == 0U)
		  )
		{
	        META_PRINT_2(META_MESSAGE_ERROR,
                        "Got unexpected event pesEventDescriptor=%#x, esEventDescriptor=%#x",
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
	DETECTION_CONTEXT		   *pContext;
	int							status;

	status = 0;

	/*
	Get the detection context using the Metadata context
	*/
	if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS)
	{
		META_PRINT_0(META_MESSAGE_ERROR,"getContextByMeta(contextHandle, &pContext ) != META_SUCCESS");
	}
	else if(pContext->contextHandle != contextHandle)
	{
		if(pContext->contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_2(META_MESSAGE_ERROR,
				"pContext->contextHandle=%#x != contextHandle=%#x",
				pContext->contextHandle,
				contextHandle);
		}
	}
	else if(pContext->raspHighConHandle == (XULONG)RASP_NULL_HANDLE)
	{
		if(pContext->contextHandle != META_NULL_HANDLE)
		{
			META_PRINT_0(META_MESSAGE_ERROR,"pContext->raspHighConHandle == RASP_NULL_HANDLE");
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

	DETECTION_CONTEXT		   *pContext;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_STATUS                 status;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fullStat);
	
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
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_aud MetaAudStat failed on context %#x", contextHandle);
		return(META_FAILURE);
	}

	if(pContext->contextHandle != contextHandle)
	{
		return(META_SUCCESS);
	}

	return(META_SUCCESS);
}
#endif
