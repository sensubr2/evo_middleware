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

#define FILE_NAME			"$Workfile:$"
#define FILE_VERSION		"$Revision:$"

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


/*
  Defines the delay in miliseconds that if it exceeded without detection of PUSI Packet, RAI packet, 
  or ESPI packet we should fall back to time-based Index File generation. 	
*/

#define I_FRAME_DETECTION_DELAY	3000



/******************** TYPE DEFINITIONS ****************************************/
 
/*
  Frame type
*/

typedef struct
{
	META_PACKET_NUM		start;			/* Starting packet of the frame*/
	unsigned long		size;			/* Size of frame in packets */
	unsigned short		position;		/* The frame count since the beginning of the test */
	META_TIME			time;			/* The time of the frame */
} FRAME_TYPE;


 /*
  Define the different STATE for the I-Frame detection
 */

typedef enum 
{
	DETECTION_STATE_IDLE,
	DETECTION_STATE_WAITING_FOR_FIRST_PUSI,
	DETECTION_STATE_WAITING_FOR_RAI,
	DETECTION_STATE_WAITING_FOR_SECOND_PUSI,
	DETECTION_STATE_WAITING_FOR_THIRD_PUSI,
	DETECTION_STATE_TIME_BASED_INDEXING
} DETECTION_STATE;


static char *DETECTION_STATE_STR[] =
{
	"IDLE",
	"WAITING_FOR_FIRST_PUSI",
	"WAITING_FOR_RAI",
	"WAITING_FOR_SECOND_PUSI",
	"WAITING_FOR_THIRD_PUSI",
	"TIME_BASED_INDEXING"
};



/*
  Define the different EVENTS for the I-Frame detection
 */


typedef enum 
{
	DETECTION_EVENT_STOP_NOTIFY,
	DETECTION_EVENT_START_NOTIFY,
	DETECTION_EVENT_PUSI,
	DETECTION_EVENT_RAI,
	DETECTION_EVENT_OTHER
} DETECTION_EVENT;



static char *DETECTION_EVENT_STR[] =
{
	"STOP_NOTIFY_EVENT",
	"START_NOTIFY_EVENT",
	"PUSI_ARRIVED_EVENT",
	"RAI_ARRIVED_EVENT",
	"OTHER_EVENT"
};

/*
   Entire detection context
 */

typedef struct
{
	META_CONTEXT				contextHandle;			/* Metadata context */
	META_PID					videoPid;				/* PID to filter for PUSI, RAI and ESPI events */
	META_TIME					firstPusiTime;			/* The time of the last PUSI packet */
	META_PACKET_NUM				firstPusiPacket;		/* The packet number of the last PUSI packet*/
	META_PACKET_NUM				secondPusiPacket;		/* The packet number of the second pusi in the state machine*/
	META_TIME					secondPusiTime;			/* The time of the second pusi in the state machine*/
	META_TIME					lastEventTime;			/* The time of the last PUSI, RAI or ESPI event*/ 
	DETECTION_STATE				detectionState;			/* Step in the detection state machine*/
	FRAME_TYPE					Iframe;					/* The I-Frame detected*/ 
    META_ENTRY_TYPE				IFrameType;				/* Precises if it's an I-Frame or an RAP*/  
} DETECTION_CONTEXT;


/******************** LOCAL FUNCTION PROTOTYPES *******************************/


static void startRecordNotify (META_CONTEXT           contextHandle,                                    
							   XCONNECTION            connectionHandle,
							   META_FILE_DIR			src_url);

static void stopRecordNotify	(META_CONTEXT			contextHandle);



static int raspNotify (META_CONTEXT	            contextHandle,
                       const META_RASP_EVENT   *pMetaRaspEvent);



static META_STATUS setState (DETECTION_CONTEXT   *pContext,
							 DETECTION_STATE      state); 



static META_STATUS initIFrame (DETECTION_CONTEXT   *pContext,
							   unsigned long        size);



static META_STATUS setLastEventTime (DETECTION_CONTEXT   *pContext,
							         META_TIME            packetTime);



static META_STATUS setSecondPusi (DETECTION_CONTEXT   *pContext,
								  META_TIME            packetTime,
    							  META_PACKET_NUM      packetNumber);



static META_STATUS savePusi (DETECTION_CONTEXT   *pContext,
							 META_TIME            packetTime,
							 META_PACKET_NUM      packetNum);



static META_STATUS resetDetectionContext (DETECTION_CONTEXT   *pContext);



							              
static XULONG  computeSize(META_PACKET_NUM  firstPacket,
						   META_PACKET_NUM  secondPacket);


static int checkTimeDiff(DETECTION_CONTEXT   *pContext,
					     META_TIME            packetTime);


static int handleOtherEvent(DETECTION_CONTEXT             *pContext,
							const META_RASP_EVENT         *pMetaRaspEvent);


static META_STATUS setIFrameType (DETECTION_CONTEXT   *pContext,
							      META_ENTRY_TYPE     type);



static META_STATUS recordIFrame (DETECTION_CONTEXT  *pContext,
                                 FRAME_TYPE          IFrame);



static META_STATUS detectFSM (DETECTION_CONTEXT             *pContext,
                              DETECTION_EVENT               detectedEvent,
							  const META_RASP_EVENT         *pMetaRaspEvent);
 


static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext);





/******************** MODULE-LEVEL DATA ***************************************/

/*
  moduleDebug may be set to 0, at run time, to suppress printing of debug
  messages from this module.
  iframeDebug may be set to META_MESSAGE_DEBUG to print debug messages
  that we normally don't bother with.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		iframeDebug = 0;

static DETECTION_CONTEXT		DetectContext[META_MAX_CONTEXTS];



/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaIFrameAVCInit -- module initialization
 *
 * This function initializes the module.  This involves any required
 * initialization of static data within the module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
            
META_STATUS MetaIFrameAVCInit	(void)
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
	if ((status = MetaRegAppRecordNotify(startRecordNotify, stopRecordNotify)) != META_SUCCESS)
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
 * startRecordNotify -- Starts an I-Frame detection recording session
 *
 * This function is called when the metadata starts a recording and needs
 * I-Frame detection indecies
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording or playback
 *		connectionHandle	X-Connection for the Record/Play
 *		src_url				source of data
 *		dest_url			destination (use) for the data
 *
 * OUTPUTS
 *		none
 *		
 *		Detection context is initialized
 *
 ******************************************************************************/

static void startRecordNotify	(META_CONTEXT			contextHandle,
						    	 XCONNECTION			connectionHandle,
							     META_FILE_DIR			src_url)

{
	DETECTION_CONTEXT		   *pContext;
	META_STATUS					metaStatus;
	XSTATUS						raspStatus;

	 META_TRANSPORT_STREAM_TYPE		tsType;
	 META_ENCODING_STREAM_TYPE		encType;
	 
	 
	/* Check out if the stream type (encoding and transport) is appropriate */
	
	if( (metaStatus=MetaMwGetTransportStreamType (contextHandle, &tsType)) != META_SUCCESS || 
		(tsType == META_TRANSPORT_STREAM_UNDEF))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv startNotify: Transport Stream unknown!");
		return;
	} 

	if( (metaStatus=MetaMwGetEncodingStreamType (contextHandle, &encType)) != META_SUCCESS || 
		(encType == META_ENCODING_STREAM_UNDEF))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv startNotify: Encoding Stream unknown!");
		return;
	} 

	
	if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_AVC) )
	{
		MetaUtlPrintf(moduleDebug, "meta_idv startNotify: Irrelevant stream.");		

		return;
	}

	/* If it's a relevant stream , get a context. */
	if (getContextByMeta(contextHandle, &pContext) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv startNotify failed on context %x", contextHandle);
		return;
	}	


	/*
	  Set PUSI and RAI filter for video Pid
	 */
	
	if (((metaStatus = MetaMwGetPid(contextHandle, META_VIDEO_PID, &pContext->videoPid)) != META_SUCCESS) ||
		(pContext->videoPid == META_INVALID_PID))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv startNotify: Video PID unknown!");
		return;
	}
	
	if ((raspStatus = RaspAddPidFilter(connectionHandle, pContext->videoPid, ( COMMON_PAYLOAD_UNIT_START_INDICATOR | 
		COMMON_RANDOM_ACCESS_INDICATOR ), RASP_EVENT_TYPE)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv startNotify: RaspAddPidFilter for returned status = %u!",
					  raspStatus);
		return;
	}
	

	MetaUtlPrintf(moduleDebug, "meta_idv startNotify: Record context %u, video PID %u",
				  contextHandle,
				  pContext->videoPid);

	
	pContext->contextHandle = contextHandle;
	
	setState (pContext,DETECTION_STATE_WAITING_FOR_FIRST_PUSI);
	

	MetaUtlSetInvalidUI64(&pContext->firstPusiTime);
	MetaUtlSetInvalidUI64(&pContext->firstPusiPacket);
	MetaUtlSetInvalidUI64(&pContext->secondPusiPacket);
	MetaUtlSetInvalidUI64(&pContext->secondPusiTime);

	XI64SetLong(&pContext->lastEventTime, 0 ,0);

	return;
}



/******************************************************************************
 *
 * stopRecordNotify -- Stops an I-Frame detection recording session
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
	DETECTION_CONTEXT *pContext;
	META_STATUS       status;

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getContextByMeta(contextHandle, &pContext)) != META_SUCCESS )
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv stopNotify failed on context %x", contextHandle);
		return;
	}
	if(pContext->contextHandle != contextHandle)
	{
		MetaUtlPrintf(moduleDebug, "meta_idv stopNotify: Not active for Context %x", contextHandle);
		return;
	}

	MetaUtlPrintf(moduleDebug, "meta_idv stopNotify Stopping record on context %x", contextHandle);

	detectFSM(pContext,DETECTION_EVENT_STOP_NOTIFY,NULL );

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
	int                        pusiEvent;
	int                        raiEvent;
	int						   status = 1;
	

	
	/*
	 Get the detection context using the Metadata context
	 */
	if (getContextByMeta(contextHandle, &pContext ) != META_SUCCESS)
	{
		status = 0;
	}
	else if(pContext->contextHandle != contextHandle)
	{
		status = 0;
	}
	else
	{
	
		/*Check whether this is an event for us */
		if (pMetaRaspEvent->pid != pContext->videoPid)
		{
			pusiEvent = 0;
			raiEvent = 0;
		}
		
		else
		{
			
			pusiEvent = (pMetaRaspEvent->eventDescriptor & COMMON_PAYLOAD_UNIT_START_INDICATOR);
			raiEvent = (pMetaRaspEvent->eventDescriptor & COMMON_RANDOM_ACCESS_INDICATOR);
		}	

		/* If , in the same packet, the PUSI bit is set and 
		  also the RAI , the RASP send just one event which includes all the events*/
		if (pusiEvent)
		{
			status = detectFSM (pContext,DETECTION_EVENT_PUSI,pMetaRaspEvent);
		}

		if(raiEvent)
		{
			status = detectFSM (pContext,DETECTION_EVENT_RAI,pMetaRaspEvent);
		}		
			
		if(!pusiEvent && !raiEvent)
		{
			status = detectFSM (pContext,DETECTION_EVENT_OTHER,pMetaRaspEvent);
		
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
					  DETECTION_EVENT            detectedEvent,
                      const META_RASP_EVENT     *pMetaRaspEvent)
{

	/*If we are performing I-Frame detection status = 1 otherwise status=0 */
	int status = 1;
	
	unsigned long size;

	
	MetaUtlPrintf(iframeDebug, "meta_idv detectFSM(con=%u): state = %s, detected event = %s.",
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
					savePusi(pContext,pMetaRaspEvent->time,pMetaRaspEvent->packetNumber);
					
					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI);
					
					/* we always save the last event for time computing between the events */
					setLastEventTime(pContext,pMetaRaspEvent->time);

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
				{
					setLastEventTime(pContext,pMetaRaspEvent->time);
					
					break;
				}
				case DETECTION_EVENT_OTHER:
				{
					status = handleOtherEvent(pContext,pMetaRaspEvent);
					
					break;
				}
				default:
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv detectFSM : state = %s, unexpected event .",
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
					
					savePusi(pContext,pMetaRaspEvent->time,pMetaRaspEvent->packetNumber);
					
					setLastEventTime(pContext,pMetaRaspEvent->time);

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
				{

					setState(pContext,DETECTION_STATE_WAITING_FOR_SECOND_PUSI);
					
					setLastEventTime(pContext,pMetaRaspEvent->time);
					
					/* RAI bit = Random Access point and I-Frame */
					setIFrameType (pContext,(META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT) );					
									
					break;
				}
				case DETECTION_EVENT_OTHER:
				{
				
					status = handleOtherEvent(pContext,pMetaRaspEvent);
					
					break;
				}
				default:
				{
					
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv detectFSM : state = %s, unexpected event .",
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
					
					setLastEventTime(pContext,pMetaRaspEvent->time);

					setSecondPusi(pContext,pMetaRaspEvent->time,pMetaRaspEvent->packetNumber);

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
				{
					setLastEventTime(pContext,pMetaRaspEvent->time);
					
					break;
				}
				case DETECTION_EVENT_OTHER:
				{
					status = handleOtherEvent(pContext,pMetaRaspEvent);
					
					break;
				}
				default:
				{
					
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv detectFSM : state = %s, unexpected event .",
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
					size = computeSize(pContext->firstPusiPacket,pMetaRaspEvent->packetNumber);

					initIFrame (pContext,size);

					recordIFrame (pContext,pContext->Iframe);
					
					savePusi(pContext,pMetaRaspEvent->time,pMetaRaspEvent->packetNumber);

					setLastEventTime(pContext,pMetaRaspEvent->time);
					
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

					setLastEventTime(pContext,pMetaRaspEvent->time);

					/* RAI bit = Random Access Point and I-Frame */
					setIFrameType (pContext,META_ENTRY_TYPE_IFRAME | META_ENTRY_TYPE_APOINT);
					
					break;
				}
				case DETECTION_EVENT_OTHER:
				{
				
					status = handleOtherEvent(pContext,pMetaRaspEvent);

					break;
				}
				default:
				{
					
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv detectFSM : state = %s, unexpected event .",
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
				
					savePusi(pContext,pMetaRaspEvent->time,pMetaRaspEvent->packetNumber);
					
					setState(pContext,DETECTION_STATE_WAITING_FOR_RAI);
					
					setLastEventTime(pContext,pMetaRaspEvent->time);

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
				case DETECTION_EVENT_OTHER:
				{
					status = 0;

					break;
				}				
				default:
				{
					
					MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv detectFSM : state = %s, unexpected event .",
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
	MetaUtlPrintf(iframeDebug, "meta_idv setState(con=%u): The FSM passed from %s to %s",
					  pContext->contextHandle,
					  DETECTION_STATE_STR[pContext->detectionState],
					  DETECTION_STATE_STR[state]);
	
	pContext->detectionState = state ;
	return(META_SUCCESS);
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
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/

static META_STATUS initIFrame (DETECTION_CONTEXT   *pContext,
							   unsigned long        size)
{
	
	pContext->Iframe.start = pContext->firstPusiPacket;
	
	pContext->Iframe.time = pContext->firstPusiTime;
	
	pContext->Iframe.size = size;
	
	return(META_SUCCESS);
}



/******************************************************************************
 *
 * setLastEventTime-- update the time value of the last (PUSI,RAI or ESPI) event
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		packetTime       time of the last event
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
 * setSecondPusi -- update the packet number and the time of the second pusi 
 *                        in the state machine.
 *
 * INPUTS
 *		pContext		  -> the Detection Context 
 *		packetNumber      the packet number of the second pusi
 *      packetTime        the time of the second Pusi
 *
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ************************************************************************************/

static META_STATUS setSecondPusi (DETECTION_CONTEXT   *pContext,
								  META_TIME            packetTime,
								  META_PACKET_NUM      packetNumber)
							

{
	pContext->secondPusiPacket = packetNumber;
	pContext->secondPusiTime = packetTime;
	return(META_SUCCESS);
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
 * OUTPUTS
 *		returns			META_SUCCESS 
 *
 ******************************************************************************/

static META_STATUS savePusi (DETECTION_CONTEXT   *pContext,
							 META_TIME            packetTime,
							 META_PACKET_NUM      packetNum)
{

	pContext->firstPusiPacket = packetNum;
	
	pContext->firstPusiTime = packetTime;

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
	
	XI64	 delay64;
	XULONG   delay;
	long	 empty;
	int status = 0;


	XI64Sub(&delay64,&packetTime,&(pContext->lastEventTime));
	XI64GetLong(&delay64, &empty, &delay);

	if( delay > I_FRAME_DETECTION_DELAY )
	{		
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

static int handleOtherEvent(DETECTION_CONTEXT             *pContext,
							const META_RASP_EVENT         *pMetaRaspEvent)
{
	int delay;
	int status = 1;
		
	/* we compute the time from the last event and if the maximal time exceeded 
	   checkTimeDiff returns 1 and the state change into Time Based .		
	*/
	delay = checkTimeDiff(pContext,pMetaRaspEvent->time);

	if (delay)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv detectFSM : state = %s, delay is exceeded.",
		DETECTION_STATE_STR[pContext->detectionState]);
	
		setState(pContext,DETECTION_STATE_TIME_BASED_INDEXING);
	
		status = 0;		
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
 *
 * OUTPUTS
 *		returns		    META_SUCCESS
 *
 ******************************************************************************/

static META_STATUS setIFrameType (DETECTION_CONTEXT   *pContext,
								  META_ENTRY_TYPE     type)
{
	pContext->IFrameType = type;

	return(META_SUCCESS);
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
	
	META_STATUS             status = META_SUCCESS;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	
	
	MetaUtlPrintf(iframeDebug, "meta_idv recordIFrame(con=%u): time=%s, pkt=%s.",
					  pContext->contextHandle,
					  MetaUtlXi64ToHex(IFrame.time,hex64Buffer),
					  MetaUtlXi64ToHex(IFrame.start,hex64Buffer2));
	
	
	status = MetaIndexRecordEntry (pContext->contextHandle,
									   IFrame.time,
									   IFrame.start,
									   pContext->IFrameType,
									   IFrame.size);	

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

/******************************************************************************
 *
 * MetaIFrameAVCStat -- print information about a context
 *
 * This function shows the current status of a context.
 *
 * INPUTS
 *		context				Context number
 *		fullStat            to show a partial or a complete desciption	
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/


META_STATUS MetaIFrameAVCStat	(META_CONTEXT		contextHandle,
								 int				fullStat)
{

	DETECTION_CONTEXT		   *pContext;

	/*
	  Get the Context, returning failure on error.
	 */
	if ( getContextByMeta(contextHandle, &pContext) != META_SUCCESS )
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_idv MetaIFrameAVCStat failed on context %x", contextHandle);
		return(META_FAILURE);
	}
	if(pContext->contextHandle != contextHandle)
	{
		MetaUtlPrintf(moduleDebug, "meta_idv MetaIFrameAVCStat failed on context %x", contextHandle);
		return(META_FAILURE);
	}

	return(META_SUCCESS);
}
