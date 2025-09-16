/******************************************************************************
 *
 * meta_ids.c -- Meta Manager DSS I-Frame detection source file
 *
 * This file contains the source code that implements the Meta Manager's I-Frame
 * detection facility for DSS streams.
 *
 * The detection is based on RASP events : when the RASP will send Time Code event
 * and two continuous BB events we'll know that's an I-Frame. With a third BB event 
 * we'll know its size.
 * 
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 12/23/04 5:18p $
 *					 $Revision: 3 $
 *	
 ******************************************************************************/


/*
  Define identification string for the Hello message.
 */
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_ids.c"
#endif

#include <stddef.h>
#include <string.h>
#include "rasp_hil.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_rsp.h"
#include "meta_sup.h"
#include "meta_ids.h"



/*
  Defines the delay in miliseconds that if it exceeded without detection of Time Code Packet or BB packet 
  we should fall back to time-based Index File generation 	
*/

#define I_FRAME_DETECTION_DELAY	3000

/*
  Define the maximum number of packets supposed between the Time Code Packet and the First BB Packet 
  or between the First BB Packet and the second 
*/

#define I_FRAME_DETECTION_MAX_DISTANCE 10 

/*
  Define the gop map length in bytes	
*/
#define MAP_LENGTH  30

/******************** TYPE DEFINITIONS ****************************************/
 
/*
  Frame type
*/

typedef enum _FRAME_TYPE
{
	UNDEF = 0,
	B_FRAME ,
	P_FRAME,
    I_FRAME
}FRAME_TYPE;

#ifndef META_NON_DEBUG
static char *FRAME_TYPE_STR[] =
{
	"UNDEFINED",
	"B_FRAME",
	"P_FRAME",
	"I_FRAME",
};
#endif
/*
  Frame descriptor
*/
typedef struct _FRAME_DESC
{
	META_PACKET_NUM		start;			/* Starting packet of the frame*/
	XULONG       		size;			/* Size of frame in packets */
	META_TIME			time;			/* The time of the frame */
	FRAME_TYPE          type;           /* The frame type : I,P or B */
} FRAME_DESC;


 /*
  Define the different STATE for the I-Frame detection
 */
typedef enum _DETECTION_STATE
{
	DETECTION_STATE_IDLE,
	DETECTION_STATE_WAITING_FOR_TC_EVENT,
	DETECTION_STATE_WAITING_FOR_FIRST_BB_EVENT,
	DETECTION_STATE_WAITING_FOR_SECOND_BB_EVENT,
	DETECTION_STATE_WAITING_FOR_ANY_EVENT,
	DETECTION_STATE_TIME_BASED_INDEXING
} DETECTION_STATE;

#ifndef META_NON_DEBUG
static char *DETECTION_STATE_STR[] =
{
	"IDLE",
	"WAITING_FOR_TC_EVENT",
	"WAITING_FOR_FIRST_BB_EVENT",
	"WAITING_FOR_SECOND_BB_EVENT",
	"WAITING_FOR_ANY_EVENT",
	"TIME_BASED_INDEXING"
};
#endif
/*
  Define the different STATE for the I-Frame detection
 */
typedef enum _DETECTION_EVENT
{
	DETECTION_EVENT_STOP_NOTIFY,
	DETECTION_EVENT_START_NOTIFY,
	DETECTION_EVENT_DELAY,
	DETECTION_EVENT_TIME_CODE_ARRIVED,
	DETECTION_EVENT_BB_ARRIVED,
	DETECTION_EVENT_OTHER
} DETECTION_EVENT;

#ifndef META_NON_DEBUG
static char *DETECTION_EVENT_STR[] =
{
	"STOP_NOTIFY_EVENT",
	"START_NOTIFY_EVENT",
	"DELAY_EVENT",
	"TIME_CODE_ARRIVED_EVENT",
	"BB_ARRIVED_EVENT",
	"OTHER_EVENT"
};
#endif
 
/*
  Entire detection context
 */
typedef struct _DETECTION_CONTEXT
{
	META_CONTEXT			contextHandle;		    /* Metadata context */
	XCONNECTION				connectionHandle;	/* Xconnection */
	RASP_HIGH_CONTEXT       raspHighConHandle;  /* Rasp High Context Handle */
	META_PID				videoScid;			    /* SCID to filter for Time code and BB events */
	
	XULONG                  TCcounter;               /* the number of time code events during the recording */ 
	XULONG                  BBcounter;               /* the number of BB events during the recording */

	XULONG				    numDetectedIframe;	    /* the number of detected I-Frames */
	XULONG                  numDetectedPframe;		/* the number of detected P-Frames */
	XULONG                  numDetectedBframe;		/* the number of detected B-Frames */

	XULONG                  numRecordedIframe;      /* the number of recorded I-Frames */
	XULONG                  numRecordedPframe;      /* the number of recorded P-Frames */
	XULONG                  numRecordedBframe;      /* the number of recorded B-Frames */
	
	META_TIME				lastEventTime;          /*The time of the last event (BB or Time Code ) received*/          
	META_PACKET_NUM         lastEventPacket;        /*The packet number of the last event*/ 
	DETECTION_STATE         detectionState;         /* Step in the detection state machine*/ 
	
	FRAME_DESC              detectedFrame;          /*The frame detected*/  

	XBOOL                   frameInitialized;       /* Set to 1 when a frame is initialized and to 0 by default
													   or when recordFrame() is called. */
	XULONG                  mapIndex;               /* it's a counter to know which bit in the map to check  */ 

	XUCHAR                  gopMap[MAP_LENGTH];     /* the gop map read from a time code packet */ 
	
	XBOOL                   newTimeCodeFormat;       /* TRUE if this is the new time code format
													 which contains the gop map. */
	XBOOL					isFirstRecorded;	     /* first i frame was specially debugged */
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
							   FRAME_TYPE           frameType,
							   unsigned long        size);


static META_STATUS setLastEventTime (DETECTION_CONTEXT   *pContext,
							         META_TIME            packetTime);


static META_STATUS setLastEventPacket (DETECTION_CONTEXT   *pContext,
							           META_PACKET_NUM      packetNumber);



							      
static META_STATUS resetDetectionContext (DETECTION_CONTEXT   *pContext);


							              
static XULONG  computeSize(META_PACKET_NUM  firstPacket,
						 META_PACKET_NUM  secondPacket);



static META_STATUS checkDistance (DETECTION_CONTEXT   *pContext,
								  META_PACKET_NUM      packetNumber);


static FRAME_TYPE getFrameType (DETECTION_CONTEXT   *pContext,
							    const XUCHAR *pPacketPayload); 


static META_STATUS isGopMap	  (DETECTION_CONTEXT   *pContext,
							   unsigned int			payloadLength,
							   const XUCHAR		   *pPacketPayload); 


static META_STATUS readGopMap (DETECTION_CONTEXT   *pContext,
							   const XUCHAR *pPacketPayload); 


static META_STATUS incrementCounter(XULONG *pCount); 



static META_STATUS recordFrame (DETECTION_CONTEXT  *pContext,
                                FRAME_DESC          frame);


static META_STATUS detectFSM (DETECTION_CONTEXT             *pContext,
                              const META_RASP_EVENT         *pMetaRaspEvent,
							  DETECTION_EVENT               detectedEvent);
 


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

static DETECTION_CONTEXT			DetectContext[META_MAX_CONTEXTS];



/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaIFrameDSSInit	(void)
{
	META_STATUS					status;
	DETECTION_CONTEXT		   *pContext;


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
 *		contextHandle		Metadata Context for the recording
 *		connectionHandle	X-Connection for the Record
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
	DETECTION_CONTEXT		   *pContext;
	META_STATUS					metaStatus;
	XSTATUS						raspStatus;
    META_TRANSPORT_STREAM_TYPE	tsType; 
	XBOOL                       needStartStopSem = XFALSE;
	MASTER_CONTEXT_INFO			masterConInfo;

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
     
    /* Check out if the stream type is appropriate */
	if( (metaStatus=MetaMwGetTransportStreamType (contextHandle, &tsType)) != META_SUCCESS || 
		(tsType == META_TRANSPORT_STREAM_UNDEF))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_ids startNotify: Transport Stream unknown!");
		return;
	} 

	if( tsType != META_TRANSPORT_STREAM_DSS )
	{
		META_PRINT_0  (moduleDebug, "meta_ids startNotify: Irrelevant stream .");
		return;
	}

	/* If it's a relevant stream , get a context. */
	if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids startNotify failed on context %#x", contextHandle);
		return;
	}

	/*
	  Set BB and Time Code filter for video Scid
	 */
	if (((metaStatus = MetaMwGetPid(contextHandle, META_VIDEO_PID, &pContext->videoScid)) != META_SUCCESS) ||
		(pContext->videoScid == META_INVALID_PID))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_ids startNotify: Video SCID unknown!");
		return;
	}

	META_PRINT_2  (moduleDebug, "meta_ids startNotify: call to get a rasp handle. xCon = %u, mdiCon = %u .",
				  connectionHandle,
				  contextHandle);

	if ((metaStatus = MetaRaspGetRaspHighConHandle(connectionHandle, contextHandle, needStartStopSem, &pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids startNotify: MetaRaspGetRaspHighConHandle(con=%#x) returned status %u!",
					  contextHandle,
					  metaStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_ids startRecordNotify: call to add pid filter. xCon = %u, mdi con = %u, rasp con = %u.",
				  connectionHandle,
				  contextHandle,
				  pContext->raspHighConHandle);

	if ((raspStatus = RaspAddPidFilter(pContext->raspHighConHandle, pContext->videoScid, COMMON_F_RASP_EV_BUNDLE_BOUNDARY, RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids startNotify: RaspAddPidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	if ((raspStatus = RaspAddPidFilter(pContext->raspHighConHandle, pContext->videoScid, (COMMON_F_RASP_EV_TIME_CODE | EVENT_MASK_PAYLOAD), RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids startNotify: RaspAddPidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	META_PRINT_2  (moduleDebug, "meta_ids startNotify: Record context %#x, video SCID %u",
				  contextHandle,
				  pContext->videoScid);

	
	pContext->contextHandle		= contextHandle;
	pContext->connectionHandle	= connectionHandle;

	setState (pContext,DETECTION_STATE_WAITING_FOR_TC_EVENT);

	MetaUtlSetInvalidUI64(&pContext->lastEventPacket);
	MetaUtlSetInvalidUI64(&pContext->lastEventTime);

	pContext->TCcounter = 0;
	pContext->BBcounter = 0;

	pContext->numDetectedIframe = 0;
	pContext->numDetectedPframe = 0;
	pContext->numDetectedBframe = 0;

	pContext->numRecordedIframe = 0;
	pContext->numRecordedPframe = 0;
	pContext->numRecordedBframe = 0;

	pContext->mapIndex = 0;
	
	pContext->frameInitialized = XFALSE;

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
 *		contextHandle		Metadata Context for the recording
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
	if ((status = getContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids stopNotify failed on context %#x", contextHandle);
		return;
	}

        if(pContext->contextHandle != contextHandle)
	{
		META_PRINT_1  (moduleDebug, "meta_ids stopNotify failed on context %#x", contextHandle);
		return;
	}

	if ((raspStatus = RaspRemovePidFilter(pContext->raspHighConHandle, 
										  pContext->videoScid, 
										  COMMON_F_RASP_EV_BUNDLE_BOUNDARY, 
										  RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids stopNotify: RaspRemovePidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	if ((raspStatus = RaspRemovePidFilter(pContext->raspHighConHandle, 
										  pContext->videoScid, 
										  (COMMON_F_RASP_EV_TIME_CODE | EVENT_MASK_PAYLOAD), 
										  RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids stopNotify: RaspRemovePidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_ids stopNotify: call to release the rasp handle. xCon = %u, mdiCon = %u, raspCon = %u .",
				  pContext->connectionHandle,
				  pContext->contextHandle,
				  pContext->raspHighConHandle);

	if ((status = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids stopNotify: MetaRaspRelRaspHighConHandle(con=%#x) returned status %u!",
					  contextHandle,
					  status);
		return;
	}

	META_PRINT_1  (moduleDebug, "meta_ids stopNotify Stopping record on context %#x", contextHandle);

	detectFSM(pContext,NULL, DETECTION_EVENT_STOP_NOTIFY);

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
 *		return		True if we are performing I-Frame detection
 *					False if not
 *
 ******************************************************************************/
static int raspNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_EVENT   *pMetaRaspEvent)
{
	DETECTION_CONTEXT		   *pContext;
	int							timeCodeEvent;
	int                         bundleBoundaryEvent; 
	DETECTION_EVENT             detectedEvent;
	int							contentBasedMode = 1;
	XI64	                    delay64;
	long	                    empty;
	XULONG                      delay;
	META_TIME                   timeEvent;



	/* Check if it's the desired event type */
	if(pMetaRaspEvent->event_type != RASP_EVENT_TYPE)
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
	if (pMetaRaspEvent->pid != pContext->videoScid)
	{
		timeCodeEvent = 0;
		bundleBoundaryEvent = 0;
	}
	else
	{
		timeCodeEvent = (pMetaRaspEvent->eventDescriptor & COMMON_F_RASP_EV_TIME_CODE);
		bundleBoundaryEvent= (pMetaRaspEvent->eventDescriptor & COMMON_F_RASP_EV_BUNDLE_BOUNDARY);
	}
	
	/* Check if the time exceeded without Time code event or BB event */
	timeEvent = pMetaRaspEvent->time;
	XI64Sub(&delay64,&timeEvent,&(pContext->lastEventTime));
	XI64GetLong(&delay64, &empty, &delay);

	if( (delay > I_FRAME_DETECTION_DELAY ) && (!timeCodeEvent) && (!bundleBoundaryEvent))
	{		
		contentBasedMode = detectFSM(pContext,NULL, DETECTION_EVENT_DELAY);
	}
	
	else /* the time didn't exceed*/
	{
		if(timeCodeEvent)
		{
			detectedEvent = DETECTION_EVENT_TIME_CODE_ARRIVED;

			if( isGopMap(pContext,
						 pMetaRaspEvent->payloadLength,
						 pMetaRaspEvent->pPacketPayload) != META_SUCCESS )
			{
				detectedEvent = DETECTION_EVENT_OTHER;
			}
			else
			{
				readGopMap(pContext, pMetaRaspEvent->pPacketPayload);
			}
			incrementCounter(&(pContext->TCcounter));
		}
		else if (bundleBoundaryEvent)
		{
			detectedEvent = DETECTION_EVENT_BB_ARRIVED;
			incrementCounter(&(pContext->BBcounter));
		}
		else
		{
			detectedEvent = DETECTION_EVENT_OTHER;
		}

		contentBasedMode = detectFSM (pContext,pMetaRaspEvent,detectedEvent);
	}
	
	
	return(contentBasedMode);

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
 *		returns			True  if we are performing I-Frame detection,
 *						false if we aren't (time based)
 *
 ******************************************************************************/
static int detectFSM (DETECTION_CONTEXT         *pContext,
                      const META_RASP_EVENT     *pMetaRaspEvent,
                      DETECTION_EVENT            detectedEvent)
{
	/*If we are performing I-Frame detection status = 1 otherwise status=0 */
	int status = 1;

	META_PRINT_3  (iframeDebug, "meta_ids detectFSM(con=%#x): state = %s, detected event = %s.",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_EVENT_STR[detectedEvent]);

	switch (pContext->detectionState)
	{
		
		case DETECTION_STATE_WAITING_FOR_TC_EVENT:
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_TIME_CODE_ARRIVED:
				{
					/*The frame begins with the Time Code Packet 
					so we initialize the start and time parameters of pContext->frame */
					if ((initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,getFrameType(pContext, pMetaRaspEvent->pPacketPayload),0))== META_SUCCESS)
					{							
						setState(pContext,DETECTION_STATE_WAITING_FOR_FIRST_BB_EVENT);
					}
					/* update the time of the last event */
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, delay is exceeded.",
					  DETECTION_STATE_STR[pContext->detectionState]);
					
					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					
					setState(pContext,DETECTION_STATE_IDLE);
					resetDetectionContext(pContext);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_BB_ARRIVED :
				{
					break;
				}
				case DETECTION_EVENT_OTHER :
				{
					break;
				}
				default:
				{	
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, unexpected event .",
					  DETECTION_STATE_STR[pContext->detectionState]);
										  
					break;
				}
			}
			break;
		}
	
		case DETECTION_STATE_WAITING_FOR_FIRST_BB_EVENT:		
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_TIME_CODE_ARRIVED:
				{	
					
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, Time code event detected but waiting for BB event.",
					  DETECTION_STATE_STR[pContext->detectionState]);

					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,getFrameType(pContext,pMetaRaspEvent->pPacketPayload),0);

					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					setLastEventTime(pContext,pMetaRaspEvent->time);
					
					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, delay is exceeded .",
					  DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					
					setState(pContext,DETECTION_STATE_IDLE);

					resetDetectionContext(pContext);

					status = 0;
					
					break;
				}
				case DETECTION_EVENT_BB_ARRIVED:
				{
					
					checkDistance(pContext,pMetaRaspEvent->packetNumber);

					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);

					setState(pContext,DETECTION_STATE_WAITING_FOR_SECOND_BB_EVENT);
					
					break;
				}
				case DETECTION_EVENT_OTHER :
				{
					break;
				}
				default:
				{	
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, unexpected event .",
					  DETECTION_STATE_STR[pContext->detectionState]);
										  
					break;
				}
			}

			break;
		}
		
		case DETECTION_STATE_WAITING_FOR_SECOND_BB_EVENT:		
		{
			switch(detectedEvent)
			{
				case DETECTION_EVENT_TIME_CODE_ARRIVED:
				{	
					
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, Time code event detected but waiting for BB event.",
					  DETECTION_STATE_STR[pContext->detectionState]);

					initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,getFrameType(pContext,pMetaRaspEvent->pPacketPayload),0);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					setLastEventTime(pContext,pMetaRaspEvent->time);
					
					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, delay is exceeded .",
					  DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					
					setState(pContext,DETECTION_STATE_IDLE);
					
					resetDetectionContext(pContext);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_BB_ARRIVED:
				{
					
					checkDistance(pContext,pMetaRaspEvent->packetNumber);

					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);
					
					setState(pContext,DETECTION_STATE_WAITING_FOR_ANY_EVENT);

					break;	
				}
				case DETECTION_EVENT_OTHER :
				{
					break;
				}
				default:
				{	
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, unexpected event .",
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
				case DETECTION_EVENT_TIME_CODE_ARRIVED:
				{	
					
					if (pContext->frameInitialized)
					{
						/* set the length of the detected frame before recording it */
						initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,UNDEF,computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber));
						recordFrame(pContext,pContext->detectedFrame);
					}
					
					if ( (initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,getFrameType(pContext, pMetaRaspEvent->pPacketPayload),0)) == META_SUCCESS)
					{
						setState(pContext, DETECTION_STATE_WAITING_FOR_FIRST_BB_EVENT);
					}										
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);

					break;
				}
				case DETECTION_EVENT_DELAY:
				{
					
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, delay is exceeded .",
					  DETECTION_STATE_STR[pContext->detectionState]);

					setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_STOP_NOTIFY:
				{
					
					setState(pContext,DETECTION_STATE_IDLE);
					
					resetDetectionContext(pContext);
					
					status = 0;
					
					break;
				}
				case DETECTION_EVENT_BB_ARRIVED:
				{
			
					if (pContext->frameInitialized)
					{	
						/* set the length of the detected frame before recording it */
						initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,0,computeSize(pContext->detectedFrame.start,pMetaRaspEvent->packetNumber));
						recordFrame(pContext,pContext->detectedFrame);
					}

					/* If there is a gop map we can use it to detect also P-Frame */
					if(pContext->newTimeCodeFormat == XTRUE)
					{
						initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,getFrameType(pContext,NULL),0);	
					}
					
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);

					break;
				}
				case DETECTION_EVENT_OTHER :
				{
					break;
				}
				default:
				{	
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, unexpected event .",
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
				case DETECTION_EVENT_TIME_CODE_ARRIVED:
				{	
					if ((initFrame(pContext,pMetaRaspEvent->packetNumber,pMetaRaspEvent->time,getFrameType(pContext, pMetaRaspEvent->pPacketPayload),0)) == META_SUCCESS)
					{
                        setState(pContext,DETECTION_STATE_WAITING_FOR_FIRST_BB_EVENT);
					}
					else
					{
						setState(pContext,DETECTION_STATE_WAITING_FOR_TC_EVENT);
					}
					setLastEventTime(pContext,pMetaRaspEvent->time);
					setLastEventPacket(pContext,pMetaRaspEvent->packetNumber);

					
					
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
					status = 0;

					break;
				}
				case DETECTION_EVENT_BB_ARRIVED:
				{
					status = 0;

					break;
				}
				case DETECTION_EVENT_OTHER :
				{
					status = 0;
					
					break;
				}
				default:
				{	
					status = 0;

					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids detectFSM : state = %s, unexpected event .",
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
 * recordFrame -- record a detected frame
 *
 * This function receives reports of I-Frames and decides whether to write them
 * to the index file or not.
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
                                FRAME_DESC          frame)
{
	
	META_STATUS status = META_SUCCESS;
	META_PACKET_NUM         zeroPacket;
    META_TIME               zeroTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif	
	
	META_PRINT_5  (iframeDebug, "meta_ids recordFrame(con=%#x): time=%s, pkt=%s, type=%s, length=%d",
					  pContext->contextHandle,
					  MetaUtlXi64ToHex(frame.time,hex64Buffer),
					  MetaUtlXi64ToHex(frame.start,hex64Buffer2),
					  FRAME_TYPE_STR[frame.type],
					  frame.size);
	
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
                META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids recordFrame(con=%#x): failed to record the first event.",
                              pContext->contextHandle);
            }
         } /* first entry packet is different then zero */

#ifdef META_SPECIAL
    if(frame.type == I_FRAME)
	{
        MetaDebug(pContext->connectionHandle, E_DSN_RASP_EVENT_FRAME, &frame.start, frame.type);
	}
#endif

         /* flag that first entry was recorded */
         pContext->isFirstRecorded = XTRUE;
    } /* handle first index entry */

	if(frame.type == I_FRAME)
	{
	status = MetaIndexRecordEntry (pContext->contextHandle,
									   frame.time,
									   frame.start,
									   (META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT),
									   frame.size);	
		incrementCounter(&(pContext->numRecordedIframe));
	}
	else if(frame.type == P_FRAME)
	{
        status = MetaIndexRecordEntry (pContext->contextHandle,
									   frame.time,
									   frame.start,
									   META_ENTRY_TYPE_PFRAME,
									   frame.size);	
		incrementCounter(&(pContext->numRecordedPframe));
	}
	pContext->frameInitialized = XFALSE;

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
	META_PRINT_3  (iframeDebug, "meta_ids setState(con=%#x): The FSM passed from %s to %s",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_STATE_STR[state]);
	
	pContext->detectionState = state ;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * initIFrame-- initializes the parameters  of the detected frame.
 *
 * This function receives the detection context and the parameters of the detected frame
 * and have to set it.
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		packetNum       the first packet number of the frame
 *		packetTime      the first packet time of the frame
 *		size            the size of the frame (0 if it's its beginning)	
 *
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS initFrame (DETECTION_CONTEXT   *pContext,
							   META_PACKET_NUM      packetNum,
							   META_TIME            packetTime,
							   FRAME_TYPE           frameType,
							   unsigned long        size)
{
	if(!size && (frameType == UNDEF))
	{
        META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids initFrame (state = %s): failed on context %#x.",
						  DETECTION_STATE_STR[pContext->detectionState],
						  pContext->contextHandle);    
		return(META_FAILURE);
	}
	if(!size && ((frameType == I_FRAME)||(frameType == P_FRAME)) )
	{
		
		if(pContext->frameInitialized == XTRUE)
		{ 
			META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids initFrame (state = %s): overwritting an initialized frame which hasn't been recorded.",
						  DETECTION_STATE_STR[pContext->detectionState]);
		}
        
		pContext->detectedFrame.start = packetNum;
		pContext->detectedFrame.time = packetTime;
		pContext->detectedFrame.type = frameType;

		if (frameType == P_FRAME)
	{
            incrementCounter(&(pContext->numDetectedPframe));
	}
	else
		{
            incrementCounter(&(pContext->numDetectedIframe));
		}

		pContext->frameInitialized = XTRUE;
	}
	else if(frameType == B_FRAME)
	{
		incrementCounter(&(pContext->numDetectedBframe));
	}
	else if (size != 0)
	{
		pContext->detectedFrame.size = size;
	}
	
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * setLastEventTime-- update the time value of the last (Time Code or BB) event
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		packetTime      the first packet time of the I-Frame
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
 *		packetNumber      the first packet number of the I-Frame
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
	pContext->contextHandle=META_NULL_HANDLE;		    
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
 * checkDistance-- checks the distance between the Time code Packet and
				   the first BB or between the first BB and the second	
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
static META_STATUS checkDistance (DETECTION_CONTEXT   *pContext,
								  META_PACKET_NUM      packetNumber)
{
	
	XI64	distance64;
	long	empty;
	XULONG  distance;
	
	XI64Sub(&distance64,&packetNumber, &(pContext->lastEventPacket));
	XI64GetLong(&distance64, &empty, &distance);

	if(distance > I_FRAME_DETECTION_MAX_DISTANCE)
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids checkDistance: The distance between the two last events was %d packets .",distance);
	

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getFrameType -- checks the current detected frame type
 *
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *      pMetaRaspEvent  -> the rasp event 
 *
 *
 * OUTPUTS
 *		returns			FRAME_TYPE 
 *
 ******************************************************************************/
static FRAME_TYPE getFrameType (DETECTION_CONTEXT   *pContext,
							    const XUCHAR *pPacketPayload)
{
	int currentBit;
	int pictureType;

	if(pContext->newTimeCodeFormat == XFALSE)
	{
		return(I_FRAME);
	}

	/* if pPacketPayload is NULL, search into the gop Map */
	if (pPacketPayload == NULL)
	{

        /* check if we already got the maximum number of frames that can be in the gop map */
		if( (pContext->mapIndex/8) > (MAP_LENGTH-1))
		{
            META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids getFrameType (state = %s): this is beyond the gop map !!",
						  DETECTION_STATE_STR[pContext->detectionState]);
		}
		else
		{
	/*
			Check if this is a B-Frame or a P-Frame. 
			Following an example to understand the formula.
			This is the situation of pContext->gopMap:
			 Byte 0    Byte 1            Byte 29
			 --------  --------          --------
			|10010010||01001001| . . . 	|01001001|	
			 --------  --------	         --------
			 The counter pContext->mapIndex begins at 0.

			 So if we want to check the first frame in the bit map :
			 (pContext->gopMap[(pContext->mapIndex / 8)]) &	(0x80 >> (mapIndex%8) )
			 = pContext->gopMap[0] & (0x80 >> 0)
			 = (10010010) & (10000000) = 0x80 
			 Since it's >0 it's a P-Frame.

			 If we want to check the frame 12 in the bit map:
			  pContext->mapIndex = 11
			 (pContext->gopMap[(pContext->mapIndex / 8)]) &	(0x80 >> (mapIndex%8) )
			 = pContext->gopMap[1] & (0x80 >> 3)
			 = (01001001) & (00010000) = 0
			 Since it's =0 it's a B-Frame.

	 */
			currentBit = (pContext->gopMap[(pContext->mapIndex / 8)]) &	(0x80 >> ((pContext->mapIndex)%8) );
			pContext->mapIndex ++;

			META_PRINT_3  (iframeDebug, "meta_ids getFrameType(con=%#x): mapIndex = %u, currentBit = %#x",
					  pContext->contextHandle,
					  pContext->mapIndex,
					  currentBit);

			if (currentBit > 0)
	{
                return(P_FRAME);
			}
			else
			{
                return(B_FRAME);
	}

		}
		return(UNDEF);
    }
	/*
	 since pPacketPayload isn't NULL, it's a frame after a Time code
	 so search the type in the picture type field in the time code payload
	 */
	else
	{
        /* Before the picture type field there are 6 bytes

		  ---------------------------------------------------------------------
	   | Prefix | CC / HD |   ADP  |Syntaxe	  |	 reserved = 4 bits            |
	   |2 bytes | 1 bytes |	2 bytes| Version  |	 data field flag = 1 bits     |
	   |        |         |        |  1 bytes |  picture type = 2 bits        |
	   |        |         |        |          |  drop frame flag = 1 bit      |
     	---------------------------------------------------------------------	

		*/
		
		pPacketPayload = pPacketPayload + 6;
		
		pictureType = pPacketPayload[0] & 0x06;
		
		if (pictureType == 2)
	{
			return(I_FRAME);
}
		else if(pictureType == 4)
		{
			return(P_FRAME);
		}
		else if(pictureType == 6)
		{
			return(B_FRAME);
	}
		else
		{
            META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids getFrameType (state = %s): invalid value of picture type !!",
						  DETECTION_STATE_STR[pContext->detectionState]);

			return(UNDEF);
		}

	}
}

/******************************************************************************
 *
 * isGopMap -- Update the gopMap in the context descriptor.
 *
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *      pMetaRaspEvent  -> the rasp event 
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS isGopMap	  (DETECTION_CONTEXT   *pContext,
							   unsigned int		    payloadLength,
							   const XUCHAR		   *pPacketPayload)
{

	int picType;

	/* the picture type in the new time code packet is in the 7th bytes 
	   so if the payload is more little than 7 bytes, there sin't this information	
	*/
	if(payloadLength < 7)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids isGopMap(con=%#x): payload too short (= %u)",
					  pContext->contextHandle,
					  payloadLength);

		return(META_FAILURE);
	}
	/* Check that the BB=0 and that CF=1 */
	if( ((pPacketPayload[0] & 0x20) != 0x20) || ((pPacketPayload[0] & 0x40) != 0) )
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids isGopMap(con=%#x): 1st byte of the time code payload = %#x",
					  pContext->contextHandle,
					  pPacketPayload[0]);

		return(META_FAILURE);
	}
	
	/*Check that CC and HD are 0*/
	if (pPacketPayload[2] != 0)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids isGopMap(con=%#x): CC/HD = %#x",
					  pContext->contextHandle,
					  pPacketPayload[2]);

		return(META_FAILURE);
	}
	
	/* Check that CFF = 1*/
	if( (pPacketPayload[3] & 0x40) != 0x40 )
	{
        META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids isGopMap(con=%#x): wrong CFF - 4th byte of the time code payload = %#x",
					  pContext->contextHandle,
					  pPacketPayload[3]);

		return(META_FAILURE);
	}

	/* Check the AFID */
	if( (pPacketPayload[3] & 0x3F)!= 0x04 )
	{
        META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids isGopMap(con=%#x): invalid AFID - 4th byte of the time code payload = %#x",
					  pContext->contextHandle,
					  pPacketPayload[3]);

		return(META_FAILURE);
	}

	/* Check the length of the Time code section (AFS) */
	if( pPacketPayload[4] < 9 )
{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids isGopMap(con=%#x): time code section too short (lenght = %#x)",
					  pContext->contextHandle,
					  pPacketPayload[4]);
	
		return(META_FAILURE);
	}
	
	/* Check the version number */
	if (pPacketPayload[5] != 0x01 )
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ids isGopMap(con=%#x): invalid version number = %#x",
					  pContext->contextHandle,
					  pPacketPayload[5]);

		return(META_FAILURE);
	}

	/* Get the picture type and return it */
	picType = pPacketPayload[6] & 0x06;

	if(picType == 0)
	{
		META_PRINT_2  (iframeDebug, "meta_ids isGopMap(con=%#x): old time code format (picType = %d)",
					  pContext->contextHandle,
					  picType);

		pContext->newTimeCodeFormat = XFALSE;

	}
	else
	{
		META_PRINT_2  (iframeDebug, "meta_ids isGopMap(con=%#x): new time code format (picType = %#x)",
					  pContext->contextHandle,
					  picType);

		pContext->newTimeCodeFormat = XTRUE;

	}
	return(META_SUCCESS);


}

/******************************************************************************
 *
 * readGopMap -- Update the gopMap in the context descriptor.
 *
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *      pMetaRaspEvent  -> the rasp event 
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS readGopMap (DETECTION_CONTEXT   *pContext,
							   const XUCHAR *pPacketPayload)
{
	/* the GOP MAP is 16 bytes from the first byte of the payload :
	    ---------------------------------------------------------------------
	   | Prefix | CC / HD |   ADP  |		 |	TC Data | GOP len |  BitMap  |
	   |2 bytes | 1 bytes |	2 bytes| 2 bytes |	+ PTS	| 2 bytes |	30 bytes |
	   |        |         |        |         |  7 bytes |         |          |
	    ---------------------------------------------------------------------
*/
	int i;

	pPacketPayload = pPacketPayload + 16;

	memcpy(pContext->gopMap,pPacketPayload,MAP_LENGTH);

	pContext->mapIndex = 0;
    
	META_PRINT_1  (iframeDebug, "meta_ids readGopMap(con=%#x): ",
					pContext->contextHandle);
	
	for (i=0;i<MAP_LENGTH;i++)
	{
		META_PRINT_1  (iframeDebug,"%#x",pContext->gopMap[i]);
	}

	return(META_SUCCESS);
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
static META_STATUS incrementCounter(XULONG *pCount)
{
	(*pCount)++;

	return(META_SUCCESS);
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

/*===========================================================================*/
META_STATUS MetaIFrameDSSStat	(META_CONTEXT		contextHandle,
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
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ids MetaIFrameDSSStat failed on context %#x", contextHandle);
		return(META_FAILURE);
	}

	if(pContext->contextHandle != contextHandle)
	{
		return(META_SUCCESS);
	}

	META_PRINT_4  (moduleDebug, "meta_ids MetaIFrameDSSStat(con=%#x): video scid = %u, number of recorded IFrame: %d / %d",
							  pContext->contextHandle,		
							  pContext->videoScid,			
							  pContext->numRecordedIframe ,        
							  pContext->numDetectedIframe);

	META_PRINT_4  (moduleDebug, "meta_ids MetaIFrameDSSStat(con=%#x): video scid = %u, number of recorded PFrame: %d / %d",
							  pContext->contextHandle,		
							  pContext->videoScid,			
							  pContext->numRecordedPframe ,        
							  pContext->numDetectedPframe);

	META_PRINT_4  (moduleDebug, "meta_ids MetaIFrameDSSStat(con=%#x): video scid = %u, number of recorded BFrame: %d / %d",
							  pContext->contextHandle,		
							  pContext->videoScid,			
							  pContext->numRecordedBframe ,        
							  pContext->numDetectedBframe);

	return(META_SUCCESS);
}
