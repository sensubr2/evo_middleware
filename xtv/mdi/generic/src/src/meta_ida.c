/******************************************************************************
 *
 * meta_ida.c -- Meta Manager A3 (AVC encoding) I-Frame detection source file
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
 ******************************************************************************/


/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_ida.c"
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
#include "meta_ida.h"
#include "meta_stb.h"

/*
  Defines the delay in miliseconds that if it exceeded without detection of PUSI Packet, RAI packet,
  or ESPI packet we should fall back to time-based Index File generation.
*/

#define DETECTION_DELAY	3000

#define PAYLOAD_LENGTH  188
/*
	This is the maximal length of the AU_descriptor: there are 4 bytes of header
	one byte for the adaptation field length and one byte for the transport private data length .
	MAX_AU_LENGTH = 188 - 4 - 1 - 1 = 182
*/

#define MAX_AU_LENGTH 182

/******************** TYPE DEFINITIONS ****************************************/
typedef enum _EVENT_TYPE
{
	P_FRAME = 1,
    I_FRAME = 2,
	B_FRAME = 4,
	RAP = 8
}EVENT_TYPE;

/*
  Frame descriptor
*/

typedef struct _FRAME_DESC
{
	META_PACKET_NUM		start;			/* Starting packet of the frame*/
	XULONG       		size;			/* Size of frame in packets */
	META_TIME			time;			/* The time of the frame */
	EVENT_TYPE          type;           /* The frame type : I,P,B or RAP */
} FRAME_DESC;

/*
define the several states of the state machine
*/

typedef enum _DETECTION_STATE
{
	DETECTION_STATE_IDLE,
	DETECTION_STATE_WAITING_FOR_FIRST_PUSI,
	DETECTION_STATE_WAITING_FOR_RAI_OR_AU,
	DETECTION_STATE_WAITING_FOR_AU_OR_PUSI,
	DETECTION_STATE_WAITING_FOR_SECOND_PUSI,
	DETECTION_STATE_WAITING_FOR_ANY_EVENT,
	DETECTION_STATE_WAITING_FOR_THIRD_PUSI,
	DETECTION_STATE_TIME_BASED_INDEXING
} DETECTION_STATE;

#ifndef META_NON_DEBUG
static char *DETECTION_STATE_STR[] =
{
	"IDLE",
	"WAITING_FOR_FIRST_PUSI",
	"WAITING_FOR_RAI_OR_AU",
	"WAITING_FOR_AU_OR_PUSI",
	"WAITING_FOR_SECOND_PUSI",
	"WAITING_FOR_ANY_EVENT",
	"WAITING_FOR_THIRD_PUSI",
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
	DETECTION_EVENT_PUSI,
	DETECTION_EVENT_RAI,
	DETECTION_EVENT_AU_DESC,
	DETECTION_EVENT_OTHER
} DETECTION_EVENT;


#ifndef META_NON_DEBUG
static char *DETECTION_EVENT_STR[] =
{
	"STOP_NOTIFY_EVENT",
	"START_NOTIFY_EVENT",
	"DELAY_EVENT",
	"PUSI_EVENT",
	"RAI_EVENT",
	"AU_DESC_EVENT",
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
	XULONG              numDetectedRAP;       /* the number of detected Random Access Point */

	XULONG              numRecordedIframe;    /* the number of recorded I-Frames(which doesn't follow sequence header) */
	XULONG              numRecordedPframe;    /* the number of recorded P-Frames */
	XULONG              numRecordedBframe;    /* the number of recorded B-Frames */
	XULONG              numRecordedRAP;       /* the number of recorded Random Access Point */

	/*for testimg only*/
	XULONG              numRAI;

	FRAME_DESC          detectedFrame;

	META_TIME           lastRecFrameTime;  /* The time of the last recorded frame in the index file */

	META_PACKET_NUM		lastPusiPacket;			/* the last PUSI packet number*/
	META_TIME			lastPusiTime;			/* the last PUSI time */

	DETECTION_STATE     detectionState;       /* The current state in the state machine */

	int                 AU_DecriptorLength;   /* the real length of the Au descriptor */
	XUCHAR              AU_Descriptor[MAX_AU_LENGTH];

	XBOOL				isFirstRecorded;	/* first frame was specially debugged */
} DETECTION_CONTEXT;


/******************** LOCAL FUNCTION PROTOTYPES *******************************/


static void startNotify	(META_CONTEXT			contextHandle,
						 XCONNECTION			connectionHandle,
						 META_FILE_DIR			src_url);


static void stopNotify	(META_CONTEXT			contextHandle);


static int raspNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_EVENT   *pMetaRaspEvent);



static META_STATUS setState (DETECTION_CONTEXT   *pContext,
							 DETECTION_STATE      state);


static META_STATUS setFrame (DETECTION_CONTEXT   *pContext,
							   META_PACKET_NUM      packetNum,
							   META_TIME            packetTime);
static META_STATUS initFrameSize(DETECTION_CONTEXT   *pContext,
								 XULONG               size);



static META_STATUS resetDetectionContext (DETECTION_CONTEXT   *pContext);




static XULONG  computeSize(META_PACKET_NUM  firstPacket,
						   META_PACKET_NUM  secondPacket);



static META_STATUS setFrameType (DETECTION_CONTEXT   *pContext,
							     EVENT_TYPE     type);



static META_STATUS setLastRecordedFrameTime(DETECTION_CONTEXT *pContext,
											META_TIME          time);

static META_STATUS saveLastPusi (DETECTION_CONTEXT *pContext,
						     	 META_PACKET_NUM  pusiPacket,
						    	 META_TIME        pusiTime);


static META_STATUS recordFrame (DETECTION_CONTEXT  *pContext,
								FRAME_DESC         frame);



static META_STATUS detectFSM (DETECTION_CONTEXT             *pContext,
							  const META_RASP_EVENT         *pMetaRaspEvent,
                              DETECTION_EVENT               detectedEvent);


static META_STATUS parseAUdesc (DETECTION_CONTEXT   *pContext,
							    unsigned int payloadLength,
								const XUCHAR *pPacketPayload);


static int getAuPicStruct(DETECTION_CONTEXT   *pContext);


static EVENT_TYPE getAuCodingType(DETECTION_CONTEXT   *pContext);


static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext);





/******************** MODULE-LEVEL DATA ***************************************/

/*
  moduleDebug may be set to 0, at run time, to suppress printing of debug
  messages from this module.
  iframeDebug may be set to META_MESSAGE_DEBUG to print debug messages
  that we normally don't bother with.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		iframeDebug = 0;
#endif

static DETECTION_CONTEXT		DetectContext[META_MAX_CONTEXTS];



/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaIFrameA3Init	(void)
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
 * startNotify -- Starts an I-Frame detection recording session
 *
 * This function is called when the metadata starts a recording and needs
 * I-Frame detection indecies
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording or playback
 *		connectionHandle	X-Connection for the Record/Play
 *		src_url				platform-specific handle for opening files, or NULL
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
	DETECTION_CONTEXT		   *pContext;
	META_STATUS					metaStatus;
	XSTATUS						raspStatus;
	XBOOL                       needStartStopSem = XFALSE;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_TRANSPORT_STREAM_TYPE		tsType;
	META_ENCODING_STREAM_TYPE		encType;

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
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_ida startNotify: Transport Stream unknown!");
		return;
	}

	if( (metaStatus=MetaMwGetEncodingStreamType (contextHandle, &encType)) != META_SUCCESS ||
		(encType == META_ENCODING_STREAM_UNDEF))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_ida startNotify: Encoding Stream unknown!");
		return;
	}


	if( (tsType != META_TRANSPORT_STREAM_MPEG2) || ((encType != META_ENCODING_STREAM_AVC) && (encType != META_ENCODING_STREAM_HEVC)))
	{
		META_PRINT_0  (moduleDebug, "meta_ida startNotify: Irrelevant stream.");

		return;
	}

	/* If it's a relevant stream , get a context. */
	if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida startNotify failed on context %#x", contextHandle);
		return;
	}

	/*
	  Set PUSI and RAI filter for video Pid
	 */

	if (((metaStatus = MetaMwGetPid(contextHandle, META_VIDEO_PID, &pContext->videoPid)) != META_SUCCESS) ||
		(pContext->videoPid == META_INVALID_PID))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_ida startNotify: Video PID unknown!");
		return;
	}

	META_PRINT_2  (moduleDebug, "meta_ida startRecordNotify: call to get a rasp handle. xCon = %u, mdiCon = %u .",
				  connectionHandle,
				  contextHandle);

	if ((metaStatus = MetaRaspGetRaspHighConHandle(connectionHandle, contextHandle, needStartStopSem, &pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida startRecordNotify: MetaRaspGetRaspHighConHandle(con=%#x) returned status %u!",
					  contextHandle,
					  metaStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_ida startRecordNotify: call to add pid filter. rasp con = %u, mdi con = %u, rasp con = %u.",
				  connectionHandle,
				  contextHandle,
				  pContext->raspHighConHandle);

	if ((raspStatus = RaspAddPidFilter(pContext->raspHighConHandle, pContext->videoPid, ( COMMON_PAYLOAD_UNIT_START_INDICATOR |
		COMMON_RANDOM_ACCESS_INDICATOR ), RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida startNotify: RaspAddPidFilter for returned status = %u!",
					  raspStatus);
		return;
	}
	if ((raspStatus = RaspAddPidFilter(pContext->raspHighConHandle, pContext->videoPid, ( COMMON_TRANSPORT_PRIVATE_DATA_FLAG |
		 EVENT_MASK_PAYLOAD), RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida startNotify: RaspAddPidFilter for returned status = %u!",
					  raspStatus);
		return;
	}


	META_PRINT_2  (moduleDebug, "meta_ida startNotify: Record context %#x, video PID %u",
				  contextHandle,
				  pContext->videoPid);


	pContext->contextHandle		= contextHandle;
	pContext->connectionHandle	= connectionHandle;

	setState (pContext,DETECTION_STATE_WAITING_FOR_FIRST_PUSI);


    pContext->numDetectedIframe = 0;
	pContext->numDetectedPframe = 0;
	pContext->numDetectedBframe = 0;
	pContext->numDetectedRAP = 0;

	pContext->numRecordedIframe = 0;
	pContext->numRecordedPframe = 0;
	pContext->numRecordedBframe = 0;
	pContext->numRecordedRAP = 0;

	pContext->numRAI = 0;

	MetaUtlSetInvalidUI64(&pContext->lastPusiPacket);
	MetaUtlSetInvalidUI64(&pContext->lastPusiTime);

	XI64SetLong(&pContext->lastRecFrameTime, 0 ,0);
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

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getContextByMeta(contextHandle, &pContext)) != META_SUCCESS )
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida stopNotify failed on context %#x", contextHandle);
		return;
	}
	if(pContext->contextHandle != contextHandle)
	{
		META_PRINT_1  (moduleDebug, "meta_ida stopNotify: Not active for Context %#x", contextHandle);
		return;
	}

	if ((raspStatus = RaspRemovePidFilter(pContext->raspHighConHandle,
										  pContext->videoPid,
										  ( COMMON_PAYLOAD_UNIT_START_INDICATOR | COMMON_RANDOM_ACCESS_INDICATOR ),
										  RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida stopNotify: RaspRemovePidFilter for returned status = %u!",
					  raspStatus);
		return;
	}
	if ((raspStatus = RaspRemovePidFilter(pContext->raspHighConHandle,
										  pContext->videoPid,
										  ( COMMON_TRANSPORT_PRIVATE_DATA_FLAG | EVENT_MASK_PAYLOAD),
										  RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida stopNotify: RaspRemovePidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_ida stopNotify: call to release the rasp handle. xCon = %u, mdiCon = %u, raspCon = %u .",
				  pContext->connectionHandle,
				  pContext->contextHandle,
				  pContext->raspHighConHandle);

	if ((status = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida stopRecordNotify: MetaRaspRelRaspHighConHandle(con=%#x) returned status %u!",
					  contextHandle,
					  status);
		return;
	}

	META_PRINT_1  (moduleDebug, "meta_ida stopNotify Stopping record on context %#x", contextHandle);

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
 *		return		1 if we are performing detection
 *					0 if we aren't (time based)
 *
 ******************************************************************************/
static int raspNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_EVENT   *pMetaRaspEvent)
{


	DETECTION_CONTEXT		   *pContext;
	int                         pusiEvent;
	int                         raiEvent;
	int                         auDescEvent;

	XI64	                    delay64;
	long	                    empty;
	XULONG                      delay;
	META_TIME                   timeEvent;

	int	    					status = 1;



	/*
		Check if it's a rasp event
   	*/
	if(pMetaRaspEvent->event_type != RASP_EVENT_TYPE)
	{
		return(0);
	}

	/*
	 Get the detection context using the Metadata context
	 */
	if ((getContextByMeta(contextHandle, &pContext ) != META_SUCCESS) ||
		(pContext->contextHandle != contextHandle))
	{
		return(0);
	}

	/*Check whether this is an event for us */
	if (pMetaRaspEvent->pid != pContext->videoPid)
	{
		pusiEvent = 0;
		raiEvent = 0;
		auDescEvent = 0;
	}

	else
	{

		pusiEvent = (pMetaRaspEvent->eventDescriptor & COMMON_PAYLOAD_UNIT_START_INDICATOR);
		raiEvent = (pMetaRaspEvent->eventDescriptor & COMMON_RANDOM_ACCESS_INDICATOR);
		auDescEvent = (pMetaRaspEvent->eventDescriptor & COMMON_TRANSPORT_PRIVATE_DATA_FLAG);
	}

	/* If , in the same packet, the PUSI bit is set and
		also the RAI , the RASP send just one event which includes all the events*/
	if (pusiEvent)
	{
		status = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_PUSI);
	}

	if(raiEvent)
	{
		pContext->numRAI ++;
		status = detectFSM (pContext,pMetaRaspEvent,DETECTION_EVENT_RAI);
	}

	if(auDescEvent)
	{
		if (parseAUdesc(pContext, pMetaRaspEvent->payloadLength, pMetaRaspEvent->pPacketPayload) == META_SUCCESS)
		{
			status = detectFSM (pContext, pMetaRaspEvent, DETECTION_EVENT_AU_DESC);
		}
	}
	if(!pusiEvent && !raiEvent && !auDescEvent)
	{

		/* Check if the time exceeded without a new recorded frame. */
		timeEvent = pMetaRaspEvent->time;
		XI64Sub(&delay64,&timeEvent,&(pContext->lastRecFrameTime));
		XI64GetLong(&delay64, &empty, &delay);
		if (delay > DETECTION_DELAY)
		{
            status = detectFSM (pContext,NULL,DETECTION_EVENT_DELAY);
		}
		else
		{
            status = detectFSM (pContext,NULL,DETECTION_EVENT_OTHER);
		}

	}
	return (status);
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
static int detectFSM (DETECTION_CONTEXT         *pContext,
					  const META_RASP_EVENT     *pMetaRaspEvent,
					  DETECTION_EVENT            detectedEvent)
{

	/*If we are performing I-Frame detection status = 1 otherwise status=0 */
	int status = 1;

	XULONG size;


	META_PRINT_3  (iframeDebug, "meta_ida detectFSM(con=%#x): state = %s, detected event = %s.",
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
					/* set the frame packet number and time with the PUSI ones */
					setFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI_OR_AU);

					break;
				}
				case DETECTION_EVENT_RAI:
				case DETECTION_EVENT_AU_DESC:
				{
					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					resetDetectionContext(pContext);

					status = 0;

					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);

					status = 0;
				}
				case DETECTION_EVENT_OTHER:
				{
					break;
				}
				default:
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, unexpected event .",
					 DETECTION_STATE_STR[pContext->detectionState]);

					break;
				}
			}
			break;
		}


		case DETECTION_STATE_WAITING_FOR_RAI_OR_AU:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_PUSI:
				{
					/* set the frame packet number and time with the PUSI ones */
					setFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time);
					break;
				}
				case DETECTION_EVENT_RAI:
				{
					setState(pContext,DETECTION_STATE_WAITING_FOR_AU_OR_PUSI);

					break;
				}
				case DETECTION_EVENT_AU_DESC:
				{
					setFrameType(pContext,getAuCodingType(pContext));

					/* check if this is a progressive or an interlaced frame*/
					if (getAuPicStruct(pContext) == 0 ) /*progressive*/
					{
						setState(pContext,DETECTION_STATE_WAITING_FOR_THIRD_PUSI);
					}
					else /*interlaced*/
					{
						setState(pContext,DETECTION_STATE_WAITING_FOR_SECOND_PUSI);
					}

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					resetDetectionContext(pContext);

					status = 0;

					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);
					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);

					status = 0;
				}
				case DETECTION_EVENT_OTHER:
				{
					break;
				}
				default:
				{

					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, unexpected event .",
					 DETECTION_STATE_STR[pContext->detectionState]);

					break;
				}
			}

			break;
		}

		case DETECTION_STATE_WAITING_FOR_AU_OR_PUSI:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_PUSI:
				{

					setFrameType(pContext,(I_FRAME | RAP));

					saveLastPusi(pContext, pMetaRaspEvent->packetNumber, pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);

					break;
				}
				case DETECTION_EVENT_RAI:
				{

					/*
						If a RAI occurs in this state, this is an error.
						Come back to the initial state.
					*/
					META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida detectFSM : the event = %s wasn't expected in state = %s.",
						DETECTION_EVENT_STR[detectedEvent],
						DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_WAITING_FOR_FIRST_PUSI);

					break;
				}
				case DETECTION_EVENT_AU_DESC:
				{
					/*
						Since there was a RAI, this is a RAP. So add it with the
						coding type which is specified in the AU_descriptor.
					*/
					setFrameType(pContext,(getAuCodingType(pContext) | RAP) );

					/* check if this is a progressive or an interlaced frame*/
					if (getAuPicStruct(pContext) == 0 ) /*progressive*/
					{

						setState(pContext,DETECTION_STATE_WAITING_FOR_THIRD_PUSI);
					}
					else /*interlaced*/
					{
						setState(pContext,DETECTION_STATE_WAITING_FOR_SECOND_PUSI);
					}

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					resetDetectionContext(pContext);

					status = 0;

					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);

					status = 0;
				}
				case DETECTION_EVENT_OTHER:
				{
					break;
				}
				default:
				{

					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, unexpected event .",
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
					saveLastPusi(pContext, pMetaRaspEvent->packetNumber, pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);

					break;
				}
				case DETECTION_EVENT_RAI:
				{

					/*
						If a RAI occurs in this state, this is an error.
						Record the previous detected frame and come back to
						the initial state.
					*/

					META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida detectFSM : the event = %s wasn't expected in state = %s.",
						DETECTION_EVENT_STR[detectedEvent],
						DETECTION_STATE_STR[pContext->detectionState]);

					size = computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber);

					initFrameSize (pContext,size);

					recordFrame (pContext,pContext->detectedFrame);

					setLastRecordedFrameTime(pContext, pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_FIRST_PUSI);

					break;
				}
				case DETECTION_EVENT_AU_DESC:
				{
					/*
						If an AU_descriptor occurs in this state, this is an error.
						Record the previous detected frame and come back to
						the initial state.
					*/

					META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida detectFSM : the event = %s wasn't expected in state = %s.",
						DETECTION_EVENT_STR[detectedEvent],
						DETECTION_STATE_STR[pContext->detectionState]);

					size = computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber);

					initFrameSize (pContext,size);

					recordFrame (pContext,pContext->detectedFrame);

					setLastRecordedFrameTime(pContext, pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_FIRST_PUSI);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					resetDetectionContext(pContext);

					status = 0;

					break;
				}
                case DETECTION_EVENT_DELAY:
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);

					status = 0;
				}
				case DETECTION_EVENT_OTHER:
				{
					break;
				}
				default:
				{

					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, unexpected event .",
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
				case DETECTION_EVENT_PUSI:
				{
					/*
						This is the end of the previous detected frame, so compute its length
						and record it.
						Furthermore, since this is the start of a new frame, set it.
					*/
					size = computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber);

					initFrameSize (pContext,size);

					recordFrame (pContext,pContext->detectedFrame);

					setLastRecordedFrameTime(pContext, pMetaRaspEvent->time);

					/* set the frame packet number and time with the PUSI ones */
					setFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI_OR_AU);

					break;
				}
				case DETECTION_EVENT_RAI:
				{
					break;
				}
				case DETECTION_EVENT_AU_DESC:
				{
					setState(pContext,DETECTION_STATE_WAITING_FOR_THIRD_PUSI);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					resetDetectionContext(pContext);

					status = 0;

					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);

					status = 0;
				}
				case DETECTION_EVENT_OTHER:
				{
					break;
				}
				default:
				{

					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, unexpected event .",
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

					/*
						This is the end of the previous detected frame, so compute its length
						and record it.
						Furthermore, since this is the start of a new frame, set it.
					*/
					size = computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber);

					initFrameSize (pContext,size);

					recordFrame (pContext,pContext->detectedFrame);

					setLastRecordedFrameTime(pContext, pMetaRaspEvent->time);

					/* set the frame packet number and time with the PUSI ones */
					setFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI_OR_AU);

					break;
				}
				case DETECTION_EVENT_RAI:
				{

					/*
						If a RAI occurs in this state this is an error.
						Record the previous detected frame and come back to
						the initial state.
					*/

					META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida detectFSM : the event = %s wasn't expected in state = %s.",
					DETECTION_EVENT_STR[detectedEvent],
					DETECTION_STATE_STR[pContext->detectionState]);

					size = computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber);

					initFrameSize (pContext,size);

					recordFrame (pContext,pContext->detectedFrame);

					setLastRecordedFrameTime(pContext, pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_FIRST_PUSI);


					break;
				}
				case DETECTION_EVENT_AU_DESC:
				{
					/*
						If an AU_descriptor occurs in this state this is an error.
						Record the previous detected frame and come back to
						the initial state.
					*/


					META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida detectFSM : the event = %s wasn't expected in state = %s.",
						DETECTION_EVENT_STR[detectedEvent],
						DETECTION_STATE_STR[pContext->detectionState]);

					size = computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber);

					initFrameSize (pContext,size);

					recordFrame (pContext,pContext->detectedFrame);

					setLastRecordedFrameTime(pContext, pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_FIRST_PUSI);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					resetDetectionContext(pContext);

					status = 0;

					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);

					status = 0;
				}
				case DETECTION_EVENT_OTHER:
				{
					break;
				}
				default:
				{

					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, unexpected event .",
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

					/*
						Set the frame packet number and time with the PUSI ones.
						Come back to the content based detection.
					*/
					setFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time);

					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI_OR_AU);

					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{

					setState(pContext,DETECTION_STATE_IDLE);

					resetDetectionContext(pContext);

					status = 0;

					break;
				}
				case DETECTION_EVENT_RAI:
				case DETECTION_EVENT_AU_DESC:
				case DETECTION_EVENT_DELAY:
				case DETECTION_EVENT_OTHER:
				{
					status = 0;

					break;
				}
				default:
				{

					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida detectFSM : state = %s, unexpected event .",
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
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS setState (DETECTION_CONTEXT   *pContext,
							 DETECTION_STATE      state)

{
	META_PRINT_3  (iframeDebug, "meta_ida setState(con=%#x): The FSM passed from %s to %s",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_STATE_STR[state]);

	pContext->detectionState = state ;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * setFrame -- intialize frame parameters.
 *
 * This function initializes the detected frame in the context descriptor with
 * the specified packet number and time.
 *
 * INPUTS
 *		pContext		-> the Detection Context.
 *		packetNum       the specified packet number.
 *      packetTime      the specified time.
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
******************************************************************************/
static META_STATUS setFrame (DETECTION_CONTEXT   *pContext,
							   META_PACKET_NUM      packetNum,
							   META_TIME            packetTime)
{
	pContext->detectedFrame.start = packetNum;
	pContext->detectedFrame.time = packetTime;

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * initFrameSize -- initializes the frame length.
 *
 * This function initializes the detected frame length in the context descriptor with
 * the specified length.
 *
 * INPUTS
 *		pContext		-> the Detection Context.
 *		size            the frame length.
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS initFrameSize(DETECTION_CONTEXT   *pContext,
								 XULONG               size)
{
	pContext->detectedFrame.size = size;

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
 * setFrameType -- set the type of the detected frame : I,P,B or/and RAP
 *
 *
 * INPUTS
 *		pContext     	the detection context
 *		type            the type of the detected frame
 *
 *
 * OUTPUTS
 *		returns		    META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS setFrameType (DETECTION_CONTEXT   *pContext,
							     EVENT_TYPE     type)
{
	pContext->detectedFrame.type = type;

	if (type & RAP)
	{
		pContext->numDetectedRAP ++;
	}
	if (type & I_FRAME)
	{
		pContext->numDetectedIframe ++;
	}
	if (type & P_FRAME)
	{
		pContext->numDetectedPframe ++;
	}
	if (type & B_FRAME)
	{
		pContext->numDetectedBframe ++;
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * setLastRecordedFrameTime -- set the last recorded frame time.
 *
 * This function set the time that the last entry has been recorded
 * in the index file.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		time            the last recorded entry time
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS setLastRecordedFrameTime(DETECTION_CONTEXT *pContext,
											META_TIME          time)
{
	/* update the time of the last recorded frame */
	pContext->lastRecFrameTime = time;

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * saveLastPusi -- save the last pusi.
 *
 * This function set the time that the last entry has been recorded
 * in the index file.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		time            the last recorded entry time
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS saveLastPusi (DETECTION_CONTEXT *pContext,
								 META_PACKET_NUM  pusiPacket,
								 META_TIME        pusiTime)
{
	pContext->lastPusiPacket = pusiPacket;
	pContext->lastPusiTime = pusiTime;

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * recordFrame -- record a detected Frame
 *
 * This function receives reports of frames and decides whether to write them
 * to the index file or not.
 *
 * INPUTS
 *		pContext		-> the Detection Context
 *		frame          -> the detected frame descriptor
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

	META_ENTRY_TYPE         entryType = META_ENTRY_TYPE_UNDEFINED;
	char                    strFrameType[20];
	META_PACKET_NUM         zeroPacket;
    META_TIME               zeroTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	/*
		Don't record the B-Frames in the index file.
	*/
	if(frame.type & B_FRAME)
	{
		return(META_SUCCESS);
	}

	if (frame.type & RAP)
	{
		entryType = META_ENTRY_TYPE_APOINT;

		strcpy(strFrameType,"RAP");
	}
	if (frame.type & I_FRAME)
	{
		if (entryType != META_ENTRY_TYPE_UNDEFINED)
		{
			entryType |= META_ENTRY_TYPE_IFRAME;
			strcat(strFrameType," and I_FRAME");
		}
		else
		{
			entryType = META_ENTRY_TYPE_IFRAME;
			strcpy(strFrameType,"I_FRAME");
		}
	}
	if (frame.type & P_FRAME)
	{
		if (entryType != META_ENTRY_TYPE_UNDEFINED)
		{
			entryType  |= META_ENTRY_TYPE_PFRAME;
			strcat(strFrameType," and P_FRAME");

		}
		else
		{
			entryType  = META_ENTRY_TYPE_PFRAME;
			strcpy(strFrameType,"P_FRAME");
		}
	}
	if (entryType == META_ENTRY_TYPE_UNDEFINED)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida recordFrame (con=%#x) failed: wrong entry type (%u) ",
					  pContext->contextHandle,
					  frame.type);
		return(META_FAILURE);
	}

	META_PRINT_5  (iframeDebug, "meta_ida recordFrame(con=%#x): time = %s, pkt = %s, type = %s, length=%u.",
					  pContext->contextHandle,
					  MetaUtlXi64ToHex(frame.time,hex64Buffer),
					  MetaUtlXi64ToHex(frame.start,hex64Buffer2),
					  strFrameType,
					  frame.size);

	/* Check if this is the first frame being recorded
        if indeed this is the first entry, we need to check
        its packet number. For time-based activities (jumping to a position)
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
                META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida recordFrame(con=%#x): failed to record the first event.",
                              pContext->contextHandle);
            }
         } /* first entry packet is different then zero */

#ifdef META_SPECIAL
	if (frame.type & I_FRAME)
	{
		MetaDebug(pContext->connectionHandle, E_DSN_RASP_EVENT_FRAME, &frame.start, frame.type);
	}
#endif

         /* flag that first entry was recorded */
         pContext->isFirstRecorded = XTRUE;
    } /* handle first index entry */

	/* record a new entry in the index file. */
	if ((status = MetaIndexRecordEntry (pContext->contextHandle,
										frame.time,
										frame.start,
										entryType,
     									frame.size)) == META_SUCCESS)
	{

		if (frame.type & RAP)
		{
			pContext->numRecordedRAP ++;
		}
		if (frame.type & I_FRAME)
		{
			pContext->numRecordedIframe ++;
		}
		if (frame.type & P_FRAME)
		{
			pContext->numRecordedPframe ++;
		}
		if (frame.type & B_FRAME)
		{
			pContext->numRecordedBframe ++;
		}

	}

	return (status);
}

/******************************************************************************
 *
 * parseAUdesc -- get the AU_descriptor.
 *
 * This function parses on the event payload to get the AU_descriptor.
 *
 * INPUTS
 *		contextHandle		the Metadata Context Handle.
 *      pPacketPayload      -> the event payload.
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS parseAUdesc (DETECTION_CONTEXT   *pContext,
								unsigned int payloadLength,
								const XUCHAR *pPacketPayload)
{

	/* Define the length of the packet header :
	 -------------------------------------------------------------------
	|sync Byte |  TEI  |  PUSI |  TP  |   PID 	| TSC   | AFC 	 |  CC	|
	| 8 bits   | 1 bit | 1 bit | 1 bit| 13 bits | 2 bits| 2 bits |4 bits|
	 -------------------------------------------------------------------
	*/
	int pktHeaderLen = 4;

	/*  the length of the adaptation field */
	int adaptationFieldLen;

	/* 	the length of the transport private data */
	int trPrivateDataLen;

	/* the string value of the adaptation field control */
	int adaptFieldCtrl;

	/* Flags on the presence of optional sections in the adaptatinon field */
	int				privateDataFlag;
	int				pcrFlag;
	int				opcrFlag;
	int				spliceFlag;


	if (payloadLength < PAYLOAD_LENGTH)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "meta_ida parseAUdesc(c=%u): payload length %u < %u bytes!",
					  pContext->contextHandle,
					  payloadLength,
					  PAYLOAD_LENGTH);
		return(META_FAIL_BUFFER_TOO_SHORT);
	}

	/*
		Check the adaptation field control: 2 bits which say if there an adaptation field or not.
		Since the AU_decriptor, if present, is in the private data section of the adaptation field,
		if there isn't adaptation field, there isn't AU_descriptor at all.
	*/
	adaptFieldCtrl = (pPacketPayload[3] & 0x30);

	if( (adaptFieldCtrl != 0x20) && (adaptFieldCtrl != 0x30) )
	{
        META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida parseAUdesc(c=%u): no adaptation field and so no AU_descriptor (adaptation field control = %#x) !",
					  pContext->contextHandle,
					  adaptFieldCtrl);
		return(META_FAILURE);
	}

	pPacketPayload += pktHeaderLen;
	payloadLength -= pktHeaderLen;

	adaptationFieldLen = pPacketPayload[0];
	/* check that the adapatation field length is > 0 */
	if (adaptationFieldLen <= 0)
	{
        META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida parseAUdesc(c=%u): no AU_descriptor, adaptation field length = %u) !",
					  pContext->contextHandle,
					  adaptationFieldLen);
		return(META_FAILURE);
	}
	pPacketPayload++;
	payloadLength --;

    /*
		Check if there is private data, since the AU_descriptor section is present in the private data section.
		If there is, check the other optional sections to jump to the private data.
	*/

	privateDataFlag = pPacketPayload[0] & 0x02;
	if (!privateDataFlag)
	{
        META_PRINT_2  (META_MESSAGE_FATAL, "meta_ida parseAUdesc(c=%u): no time code since there isn't private data (flag = %u) !",
					  pContext->contextHandle,
					  privateDataFlag);
		return(META_FAILURE);
	}
	pcrFlag = pPacketPayload[0] & 0x10;
	opcrFlag = pPacketPayload[0] & 0x08;
	spliceFlag = pPacketPayload[0] & 0x04;

	pPacketPayload++;
	payloadLength --;

	/* if there is PCR, jump it (PCR length = 6 bytes) */
	if(pcrFlag)
	{
		pPacketPayload += 6;
		payloadLength -= 6;
	}
	/* if there is OPCR, jump it (OPCR length = 6 bytes) */
	if(opcrFlag)
	{
		pPacketPayload += 6;
		payloadLength -= 6;
	}
	/* if there is splice, jump it (splice length = 1 bytes) */
	if(spliceFlag)
	{
		pPacketPayload ++;
		payloadLength --;

	}
	/*
		check if the private data section length can contain AU_descritptor
		The minimal length of the AU_descriptor section is 4 bytes.
	*/

	trPrivateDataLen = pPacketPayload[0];
	if (trPrivateDataLen > payloadLength)
	{
		META_PRINT_3  (iframeDebug, "meta_ida parseAUdesc(c=%u): private data length (%u) > remaining payload length (%u) !",
					  pContext->contextHandle,
					  trPrivateDataLen,
					  payloadLength);
		return(META_FAILURE);
	}
	if (trPrivateDataLen < 4)
	{
		META_PRINT_2  (iframeDebug, "meta_ida parseAUdesc(c=%u): private data length = %u => no AU_descriptor) !",
					  pContext->contextHandle,
					  trPrivateDataLen);
		return(META_FAILURE);
	}
	pPacketPayload ++;

	/*
		Check if there is an AU-descriptor.
		The data field tag of the AU is 0x02.
	 */
	if( (pPacketPayload[0] != 0x02))
	{
		META_PRINT_2  (iframeDebug, "meta_ida parseAUdesc(c=%u): data field tag = %#x => no AU_desc) !",
					pContext->contextHandle,
					pPacketPayload[0]);

		return(META_FAILURE);
	}
	/* Check that the AU_descriptor contains enough information */
	if (pPacketPayload[1] < 1)
	{
		META_PRINT_2  (iframeDebug, "meta_ida parseAUdesc(c=%u): AU_descriptor too short %u) !",
					pContext->contextHandle,
					pPacketPayload[1]);

		return(META_FAILURE);
	}
	/*
		the data_field_length in the paylaod indicates the length of the AU_descriptor
		following the 2 first bytes: data_field_tag and data_field_length.
		So in the context descriptor, keep the entire length including those 2 bytes.

	*/
	pContext->AU_DecriptorLength = pPacketPayload[1] + 2;


	memcpy(pContext->AU_Descriptor, pPacketPayload, pContext->AU_DecriptorLength);

	/* for testing only: to remove */
	META_PRINT_3  (iframeDebug, "meta_ida parseAUdesc(c=%u): 3rd Byte = %#x, 4th Byte = %#x) !",
					pContext->contextHandle,
					pContext->AU_Descriptor[2],
					pContext->AU_Descriptor[3]);

	return(META_SUCCESS);

}

/******************************************************************************
 *
 * getAuPicStruct -- get the picture struct
 *
 * This function returns which is the picture struct (field or frame) by reading
 * it from the AU_descriptor.
 *
 * INPUTS
 *		contextHandle		the Metadata Context Handle
 *
 * OUTPUTS
 *		returns			the picture struct: according to TS 101 154
 *						it's progressive when it's 0 and interlaced
 *						when it's 1 or 2.
 *
 ******************************************************************************/
static int getAuPicStruct(DETECTION_CONTEXT   *pContext)
{

	int picStruct;

	/*
		If there isn't this information in the current AU_descriptor,
		return that's interlaced by default
	*/
	if(pContext->AU_DecriptorLength < 4)
	{
		picStruct = 1;
	}
	else
	{
		/* for testing only: to remove */
		META_PRINT_2  (iframeDebug, "meta_ida getAuPicStruct(c=%u): AU_pic_Struct = %#x) !",
					pContext->contextHandle,
					pContext->AU_Descriptor[3]);

		picStruct = pContext->AU_Descriptor[3] & 0x30;
	}

	/* for testing only: to remove */
	META_PRINT_2  (iframeDebug, "meta_ida getAuPicStruct(c=%u): picStruct = %#x) !",
					pContext->contextHandle,
					picStruct);

	return(picStruct);
}

/******************************************************************************
 *
 * getAuCodingType -- get the coding type
 *
 * This function returns which is the picture type (I,P,B or IDR) by reading
 * it from the AU_descriptor.
 *
 * INPUTS
 *		pContext		 -> the Metadata Context descriptor.
 *
 * OUTPUTS
 *		returns			    the event type.
 *
 ******************************************************************************/
static EVENT_TYPE getAuCodingType(DETECTION_CONTEXT   *pContext)
{
	int codingType;
	EVENT_TYPE  eventType;

	/*
		Check the frame type according to the table below which is the
		AU_coding_type_information.
	*/
	/***********************************************
	 *  Syntax               No of bits
	 *
	 * IDR_slice                1
	 * I_slice                  1
	 * P_slice                  1
     * B-slice                  1
	 ***********************************************/



		codingType = pContext->AU_Descriptor[2] & 0x0F;

		if(codingType == 8)
		{
			eventType = RAP | I_FRAME;
		}
		else if ((codingType == 4) || (codingType == 12))
		{
			eventType = I_FRAME;
		}
		else if((codingType == 2) || (codingType == 6) || (codingType == 10) || (codingType == 14)  )
		{
			eventType = P_FRAME;
		}
		else
		{
			eventType = B_FRAME;
		}


	/* This is the patch of the encoder bug: it tranposed the part of the format with the coding type

	codingType = pContext->AU_Descriptor[2] & 0xF0;

	if(codingType == 0x80)
	{
		eventType = RAP | I_FRAME;
	}
	else if ((codingType == 0x40) || (codingType == 0xc0))
	{
		eventType = I_FRAME;
	}
	else if((codingType == 0x20) || (codingType == 0x60) || (codingType == 0xa0) || (codingType == 0xe0))
	{
		eventType = P_FRAME;
	}
	else
	{
		eventType = B_FRAME;
	}
	*/

	/* for testing only: to remove */
	META_PRINT_4  (iframeDebug, "meta_ida getAuCodingType(c=%u): AU_coding_type = %#x, codingType = %#x, eventType = %u) !",
				pContext->contextHandle,
				pContext->AU_Descriptor[2],
				codingType,
				eventType);


	return(eventType);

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
META_STATUS MetaIFrameA3Stat	(META_CONTEXT		contextHandle,
								 int				fullStat)
{

	DETECTION_CONTEXT		   *pContext;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_STATUS	                status;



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
	if ( getContextByMeta(contextHandle, &pContext) != META_SUCCESS )
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ida MetaIFrameAVCStat failed on context %#x", contextHandle);
		return(META_FAILURE);
	}
	if(pContext->contextHandle != contextHandle)
	{
		return(META_SUCCESS);
	}

	META_PRINT_4  (moduleDebug, "meta_ida MetaIFrameA3Stat(con=%#x): video pid = %u, number of recorded RAP: %d / %d",
							  pContext->contextHandle,
							  pContext->videoPid,
							  pContext->numRecordedRAP ,
							  pContext->numDetectedRAP);


	META_PRINT_4  (moduleDebug, "meta_ida MetaIFrameA3Stat(con=%#x): video pid = %u, number of recorded IFrame: %d / %d",
							  pContext->contextHandle,
							  pContext->videoPid,
							  pContext->numRecordedIframe ,
							  pContext->numDetectedIframe);

	META_PRINT_4  (moduleDebug, "meta_ida MetaIFrameA3Stat(con=%#x): video pid = %u, number of recorded PFrame: %d / %d",
							  pContext->contextHandle,
							  pContext->videoPid,
							  pContext->numRecordedPframe ,
							  pContext->numDetectedPframe);

	META_PRINT_4  (moduleDebug, "meta_ida MetaIFrameA3Stat(con=%#x): video pid = %u, number of recorded BFrame: %d / %d",
							  pContext->contextHandle,
							  pContext->videoPid,
							  pContext->numRecordedBframe ,
							  pContext->numDetectedBframe);

	/* for testing only */
	META_PRINT_3  (moduleDebug, "meta_ida MetaIFrameA3Stat(con=%#x): video pid = %u, number of RAI events: %d ",
							  pContext->contextHandle,
							  pContext->videoPid,
							  pContext->numRAI);

	return(META_SUCCESS);
}

