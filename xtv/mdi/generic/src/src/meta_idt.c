/******************************************************************************
 *
 * meta_idt.c -- Meta Manager ATSC I/P-Frame detection source file
 *
 * This file contains the source code that implements the Meta Manager's I/P-Frame
 * detection facility for ATSC streams.
 *
 * The detection is based on a Indexer events
 * 
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *                   date: 24/06/05 
 *					 
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_idt.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stddef.h>
#include <string.h>
#include "rasp_hil.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_rsp.h"
#include "meta_sup.h"
#include "meta_idt.h"
#include "meta_stb.h"

/******************** TYPE DEFINITIONS ****************************************/

#define REQUESTED_INDEXER_EVENT	\
	(COMMON_RASP_INDEXER_EVENT_I_FRAME | COMMON_RASP_INDEXER_EVENT_P_FRAME | COMMON_RASP_INDEXER_EVENT_B_FRAME | COMMON_RASP_INDEXER_EVENT_SEQUENCE )
 
#define  DETECTION_DELAY   3000  

typedef enum _EVENT_TYPE
{
	P_FRAME = 0,
    I_FRAME,
	B_FRAME,
	SEQ_HEAD
}EVENT_TYPE;

#ifndef META_NON_DEBUG
char *EVENT_TYPE_STR[] =
{
	"P_FRAME",
	"I_FRAME",
	"B_FRAME",
	"SEQUENCE_HEADER"
};
#endif
/*
  Frame type
*/

typedef struct _FRAME_DESC
{
	META_PACKET_NUM		start;			/* Starting packet of the frame*/
	XULONG       		size;			/* Size of frame in packets */
	META_TIME			time;			/* The time of the frame */
	EVENT_TYPE          type;           /* The frame type : I or P */
} FRAME_DESC;

/*
define the several states of the state machine
*/

typedef enum _DETECTION_STATE
{
	DETECTION_STATE_IDLE,
	DETECTION_STATE_WAITING_FOR_RELEVANT_EVENT,
	DETECTION_STATE_WAITING_FOR_ANY_EVENT,
	DETECTION_STATE_WAITING_FOR_I_FRAME,
	DETECTION_STATE_TIME_BASED_INDEXING
}DETECTION_STATE;

#ifndef META_NON_DEBUG
static char *DETECTION_STATE_STR[] = 
{
	"IDLE",
	"WAITING_FOR_RELEVANT_EVENT",
	"WAITING_FOR_ANY_EVENT",
	"WAITING_FOR_I_FRAME",
	"TIME_BASED_INDEXING"
};
#endif
/*
  Define the several events of the state machine	
*/

typedef enum _DETECTION_EVENT
{
	DETECTION_EVENT_STOP_NOTIFY,
	DETECTION_EVENT_START_NOTIFY,
	DETECTION_EVENT_DELAY,
	DETECTION_EVENT_SEQ_HEADER,
	DETECTION_EVENT_IFRAME,
	DETECTION_EVENT_PFRAME,
	DETECTION_EVENT_BFRAME,
	DETECTION_EVENT_OTHER
}DETECTION_EVENT;

#ifndef META_NON_DEBUG
static char *DETECTION_EVENT_STR[] = 
{
	"STOP_NOTIFY_EVENT",
	"START_NOTIFY_EVENT",
	"DELAY_EVENT",
	"SEQ_HEADER_EVENT",
	"IFRAME_EVENT",
	"PFRAME_EVENT",
	"BFRAME_EVENT",
	"OTHER_EVENT"
};
#endif
/*
   Entire detection context
 */

typedef struct _DETECTION_CONTEXT
{
	META_CONTEXT		contextHandle;		/* Metadata context */
	XCONNECTION			connectionHandle;	/* Xconnection */
	RASP_HIGH_CONTEXT   raspHighConHandle;  /* Rasp High Context Handle */
	META_PID			videoPid;			/* PID to filter for PUSI, RAI and ESPI events */
	XULONG              numDetectedIframe;    /* the number of detected I-Frames */
	XULONG              numDetectedPframe;    /* the number of detected P-Frames */
	XULONG              numDetectedBframe;    /* the number of detected B-Frames */
	XULONG              numDetectedSeqHead;   /* the number of detected Sequence header's */ 
	XULONG              numRecordedIframe;    /* the number of recorded I-Frames(which doesn't follow sequence header) */
	XULONG              numRecordedPframe;    /* the number of recorded P-Frames */
	XULONG              numRecordedBframe;    /* the number of recorded B-Frames */
	XULONG              numRecordedSeqHead;   /* the number of recorded (IFrame which follows) Sequence header's */
	FRAME_DESC          detectedFrame;      
	META_TIME           lastEventTime;        /* The time of the last event which occured */
	META_PACKET_NUM     lastEventPacket;      /* The packet number of the last event which occured */
	DETECTION_STATE     detectionState;       /* The current state in the state machine */ 
	XBOOL				isFirstRecorded;			/* first i frame was specially debugged */
} DETECTION_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startNotify (META_CONTEXT           contextHandle,                                    
						 XCONNECTION            connectionHandle,
						 META_FILE_DIR			src_url);

static void stopNotify	(META_CONTEXT			contextHandle);

static int raspNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_EVENT   *pMetaRaspEvent);

static META_STATUS setState (DETECTION_CONTEXT   *pContext,
							 DETECTION_STATE      state); 

static META_STATUS initFrame (DETECTION_CONTEXT   *pContext,
							   META_PACKET_NUM      packetNum,
							   META_TIME            packetTime,
							   EVENT_TYPE           frameType,
							   unsigned long        size);

static META_STATUS setLastEventTime (DETECTION_CONTEXT   *pContext,
							         META_TIME            packetTime);

static META_STATUS setLastEventPacket (DETECTION_CONTEXT   *pContext,
							           META_PACKET_NUM      packetNumber);

static META_STATUS resetDetectionContext (DETECTION_CONTEXT   *pContext);
							              
static XULONG  computeSize(META_PACKET_NUM  firstPacket, META_PACKET_NUM  secondPacket);

static META_STATUS incrementCounter(XULONG *pCountFrame); 

static META_STATUS detectFSM (DETECTION_CONTEXT             *pContext,
                              const META_RASP_EVENT         *pMetaRaspEvent,
							  DETECTION_EVENT               detectedEvent);
 
static META_STATUS recordFrame (DETECTION_CONTEXT  *pContext,
                                 FRAME_DESC          frame);

static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext);

/******************** MODULE-LEVEL DATA ***************************************/
/*
  moduleDebug may be set to 0, at run time, to suppress printing of debug
  messages from this module.
*/
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

static DETECTION_CONTEXT		DetectContext[META_MAX_CONTEXTS];

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaIFrameATSCInit	(void)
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
		pContext->contextHandle = META_NULL_HANDLE;
		pContext->detectionState = DETECTION_STATE_IDLE;
	} 

	/* 
	  Register for notification of record start and stop, and for notification
	  of RASP events.
	 */
	if ((status = MetaRegAppRecordNotify(startNotify, stopNotify)) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = MetaRaspRegEventNotify(raspNotify)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
} 

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * startNotify -- Starts an I/P-Frame detection recording session
 *
 * This function is called when the metadata starts a recording and needs
 * I/P-Frame detection indecies
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording or playback
 *		connectionHandle	X-Connection for the Record/Play
 *		src_url				source of data
 *
 * OUTPUTS
 *		none
 *		
 *		Detection context is initialized
 *
 ******************************************************************************/
static void startNotify	(META_CONTEXT			contextHandle,
						 XCONNECTION			connectionHandle,
						 META_FILE_DIR			src_url)
{
	DETECTION_CONTEXT			   *pContext;
	META_STATUS						metaStatus;
	XSTATUS							raspStatus;
	META_TRANSPORT_STREAM_TYPE		tsType;
	META_ENCODING_STREAM_TYPE		encType;
	META_STREAM_PROPERTIES          properties;
	XBOOL							needStartStopSem = XFALSE;
	MASTER_CONTEXT_INFO				masterConInfo;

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

		/* if broadcast download - no configuration is needed here */
		if (!META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		{
			return;
		}
	}
	else
	{
		return;
	}

	/* Check out if the stream type (encoding and transport) is appropriate */
	if( (metaStatus=MetaMwGetTransportStreamType (contextHandle, &tsType)) != META_SUCCESS || 
		(tsType == META_TRANSPORT_STREAM_UNDEF))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_idt startNotify: Transport Stream unknown!");
		return;
	} 

	if( (metaStatus=MetaMwGetEncodingStreamType (contextHandle, &encType)) != META_SUCCESS || 
		(encType == META_ENCODING_STREAM_UNDEF))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_idt startNotify: Encoding Stream unknown!");
		return;
	} 

	if( (metaStatus=MetaMwGetStreamProperties (contextHandle, &properties)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt startNotify : MetaMwGetStreamProperties returned status = %u.",
			metaStatus);
		return;
	} 

#ifdef XHN_DEMO
	if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_MPEG2) )
	{
		META_PRINT_0  (moduleDebug, "meta_idt startNotify: Irrelevant stream.");		
		return;
	}
#else
	/* If meta_ifd also compiled , add into its start notify function the condition that's not clear */
	if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_MPEG2) ||
		(properties != META_STREAM_PROPERTIES_ALWAYS_CLEAR) )
	{
		META_PRINT_0  (moduleDebug, "meta_idt startNotify: Irrelevant stream.");		
		return;
	}
#endif


	/*If it's a relevant stream , get a context*/
	if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS)
	{
		return;
	}

	/*
	  Set PUSI filter for video Pid
	 */
	if (((metaStatus = MetaMwGetPid(contextHandle, META_VIDEO_PID, &pContext->videoPid)) != META_SUCCESS) ||
		(pContext->videoPid == META_INVALID_PID))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_idt startNotify: Video PID unknown!");
		return;
	}

	META_PRINT_2  (moduleDebug, "meta_idt startNotify: call to get a rasp handle. xCon = %u, mdiCon = %u .",
				  connectionHandle,
				  contextHandle);

	if ((metaStatus = MetaRaspGetRaspHighConHandle(connectionHandle, contextHandle, needStartStopSem, &pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_idt startNotify: MetaRaspGetRaspHighConHandle(con=%#x) returned status %u!",
					  contextHandle,
					  metaStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_idt startRecordNotify: call to add pid filter. xCon = %u, mdi con = %u, rasp con = %u.",
				  connectionHandle,
				  contextHandle,
				  pContext->raspHighConHandle);

	if((raspStatus = RaspAddPidFilter(pContext->raspHighConHandle, pContext->videoPid, REQUESTED_INDEXER_EVENT ,INDEXER_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt startNotify: RaspAddPidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	META_PRINT_2  (moduleDebug, "meta_idt startNotify: Record context %#x, video PID %u",
				  contextHandle,
				  pContext->videoPid);
	
	pContext->contextHandle			= contextHandle;
	pContext->connectionHandle		= connectionHandle;
	pContext->numDetectedSeqHead	= 0;
	pContext->numDetectedIframe		= 0;
	pContext->numDetectedPframe		= 0;
	pContext->numDetectedBframe		= 0;
	pContext->numRecordedSeqHead	= 0;
	pContext->numRecordedIframe		= 0;
	pContext->numRecordedPframe		= 0;
	pContext->numRecordedBframe		= 0;
	
	pContext->detectionState = DETECTION_STATE_WAITING_FOR_RELEVANT_EVENT;

	MetaUtlSetInvalidUI64(&pContext->lastEventPacket);
	MetaUtlSetInvalidUI64(&pContext->lastEventTime);
	pContext->isFirstRecorded = XFALSE;

	return;
}

/******************************************************************************
 *
 * stopNotify -- Stops an I-Frame detection recording session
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
static void stopNotify	(META_CONTEXT			contextHandle)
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
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return;
		}

		/* if broadcast download - no configuration is needed here */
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

	/*
	  Get the Context, returning failure on error.
	 */

	if ((status = getContextByMeta(contextHandle, &pContext)) != META_SUCCESS )
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt stopNotify failed on context %#x", contextHandle);
		return;
	}

	if(pContext->contextHandle != contextHandle)
	{
		META_PRINT_1  (moduleDebug, "meta_idt stopNotify failed on context %#x", contextHandle);
		return;
	}

	if((raspStatus = RaspRemovePidFilter(pContext->raspHighConHandle, 
										 pContext->videoPid, 
										 REQUESTED_INDEXER_EVENT,
										 INDEXER_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt stopNotify: RaspRemovePidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_idt stopNotify: call to release the rasp handle. xCon = %u, mdiCon = %u, raspCon = %u.",
				  pContext->connectionHandle,
				  pContext->contextHandle,
				  pContext->raspHighConHandle);

	if ((status = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_idt stopNotify: MetaRaspRelRaspHighConHandle(con=%#x) returned status %u!",
					  contextHandle,
					  status);
		return;
	}

	META_PRINT_1  (moduleDebug, "meta_idt stopNotify Stopping record on context %#x", contextHandle);

	detectFSM(pContext, NULL, DETECTION_EVENT_STOP_NOTIFY);
	
	return;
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
	DETECTION_CONTEXT		   *pContext;
	
	XI64	                    delay64;
	long	                    empty;
	XULONG                      delay;
	META_TIME                   timeEvent;
	int                        iFrameEvent;
	int                        pFrameEvent;
	int                        bFrameEvent;
	int                        seqHeadEvent;
	
	int                        contentBasedIndexing;

	/* Check if it's the desired event type */
	if(pMetaRaspEvent->event_type != INDEXER_EVENT_TYPE)
	{
		return(0);
	}	

	/*
	 Get the detection context using the Metadata context
	 */
	if (getContextByMeta(contextHandle, &pContext ) != META_SUCCESS ||
		pContext->contextHandle != contextHandle)
	{
		return(0);
	}

	/*Check whether this is an event for us */
	if (pMetaRaspEvent->pid != pContext->videoPid)
	{
		iFrameEvent = 0;
		pFrameEvent = 0;
		bFrameEvent = 0;
		seqHeadEvent = 0;

	}
	else
	{
		iFrameEvent = (pMetaRaspEvent->eventDescriptor & COMMON_RASP_INDEXER_EVENT_I_FRAME);
		pFrameEvent = (pMetaRaspEvent->eventDescriptor & COMMON_RASP_INDEXER_EVENT_P_FRAME);
		bFrameEvent = (pMetaRaspEvent->eventDescriptor & COMMON_RASP_INDEXER_EVENT_B_FRAME);
		seqHeadEvent = (pMetaRaspEvent->eventDescriptor & COMMON_RASP_INDEXER_EVENT_SEQUENCE);	
	}
	if (seqHeadEvent)
	{
		contentBasedIndexing = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_SEQ_HEADER);
	}
	if(iFrameEvent)
	{
		contentBasedIndexing = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_IFRAME);
	}
	if (pFrameEvent)
	{
		contentBasedIndexing = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_PFRAME);
	}
	if (bFrameEvent)
	{
		contentBasedIndexing = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_BFRAME);
	}
	if(!seqHeadEvent && !iFrameEvent && !pFrameEvent && !bFrameEvent)
	{
		if(!MetaUtlTestInvalidUI64(&(pContext->lastEventTime)))
		{
			/* Check if the time exceeded without Time code event or BB event */
			timeEvent = pMetaRaspEvent->time;
			XI64Sub(&delay64,&timeEvent,&(pContext->lastEventTime));
			XI64GetLong(&delay64, &empty, &delay);
			if (delay > DETECTION_DELAY)
			{
                contentBasedIndexing = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_DELAY);
			}
			else
			{
                contentBasedIndexing = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_OTHER);
			}
		}
		else
		{
			contentBasedIndexing = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_OTHER);
		}
	}
	return(contentBasedIndexing);
}

/******************************************************************************
 *
 * detectFSM -- detect an I-Frame
 *
 * This function is in charge of the frames detection procedure . 
 * This is the implementation of the state machine .
 * 
 * INPUTS
 *		pContext		-> the Detection Context 
 *		pMetaRaspEvent  -> the event descriptor 
 *		detectecEvent      the event that was detected 
 *
 * OUTPUTS
 *		returns			True  if we are performing content based indexing
 *							   (frames detection),	
 *						false if we aren't (time based)
 *
 ******************************************************************************/
static META_STATUS detectFSM (DETECTION_CONTEXT             *pContext,
                              const META_RASP_EVENT         *pMetaRaspEvent,
							  DETECTION_EVENT               detectedEvent)
{
	/*If we are performing I-Frame detection status = 1 otherwise status=0 */
	int status = 1;

	META_PRINT_3  (moduleDebug, "meta_idt detectFSM(con=%#x): state = %s, detected event = %s.",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_EVENT_STR[detectedEvent]);

	switch (pContext->detectionState)
	{
		case DETECTION_STATE_WAITING_FOR_RELEVANT_EVENT:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_SEQ_HEADER:
				{
					/*
					   The I-Frame begins with the sequence header so we initialize 
					   the packet number and time parameters of the I-frame with the sequence header ones.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,SEQ_HEAD,0);
					
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					/*increment the counter of the detected sequence header */
                    incrementCounter(&(pContext->numDetectedSeqHead));

					setState(pContext,DETECTION_STATE_WAITING_FOR_I_FRAME);
					
					break;
				}
				case DETECTION_EVENT_IFRAME:
				{
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,I_FRAME,0);
					
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					/*increment the counter of the detected IFrame w/o sequence header */
                    incrementCounter(&(pContext->numDetectedIframe));

					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);
					
					break;
				}
				case DETECTION_EVENT_PFRAME:
				{
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,P_FRAME,0);
					
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					/*increment the counter of the detected P-frames */
                    incrementCounter(&(pContext->numDetectedPframe));

					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);
					
					break;
				}
				case DETECTION_EVENT_BFRAME :
				{
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber); 

					/*increment the counter of the detected B-Frames */
                    incrementCounter(&(pContext->numDetectedBframe));

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					
					setState(pContext,DETECTION_STATE_IDLE);
					resetDetectionContext(pContext);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_DELAY :
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);
					
					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);
					
					status = 0;
					break;
				}
				case DETECTION_EVENT_OTHER :
				{
					break;
				}
				default:
				{	
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, unexpected event .",
					  DETECTION_STATE_STR[pContext->detectionState]);
										  
					break;
				}
			}
			break;
		}
	
		case DETECTION_STATE_WAITING_FOR_ANY_EVENT:		
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_SEQ_HEADER:
				{
					/*
					  Set the size of the current detected frame and record it.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,SEQ_HEAD,computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber));
					recordFrame(pContext,pContext->detectedFrame);

					/*
					   The new I-Frame begins with the sequence header so we initialize 
					   the packet number and time parameters of the new I-frame with the sequence header ones.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,SEQ_HEAD,0);
					
					/* Increment the counter of the detected sequence header's*/
					incrementCounter(&(pContext->numDetectedSeqHead));

					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					setState(pContext,DETECTION_STATE_WAITING_FOR_I_FRAME);
					
					break;
				}
				case DETECTION_EVENT_IFRAME:
				{
					/*
					  Set the size of the current detected frame and record it.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,SEQ_HEAD,computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber));
					recordFrame(pContext, pContext->detectedFrame);

					/*
					   The I-Frame begins with the sequence header so we initialize 
					   the packet number and time parameters of the I-frame with the sequence header ones.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,I_FRAME,0);

					/* Increment the counter of the detected I-frames w/o sequence header */
					incrementCounter(&(pContext->numDetectedIframe));
					
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);
					
					break;
				}
				case DETECTION_EVENT_PFRAME:
				{
					
					/*
					  Set the size of the current detected frame and record it.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,SEQ_HEAD,computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber));
					recordFrame(pContext, pContext->detectedFrame);

					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,P_FRAME,0);
					
					/* Increment the counter of the detected P-frames*/
					incrementCounter(&(pContext->numDetectedPframe));

					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);
					
					break;
				}
				case DETECTION_EVENT_BFRAME :
				{
					/*
					  Set the size of the current detected frame and record it.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,SEQ_HEAD,computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber));
					recordFrame(pContext, pContext->detectedFrame);
					
					/* Increment the counter of the detected B-Frames*/
					incrementCounter(&(pContext->numDetectedBframe));

					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);

					setState(pContext,DETECTION_STATE_WAITING_FOR_RELEVANT_EVENT);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					
					setState(pContext,DETECTION_STATE_IDLE);
					resetDetectionContext(pContext);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_DELAY :
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);
					
					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);
					
					status = 0;
					break;
				}
				case DETECTION_EVENT_OTHER :
				{
					break;
				}
				default:
				{	
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, unexpected event .",
					  DETECTION_STATE_STR[pContext->detectionState]);
										  
					break;
				}
			}
			break;
		}
		
		case DETECTION_STATE_WAITING_FOR_I_FRAME:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_SEQ_HEADER:
				{
					/*
					   The new I-Frame begins with the sequence header so we initialize 
					   the packet number and time parameters of the new I-frame with the sequence header ones.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,SEQ_HEAD,0);
					
					/* Increment the counter of the detected sequence header's*/
					incrementCounter(&(pContext->numDetectedSeqHead));

					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					META_PRINT_2  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, unexpected event: %s .",
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_EVENT_STR[detectedEvent]);
					
					break;
				}
				case DETECTION_EVENT_IFRAME:
				{
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					/*
					   don't increment the number of detected I-frames since this is 
					   a I-frame with sequence header.	
					*/

					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);
					
					break;
				}
				case DETECTION_EVENT_PFRAME:
				{
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					META_PRINT_2  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, unexpected event: %s .",
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_EVENT_STR[detectedEvent]);

					incrementCounter(&(pContext->numDetectedPframe));

					setState(pContext,DETECTION_STATE_WAITING_FOR_RELEVANT_EVENT);
					
					break;
				}
				case DETECTION_EVENT_BFRAME :
				{
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					META_PRINT_2  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, unexpected event: %s .",
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_EVENT_STR[detectedEvent]);

					incrementCounter(&(pContext->numDetectedBframe));

					setState(pContext,DETECTION_STATE_WAITING_FOR_RELEVANT_EVENT);
										
					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					
					setState(pContext,DETECTION_STATE_IDLE);
					resetDetectionContext(pContext);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_DELAY :
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);
					
					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);
					
					status = 0;
					break;
				}
				case DETECTION_EVENT_OTHER :
				{
					break;
				}
				default:
				{	
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, unexpected event .",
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
				case DETECTION_EVENT_SEQ_HEADER:
				{
					/*
					   The new I-Frame begins with the sequence header so we initialize 
					   the packet number and time parameters of the new I-frame with the sequence header ones.
					*/
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,SEQ_HEAD,0);
					
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					incrementCounter(&(pContext->numDetectedSeqHead));

					setState(pContext,DETECTION_STATE_WAITING_FOR_I_FRAME);
					
					break;
				}
				case DETECTION_EVENT_IFRAME:
				{
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,I_FRAME,0);
					
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);

					incrementCounter(&(pContext->numDetectedIframe));

					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);
					
					break;
				}
				case DETECTION_EVENT_PFRAME:
				{
					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,P_FRAME,0);
					
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);

					incrementCounter(&(pContext->numDetectedPframe));
					
					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);
					
					break;
				}
				case DETECTION_EVENT_BFRAME :
				{
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					incrementCounter(&(pContext->numDetectedBframe));

					setState(pContext,DETECTION_STATE_WAITING_FOR_RELEVANT_EVENT);
										
					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					setState(pContext,DETECTION_STATE_IDLE);
					resetDetectionContext(pContext);
				
					status = 0;
					break;
				}
				case DETECTION_EVENT_DELAY :
				{
					status = 0;
					break;
				}
				case DETECTION_EVENT_OTHER :
				{
					break;
				}
				default:
				{	
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt detectFSM : state = %s, unexpected event .",
					  DETECTION_STATE_STR[pContext->detectionState]);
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
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS setState (DETECTION_CONTEXT   *pContext,
							 DETECTION_STATE      state)
{
	META_PRINT_3  (moduleDebug, "meta_idt setState(con=%#x): The FSM passed from %s to %s",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_STATE_STR[state]);
	
	pContext->detectionState = state ;
	
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * initFrame-- initializes the parameters  of the detected frame
 *
 * This function receives the detection context and the parameters of the frame
 * to set.
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		packetNum       the first packet number of the frame
 *		packetTime      the first packet time of the frame
 *		size            the size of the frame	
 *
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS initFrame (DETECTION_CONTEXT   *pContext,
							   META_PACKET_NUM      packetNum,
							   META_TIME            packetTime,
							   EVENT_TYPE           frameType,
							   unsigned long        size)
{
	/*
		If the frame just appears it isn't possible to know its length
		but the other fields can be set.
	*/
	if(!size)
	{
		pContext->detectedFrame.start = packetNum;
		pContext->detectedFrame.time = packetTime;
		pContext->detectedFrame.type = frameType;
	}
	/*
		If the frame length is known, it's its end and so 
		the other parameters have already been set.
	*/
	else
	{
		pContext->detectedFrame.size = size;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * setLastEventTime-- update the time value of the last event
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		packetTime      the time of the last received event
 *
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS setLastEventTime (DETECTION_CONTEXT   *pContext,
									 META_TIME            packetTime)

{
	pContext->lastEventTime = packetTime;
	return(META_SUCCESS);
}

/***********************************************************************************
 *
 * setLastEventPacket-- update the packet number of the last (Time Code or BB) event
 *
 * INPUTS
 *		pContext		  -> the Detection Context 
 *		packetNumber      the packet number of the last received event
 *
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ************************************************************************************/
static META_STATUS setLastEventPacket (DETECTION_CONTEXT   *pContext,
									   META_PACKET_NUM      packetNumber)

{
	pContext->lastEventPacket = packetNumber;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * resetDetectionContext-- reset the detection context
 *
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS resetDetectionContext (DETECTION_CONTEXT   *pContext)
{
	pContext->contextHandle = META_NULL_HANDLE;		    
	return(META_SUCCESS);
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
 * incrementCounter -- increment the specified counter
 *
 *
 * INPUTS
 *		pCountFrame     -> to the counter to increment
 *		
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS incrementCounter(XULONG *pCountFrame)
{
	(*pCountFrame)++;

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * recordFrame -- record a Frame
 *
 * 
 * INPUTS
 *		pContext		-> the Detection Context 
 *		frame          -> the frame descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS recordFrame (DETECTION_CONTEXT  *pContext,
                                  FRAME_DESC         frame)
{
	META_STATUS             status = META_SUCCESS;
	META_PACKET_NUM         zeroPacket;
    META_TIME               zeroTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	META_ENTRY_TYPE         entryType;
	XULONG                  *pCountFrame;
	
	META_PRINT_5  (moduleDebug, "meta_idt recordFrame(con=%#x):frame type=%s time=%s, pkt=%s, size=%d",
					  pContext->contextHandle,
					  EVENT_TYPE_STR[frame.type],
					  MetaUtlXi64ToHex(frame.time,hex64Buffer),
					  MetaUtlXi64ToHex(frame.start,hex64Buffer2),
					  frame.size);
	
	if (frame.type == SEQ_HEAD)
	{
		entryType = (META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT);
		pCountFrame = &(pContext->numRecordedSeqHead);
	}
	else if (frame.type  == I_FRAME)
	{
		entryType = META_ENTRY_TYPE_IFRAME;
		pCountFrame = &(pContext->numRecordedIframe);
	}
	else
	{
		entryType  = META_ENTRY_TYPE_PFRAME;
		pCountFrame = &(pContext->numRecordedPframe);
	}

	/* Check if this is the first frame being recorded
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
         if ( !(XI64Equal0(&frame.start)) )
         {
             /* create zero time and packet, and index first time entry */
             XI64SetLong(&zeroTime, 0, 0);
             XI64SetLong(&zeroPacket, 0, 0);

             if (MetaIndexRecordEntry (pContext->contextHandle,
                                       zeroTime,
                                       zeroPacket,
                                       META_ENTRY_TYPE_TIME,
                                       0) != META_SUCCESS)
            {
                META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt recordFrame(con=%#x): failed to record the first event.",
                              pContext->contextHandle);
            }
         } /* first entry packet is different then zero */

#ifdef META_SPECIAL
	if ((pContext->isFirstRecorded == XFALSE) && (entryType = META_ENTRY_TYPE_IFRAME))
	{
		MetaDebug(pContext->connectionHandle, E_DSN_RASP_EVENT_FRAME, &frame.start, frame.type);
	}
#endif

         /* flag that first entry was recorded */
         pContext->isFirstRecorded = XTRUE;
    } /* handle first index entry */

	if ((status = MetaIndexRecordEntry (pContext->contextHandle, frame.time, frame.start, entryType,
     									   frame.size)) == META_SUCCESS)
	{
        incrementCounter(pCountFrame);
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

/*===========================================================================*/
META_STATUS MetaIFrameATSCStat	(META_CONTEXT		contextHandle,
								 int				fullStat)
{
	DETECTION_CONTEXT		   *pContext;
	MASTER_CONTEXT_INFO		   masterConInfo;
	META_STATUS	               status;


	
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

		/* if broadcast download - should not print status */
		if (!META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		{
			return(META_SUCCESS);
		}
	}

	/*
	  Get the Context, returning failure on error.
	 */

	if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS )
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_idt MetaIFrameATSCStat failed on context %#x", contextHandle);
		return(META_FAILURE);
	}

	if(pContext->contextHandle != contextHandle)
	{
		return(META_SUCCESS);
	}
	
	META_PRINT_4  (moduleDebug, "meta_idt MetaIFrameATSCStat(con=%#x): video pid = %u, number of recorded IFrame with sequence header: %d / %d",
							  pContext->contextHandle,		
							  pContext->videoPid,			
							  pContext->numRecordedSeqHead ,        
							  pContext->numDetectedSeqHead);

	META_PRINT_4  (moduleDebug, "meta_idt MetaIFrameATSCStat(con=%#x): video pid = %u, number of recorded IFrame w/o sequence header: %d / %d",
							  pContext->contextHandle,		
							  pContext->videoPid,			
							  pContext->numRecordedIframe ,        
							  pContext->numDetectedIframe);

	META_PRINT_4  (moduleDebug, "meta_idt MetaIFrameATSCStat(con=%#x): video pid = %u, number of recorded PFrame: %d / %d",
							  pContext->contextHandle,		
							  pContext->videoPid,			
							  pContext->numRecordedPframe ,        
							  pContext->numDetectedPframe);

	META_PRINT_4  (moduleDebug, "meta_idt MetaIFrameATSCStat(con=%#x): video pid = %u, number of recorded BFrame: %d / %d",
							  pContext->contextHandle,		
							  pContext->videoPid,			
							  pContext->numRecordedBframe ,        
							  pContext->numDetectedBframe);

	return(META_SUCCESS);
}
