/******************************************************************************
 *
 * Meta_rsp.c -- XTV Services (Metadata) RASP Interface source file
 *
 * This file contains functions that provide the interface between XTV Services
 * (Metadata) and the RASP software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 28-11-04 14:17 $
 *					 $Revision: 50 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_rsp.c $"

static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include "rasp_hil.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_sup.h"
#include "meta_rsp.h"
#include "porting.h"


/*
  Define parameters for the RASP High Level task.  The stack size is based on a
  suggestion by Aharon Rozenhauz, and may be changed in the future as needed.
 */
#define TASK_STACK_SIZE			8000

/*
  Define the PID-independent events that we want to receive.
 */
#define NON_PID_EVENT_MASK		(COMMON_FIRST_RECORDED_PACKET | COMMON_INTERNAL_RASP_TICK)

/*
  Define the maximum number of Event Notification Functions that may be
  registered.
 */
#define MAX_EVENT_NOTIFY_FUNCS	6

/******************** TYPE DEFINITIONS ****************************************/

typedef struct
{
	META_CONTEXT			masterConHandle;
	XCONNECTION				connectionHandle;
	META_PID				pcrPid;
	XULONG					pcrEvents;
	XULONG					pcrLast;
	XULONG					ticksAtPcrLast;
	XI64					pcrSinceFirst;
	XI64					ticksSinceFirstPcr;
	int						pcrDeviationMin;
	int						pcrDeviationMax;
	META_PACKET_NUM			lastEventPacket;
	META_TIME				lastEventTime;
	META_TIME				accumulatedTime;
	XULONG					ticksAtAccumulated;
	XULONG					maxIntervalPackets;
	XULONG					maxIntervalTicks;
	XULONG					lastTicks;
} RASP_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			src_url);

static void stopRecordNotify	(META_CONTEXT			masterConHandle);

static void raspEventNotify	(XCONNECTION			    connectionHandle,
							 const COMMON_RASP_EVENT   *pRaspEvent,
							 const XUCHAR		       *pPacketPayload,
							 unsigned int			    payloadLength);

static void raspOtherNotify	(XCONNECTION			connectionHandle,
							 RHI_NOTIFY_ID			notifyId,
							 const char			   *message);

static META_STATUS validateEvent	(RASP_CONTEXT	        	   *pContext,
									 const COMMON_RASP_EVENT	   *pRaspEvent);

static META_STATUS processEventPcr	(RASP_CONTEXT       		   *pContext,
									 const COMMON_RASP_EVENT	   *pRaspEvent);

static META_STATUS resetContext	(RASP_CONTEXT		   *pContext);

static META_STATUS getContextByConnection	(XCONNECTION			connectionHandle,
											 RASP_CONTEXT		  **ppContext);

static META_STATUS getContextByMeta	(META_CONTEXT			masterConHandle,
									 RASP_CONTEXT		  **ppContext);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

static META_FN_RASP_EVENT_NOT		aEventNotifyFuncs[MAX_EVENT_NOTIFY_FUNCS];
static int							numEventNotifyFuncs = 0;

static XULONG						raspTicksPerSecond;
static XI64							raspTicksPerSecond64;
static XI64							pcr32PerSecond64;
static XI64							msecPerSecond64;

static XULONG						maxPacketsBetweenEvents;
static XULONG						maxTicksBetweenEvents;

static RASP_CONTEXT					RaspContext[META_MAX_CONTEXTS];

static META_OS_SEMAPHORE		   semInit;

/* XFALSE if the init process failed and XTRUE otherwise */
static XBOOL                        initStatus;

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaRaspInit -- Metadata-Rasp interface initialization
 *
 * This function is called at initialization time, to perform all necessary
 * initialization for this module.
 *
 * INPUTS
 *		maxBufferedEvents		events that may be buffered at RASP High Level
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRaspInit	(unsigned int				maxBufferedEvents)
{
	META_STATUS				metaStatus;
	RASP_CONTEXT		   *pContext;
	COMMON_RASP_CAPS		raspCapabilities;
	XSTATUS					raspStatus;
	int						osStatus;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  First initialize the Context.
	 */
	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		pContext->masterConHandle = META_NULL_HANDLE;
	}
	/*Init of initStatus*/
	initStatus = XFALSE;

	/* 
	   Create a new semaphore for use only at init time in meta_rsp.
	   The semaphore is initially locked (0).  	
	*/
	if ((osStatus = NDS_OS_CreateSemaphore(&semInit, 0)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaRaspInit: NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);
		return(META_FAIL_RTOS);
	}
	

	if ((raspStatus = RaspHighInit(maxBufferedEvents,
								   TASK_STACK_SIZE,
								   raspEventNotify,
								   raspOtherNotify,
								   &raspCapabilities)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "RaspHighInit returned status %u.",
					  raspStatus);

		if ((osStatus = NDS_OS_ReleaseSemaphore(semInit)) != NDS_OS_STATUS_OK)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR,
						  "RaspHighInit: NDS_OS_ReleaseSemaphore returned status %d!",
						   osStatus);
		}

		return(META_FAIL_RASP_HIGH_LEVEL);
	}
	
	if ((osStatus = NDS_OS_RequestSemaphore(semInit)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR,
					  "RaspHighInit: NDS_OS_RequestSemaphore returned status %d!",
					   osStatus);
		return(META_FAIL_RTOS);
	}
	if ((osStatus = NDS_OS_ReleaseSemaphore(semInit)) != NDS_OS_STATUS_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR,
					  "RaspHighInit: NDS_OS_ReleaseSemaphore returned status %d!",
					   osStatus);
		return(META_FAIL_RTOS);
	}
	if(initStatus != XTRUE)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "The rasp high init process failed !!");
		return(META_FAIL_RASP_HIGH_LEVEL);
	}

	raspTicksPerSecond = raspCapabilities.event_timer_rate;
	XI64SetLong(&raspTicksPerSecond64, 0, raspTicksPerSecond);
	XI64SetLong(&pcr32PerSecond64, 0, 45000);
	XI64SetLong(&msecPerSecond64, 0, 1000);

	/*
	  Set maximum time between Events in a recording, for detecting errors in
	  the RASP Low Level Component.
		maxTicksBetweenEvents	- 1/2 second
		maxPacketsBetweenEvents	- 1/2 second of data at approximately 16 MHz
	 */
	maxTicksBetweenEvents	= raspTicksPerSecond / 2;
	maxPacketsBetweenEvents	= 50000;

	/*
	  Now register for notification of Context opening and closing, to act on
	  start and stop of Recording.
	 */
	if ((metaStatus = MetaRegAppRecordNotify(startRecordNotify, stopRecordNotify)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaRaspRegEventNotify -- register Event notification function
 *
 * This function is called at initialization time, to save a pointer to a
 * Event Notification Function, which is called when an event is received from
 * the RASP High Level Component.
 *
 * Up to MAX_EVENT_NOTIFY_FUNCS functions may be registered for notification.
 *
 * INPUTS
 *		fnEventNotify			Event notification function
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaRaspRegEventNotify	(META_FN_RASP_EVENT_NOT		fnEventNotify)
{

	if (numEventNotifyFuncs >= MAX_EVENT_NOTIFY_FUNCS)
	{
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aEventNotifyFuncs[numEventNotifyFuncs++] = fnEventNotify;

	return(META_SUCCESS);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * startRecordNotify -- start RASP processing for a recording
 *
 * This function is called at the start of Recording or Playback.  If the
 * former, the function initiates RASP processing for it.
 *
 * We assume that if any start notification function must be called before the
 * RASP is started, it will have been called before this one.  This function
 * acquires and releases the Context semaphore before starting the RASP, so that
 * any preceding start notification function may block RASP start by holding
 * that semaphore.
 *
 * INPUTS
 *		src_url				source of data
 *		dest_url			destination (use) for the data
 *
 * OUTPUTS
 *		returns			META_SUCCESS if processing started,
 *						failure status if not
 *
 ******************************************************************************/

static void startRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			src_url)
{
	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	RASP_CONTEXT		   *pContext;
	META_TRANSPORT_STREAM_TYPE		tsType;
	META_ENCODING_STREAM_TYPE		encType;
	META_STREAM_PROPERTIES          properties;

	RASP_TS_MODE				    rspTsMode;

	MetaUtlPrintf(moduleDebug, "meta_rsp startRecordNotify (con=%x, xcon=%u) ...",
				  masterConHandle,
				  connectionHandle);

	if( (metaStatus=MetaMwGetTransportStreamType (masterConHandle, &tsType)) != META_SUCCESS || 
					(tsType == META_TRANSPORT_STREAM_UNDEF))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_rsp startRecordNotify: Transport Stream unknown!");
		return;
	} 

	if( (metaStatus=MetaMwGetEncodingStreamType (masterConHandle, &encType)) != META_SUCCESS || 
					(encType == META_ENCODING_STREAM_UNDEF))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_rsp startRecordNotify: Encoding Stream unknown!");
		return;
	} 

	if( (metaStatus=MetaMwGetStreamProperties (masterConHandle, &properties)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_rsp startRecordNotify : MetaMwGetStreamProperties returned status = %u.",
			metaStatus);
		return;
	} 

	/*
	  Get an available RASP Context Descriptor, returning error if none.
	 */
	if (((metaStatus = getContextByMeta(masterConHandle, &pContext)) != META_SUCCESS) ||
		(pContext->masterConHandle != META_NULL_HANDLE))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_rsp startRecordNotify can't allocate Context %u!",
					  masterConHandle);
		return;
	}

	/*
	  Now set up the RASP Context for this Recording.
	 */
	pContext->masterConHandle		= masterConHandle;
	pContext->connectionHandle	= connectionHandle;
	MetaUtlSetInvalidUI64(&pContext->accumulatedTime);

	/*
	  Set filter for PCRs, if we want to test this.
	 */
#ifdef PCR_EVENT_TEST
	if (((metaStatus = MetaMwGetPid(masterConHandle, META_PCR_PID, &pContext->pcrPid)) == META_SUCCESS) &&
		(pContext->pcrPid != META_INVALID_PID))
	{
		MetaUtlPrintf(moduleDebug, "meta_rsp startRecordNotify: PCR PID %u.",
					  pContext->pcrPid);
		if ((raspStatus = RaspAddPidFilter(connectionHandle, pContext->pcrPid, COMMON_PCR_FLAG, RASP_EVENT_TYPE)) != X_OK)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_rsp startRecordNotify: RaspAddPidFilter for PCR PID returned status = %u!",
						  raspStatus);
		}
	}
#else
	pContext->pcrPid = META_INVALID_PID;
#endif
	pContext->pcrEvents = 0;

	/*
	  Start RASP processing, after making sure that all pre-requisite processing
	  has finished.
	 */
	if (MetaUtlAcquireContextSem(masterConHandle) == META_SUCCESS)
	{
		MetaUtlReleaseContextSem(masterConHandle);
	}

	if(tsType == META_TRANSPORT_STREAM_MPEG2)
	{
		rspTsMode = RASP_TS_MODE_MPEG2;
	}
	else
	{
		rspTsMode = RASP_TS_MODE_DSS;
	}

	if( (tsType == META_TRANSPORT_STREAM_MPEG2) && (encType == META_ENCODING_STREAM_MPEG2) &&
		(properties == META_STREAM_PROPERTIES_ALWAYS_CLEAR) )
	{
		if ((raspStatus = RaspStart(connectionHandle, NON_PID_EVENT_MASK, INDEXER_EVENT_TYPE, rspTsMode)) != X_OK)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "RaspStart returned status %u.",
						raspStatus);
			return;
		}
	}
	else
	{
		if ((raspStatus = RaspStart(connectionHandle, NON_PID_EVENT_MASK, RASP_EVENT_TYPE, rspTsMode)) != X_OK)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "RaspStart returned status %u.",
						  raspStatus);
			return;
		}
	}

	/*
	  Now Attach to the Recording.  This ensures that it will remain active
	  (with the files open) until we've Detached from it.
	 */
	if ((metaStatus = MetaRecordAttach(masterConHandle)) != META_SUCCESS)
	{
		return;
	}

	return;
}


/******************************************************************************
 *
 * stopRecordNotify -- stop RASP processing for a recording
 *
 * This function is called at the end of Recording or Playback.  If the
 * former, the function terminates RASP processing for it.
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording
 *
 * OUTPUTS
 *		returns			META_SUCCESS if processing stopped,
 *						failure status if not
 *
 ******************************************************************************/

static void stopRecordNotify	(META_CONTEXT			masterConHandle)
{
	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	RASP_CONTEXT		   *pContext;

	MetaUtlPrintf(moduleDebug, "meta_rsp stopRecordNotify (con=%x) ...",
				  masterConHandle);

	/*
	  Get the RASP Descriptor for the Context.
	 */
	if (((metaStatus = getContextByMeta(masterConHandle, &pContext)) != META_SUCCESS) ||
		(pContext->masterConHandle != masterConHandle))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_rsp stopRecordNotify can't find Context %u!",
					  masterConHandle);
		return;
	}

	/*
	  Stop RASP processing for the Connection, after acquiring the Start/Stop
	  semaphore (which will be released by resetContext below).
	 */
	if (MetaUtlAcquireContextSem(META_NULL_HANDLE) != META_SUCCESS)
	{
		return;
	}
	if ((raspStatus = RaspStop(pContext->connectionHandle)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "RaspStop returned status %u.",
					  raspStatus);
		MetaUtlReleaseContextSem(META_NULL_HANDLE);
		return;
	}

	/*
	  Detach from the Context.  If resetContext hasn't yet released the
	  Start/Stop semaphore, this will block on it.
	 */
	MetaRecordDetach(pContext->masterConHandle);

	/*
	  Finally, invalidate the Descriptor to make it available for re-use.
	 */
	pContext->masterConHandle = META_NULL_HANDLE;
	return;
}


/******************************************************************************
 *
 * raspEventNotify -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		connectionHandle	XConnection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void raspEventNotify	(XCONNECTION        			connectionHandle,
							 const COMMON_RASP_EVENT	   *pRaspEvent,
							 const XUCHAR		           *pPacketPayload,
							 unsigned int			        payloadLength)
{
	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;
	META_RASP_EVENT				metaRaspEvent;
	META_FN_RASP_EVENT_NOT	   *pfnNotifyFunction;
	XULONG						ticksSinceAccumulated;
	int							suppressIndexGen;

	if ((metaStatus = getContextByConnection(connectionHandle, &pContext)) != META_SUCCESS)
	{
		return;
	}

	/*
	  If this is the first event in the recording, initialize fields.
	 */
	if (MetaUtlTestInvalidUI64(&pContext->accumulatedTime))
	{
		/*
		  Ignore the event if COMMON_FIRST_RECORDED_PACKET isn't set.
		 */
		if (!(pRaspEvent->event_descriptor & COMMON_FIRST_RECORDED_PACKET))
		{
			return;
		}
		XI64SetLong(&pContext->lastEventPacket, 0, 0);
		XI64SetLong(&pContext->lastEventTime, 0, 0);
		XI64SetLong(&pContext->accumulatedTime, 0, 0);
		pContext->ticksAtAccumulated	= pRaspEvent->timer;
		pContext->maxIntervalPackets	= 0;
		pContext->maxIntervalTicks		= 0;
	}

	/*
	  If this isn't the first event in the recording, update fields.
	 */
	else
	{

		/*
		  Compute the number of ticks since the last whole second.  If it's more
		  than a second, we'll adjust the counters accordingly.
		 */
		ticksSinceAccumulated = pRaspEvent->timer - pContext->ticksAtAccumulated;
		if (ticksSinceAccumulated >= raspTicksPerSecond)
		{
			/*
			  Add 1 second to the accumulated time (whole seconds) and adjust
			  ticksSinceAccumulated.  We make sure that the latter ends up less
			  than a second, in order to get a reasonable result in the time
			  computation below.  Note that this will introduce some error if
			  ticksSinceAccumulated starts off as more than 2 seconds, which
			  would indicate a problem in the RASP.
			 */
			XI64Add(&pContext->accumulatedTime, &pContext->accumulatedTime, &msecPerSecond64);
			ticksSinceAccumulated = ticksSinceAccumulated % raspTicksPerSecond;
			/*
			  Now set ticksAtAccumulated to be consistent with the RASP timer
			  and ticksSinceAccumulated.
			 */
			pContext->ticksAtAccumulated = pRaspEvent->timer - ticksSinceAccumulated;
		}
		/*
		  Now use the accumulated whole seconds, plus the time since then, to
		  compute the time of the event.
		 */
		XI64SetLong(&pContext->lastEventTime, 0, ticksSinceAccumulated);
		XI64Mul(&pContext->lastEventTime, &pContext->lastEventTime, &msecPerSecond64);
		XI64Div(&pContext->lastEventTime, &pContext->lastEventTime, &raspTicksPerSecond64);
		XI64Add(&pContext->lastEventTime, &pContext->lastEventTime, &pContext->accumulatedTime);
		validateEvent(pContext, pRaspEvent);
	}

	pContext->lastEventPacket = pRaspEvent->packet_number;
	pContext->lastTicks			= pRaspEvent->timer;

	processEventPcr(pContext, pRaspEvent);

	/*
	  Now build the Metadata RASP Event Descriptor, and pass it to all of the
	  registered Event Notification Functions.  Note whether any function tells
	  us that it is handling event generation.
	 */
	metaRaspEvent.packetNumber		= pContext->lastEventPacket;
	metaRaspEvent.time				= pContext->lastEventTime;
	metaRaspEvent.eventDescriptor	= pRaspEvent->event_descriptor;
	metaRaspEvent.pid				= pRaspEvent->pid;
	metaRaspEvent.pcr32				= pRaspEvent->PCR;
	metaRaspEvent.pPacketPayload	= pPacketPayload;
	metaRaspEvent.payloadLength		= payloadLength;
	metaRaspEvent.event_type    = pRaspEvent->event_type;

	suppressIndexGen				= 0;
	for (pfnNotifyFunction = &aEventNotifyFuncs[0];
		 pfnNotifyFunction < &aEventNotifyFuncs[numEventNotifyFuncs];
		 pfnNotifyFunction++)
	{
		suppressIndexGen += (**pfnNotifyFunction) (pContext->masterConHandle, &metaRaspEvent);
	}

	/*
	  Unless one of the Event Notification Functions told us not to, handle
	  Index Generation.
	 */
	if (!suppressIndexGen)
	{
		MetaIndexRaspEvent(pContext->masterConHandle, pContext->lastEventTime, pContext->lastEventPacket, pRaspEvent->event_descriptor);
	}
}


/******************************************************************************
 *
 * raspOtherNotify -- RASP High miscellaneous notification function
 *
 * This function is called, by the RASP High Level component, to notify the
 * Metadata of some event that has occurred during recording.
 *
 * INPUTS
 *		connectionHandle	XConnection for the recording
 *		notifyId			identifies the event
 *		message				a message to be printed
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void raspOtherNotify	(XCONNECTION			connectionHandle,
							 RHI_NOTIFY_ID			notifyId,
							 const char			   *message)
{
	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;
	int  					    osStatus;	

	metaStatus = META_SUCCESS;

	switch (notifyId)
	{
	case RHI_STARTED_ID:
		if ((metaStatus = getContextByConnection(connectionHandle, &pContext)) == META_SUCCESS)
		{
			metaStatus = MetaReportRecordStarted(pContext->masterConHandle);
		}

		break;
	case RHI_STOPPED_ID:
		if ((metaStatus = getContextByConnection(connectionHandle, &pContext)) == META_SUCCESS)
		{
			metaStatus = resetContext(pContext);
		}
		break;
	case RHI_INIT_FAILED:
		initStatus = XFALSE;
		
		if ((osStatus = NDS_OS_ReleaseSemaphore(semInit)) != NDS_OS_STATUS_OK)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR,
						  "raspOtherNotify (RHI_INIT_FAILED): NDS_OS_ReleaseSemaphore returned status %d!",
						   osStatus);
			metaStatus = META_FAIL_RTOS;
		}
		
	
		break;
	case RHI_INIT_SUCCEED:
		initStatus = XTRUE;
		
		if ((osStatus = NDS_OS_ReleaseSemaphore(semInit)) != NDS_OS_STATUS_OK)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR,
						  "raspOtherNotify (RHI_INIT_SUCCEED): NDS_OS_ReleaseSemaphore returned status %d!",
						   osStatus);
			metaStatus = META_FAIL_RTOS;
		}

		break;
	case RHI_WHAT_MSG:
		MetaUtlPrintf(META_MESSAGE_REQUIRED, message);
		break;
	case RHI_ERROR_MSG:
		MetaUtlPrintf(META_MESSAGE_ERROR, message);
		break;
	case RHI_DEBUG_MSG:
		MetaUtlPrintf(moduleDebug, message);
		break;
	case RHI_DEBUG_ALL_MSG:
		MetaUtlPrintf(META_MESSAGE_ALL, message);
		break;
	case RHI_ABORT_CONNECTION:
		MetaUtlPrintf(META_MESSAGE_ERROR, message);
		if ((metaStatus = getContextByConnection(connectionHandle, &pContext)) == META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "raspOtherNotify aborting context %u, xcon %u!",
						  pContext->masterConHandle,
						  connectionHandle);
			metaStatus = MetaAbortRecord(pContext->masterConHandle,
										 META_ERROR_CONTEXT_FAILURE,
										 META_FAIL_RASP_HIGH_LEVEL,
										 pContext->lastEventPacket,
										 pContext->lastEventTime);
		}
		else
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "raspOtherNotify cannot find context to abort xcon %u!",
						  connectionHandle);
		}
		break;
	default:
		metaStatus = META_FAIL_INVALID_RASP_NOTIFY;
		break;
	}

	if (metaStatus != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "raspOtherNotify(%u, %u): status %u!",
					  connectionHandle,
					  notifyId,
					  metaStatus);
	}
}


/******************************************************************************
 *
 * validateEvent -- validate a RASP Low Level Event
 *
 * This function is called, by raspEventNotify above, to check the validity of
 * an Event received from the RASP Low Level Driver.  It does so by comparing
 * the Event fields with previously stored information.
 *
 * INPUTS
 *		pContext			RASP Context; fields valid from preceding event:
 *								lastPacketNumber
 *								lastTicks
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Event is OK, failure status if not
 *
 ******************************************************************************/

static META_STATUS validateEvent	(RASP_CONTEXT       		   *pContext,
									 const COMMON_RASP_EVENT	   *pRaspEvent)
{
	META_STATUS					metaStatus;
	META_PACKET_NUM					sinceLast;
	XULONG                      sinceLastTime;
	META_TIME					sinceLast64;
	XLONG						tempHigh;
	META_PACKET_NUM             maxIntervalPackets64;
	META_PACKET_NUM				maxPacketsBetweenEvents64;
	long						empty;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer1;
	META_HEX64					hex64Buffer2;
	META_PACKET_NUM             raspEvPacketNum;

	metaStatus = META_SUCCESS;

	/*
	  Compare the Event's packet number with that of the previous Event.
	  Save the interval if it's the biggest yet, and return error if too big.
	 */
	raspEvPacketNum = pRaspEvent->packet_number;
	XI64Sub(&sinceLast,&raspEvPacketNum, &pContext->lastEventPacket);
	
	XI64SetLong(&maxIntervalPackets64, 0, pContext->maxIntervalPackets);

	/*if (sinceLast > pContext->maxIntervalPackets)*/
	if(XI64GR(&sinceLast, &maxIntervalPackets64))
	{
		XI64GetLong(&sinceLast, &empty, &pContext->maxIntervalPackets);
		/*pContext->maxIntervalPackets = sinceLast;*/
	}

	XI64SetLong(&maxPacketsBetweenEvents64, 0, maxPacketsBetweenEvents);

	/*if ((sinceLast == 0) || (sinceLast > maxPacketsBetweenEvents))*/
	if ((XI64Equal0(&sinceLast)) || (XI64GR(&sinceLast, &maxPacketsBetweenEvents64)))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "valEvent(c=%x,msk=0x%08x): Pkt %s = %s + %s!",
					  pContext->masterConHandle,
					  pRaspEvent->event_descriptor,
					  MetaUtlXi64ToHex(pRaspEvent->packet_number,hex64Buffer),
					  MetaUtlXi64ToHex(pContext->lastEventPacket, hex64Buffer1),
					  MetaUtlXi64ToHex(sinceLast, hex64Buffer2));
		metaStatus = META_FAILURE;
	}

	/*
	  Compare the Event's timer with that of the previous Event.
	  Save the interval if it's the biggest yet, and return error if too big.
	 */
	sinceLastTime = pRaspEvent->timer - pContext->lastTicks;
	if (sinceLastTime > pContext->maxIntervalTicks)
	{
		pContext->maxIntervalTicks = sinceLastTime;
	}
	if (sinceLastTime > maxTicksBetweenEvents)
	{
		XI64SetLong(&sinceLast64, 0, sinceLastTime);
		XI64Mul(&sinceLast64, &sinceLast64, &msecPerSecond64);
		XI64Div(&sinceLast64, &sinceLast64, &raspTicksPerSecond64);
		XI64GetLong(&sinceLast64, &tempHigh, &sinceLastTime);
		MetaUtlPrintf(META_MESSAGE_ERROR, "valEvent(c=%x,msk=0x%08x): Tim 0x%08x = 0x%08x + %u ms!",
					  pContext->masterConHandle,
					  pRaspEvent->event_descriptor,
					  pRaspEvent->timer,
					  pContext->lastTicks,
					  sinceLastTime);
		metaStatus = META_FAILURE;
	}

	return(metaStatus);
}


/******************************************************************************
 *
 * processEventPcr -- process PCR info in a RASP Event
 *
 * This function is called, by raspEventNotify above, to perform PCR-related
 * processing for an Event.  If this is not a PCR Event, nothing is done.
 *
 * INPUTS
 *		pContext			RASP Context; fields valid from preceding event:
 *								lastPacketNumber
 *								lastTicks
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Event is OK, failure status if not
 *		pContext			the following fields are updated:
 *								pcrLast
 *								ticksAtPcrLast
 *								pcrDeviationMin
 *								pcrDeviationMax
 *
 ******************************************************************************/

static META_STATUS processEventPcr	(RASP_CONTEXT        		   *pContext,
									 const COMMON_RASP_EVENT	   *pRaspEvent)
{
	XI64					pcrSinceLast64;
	XI64					ticksSinceLastPcr64;
	XI64					expTicksSinceLast64;
	XULONG					expTicksSinceLast;
	int						pcrDeviation;
	XLONG					tempHigh;

	if ((pRaspEvent->pid == pContext->pcrPid) &&
		(pRaspEvent->event_descriptor & COMMON_PCR_FLAG))
	{
		if (pContext->pcrEvents++ > 0)
		{
			/*
			  Compute the expected ticks since the last PCR Event, based on the
			  PCR values.  Then compute the deviation from that of the ticks
			  actually reported.
			 */
			XI64SetLong(&pcrSinceLast64, 0, (pRaspEvent->PCR - pContext->pcrLast));
			XI64SetLong(&ticksSinceLastPcr64, 0, (pRaspEvent->timer - pContext->ticksAtPcrLast));
			XI64Mul(&expTicksSinceLast64, &pcrSinceLast64, &raspTicksPerSecond64);
			XI64Div(&expTicksSinceLast64, &expTicksSinceLast64, &pcr32PerSecond64);
			XI64GetLong(&expTicksSinceLast64, &tempHigh, &expTicksSinceLast);
			pcrDeviation = (int) (pRaspEvent->timer - pContext->ticksAtPcrLast) - (int) expTicksSinceLast;
			/*
			  Now update the total times and range of the deviations detected.
			 */
			if (pContext->pcrEvents == 1)
			{
				pContext->pcrSinceFirst			= pcrSinceLast64;
				pContext->ticksSinceFirstPcr	= ticksSinceLastPcr64;
				pContext->pcrDeviationMin		= pcrDeviation;
				pContext->pcrDeviationMax		= pcrDeviation;
			}
			else
			{
				XI64Add(&pContext->pcrSinceFirst, &pContext->pcrSinceFirst, &pcrSinceLast64);
				XI64Add(&pContext->ticksSinceFirstPcr, &pContext->ticksSinceFirstPcr, &ticksSinceLastPcr64);
				if (pcrDeviation < pContext->pcrDeviationMin)
				{
					pContext->pcrDeviationMin = pcrDeviation;
				}
				if (pcrDeviation > pContext->pcrDeviationMax)
				{
					pContext->pcrDeviationMax = pcrDeviation;
				}
			}
		}
		pContext->pcrLast			= pRaspEvent->PCR;
		pContext->ticksAtPcrLast	= pRaspEvent->timer;
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * resetContext -- reset a Context after Recording
 *
 * This function is called when the RASP High Level Component reports that it
 * has stopped processing for a Connection.  The function clears the
 * corresponding RASP Descriptor, to allow it to be reused.
 *
 * INPUTS
 *		pContext			RASP Context for the recording
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

static META_STATUS resetContext	(RASP_CONTEXT		   *pContext)
{

	MetaUtlPrintf(moduleDebug, "resetContext(con=%x, xcon=%u) ...",
				  pContext->masterConHandle,
				  pContext->connectionHandle);

	/*
	  Release the Start/Stop semaphore, unblocking stopRecordNotify and
	  allowing other Stop Notification Functions to execute.
	 */
	return(MetaUtlReleaseContextSem(META_NULL_HANDLE));
}


/******************************************************************************
 *
 * getContextByConnection -- get XConnection's RASP Context
 *
 * This function returns a pointer to a Context Descriptor, using an XConnection
 * to find it in the Descriptor Array.  If it isn't found, an error status is
 * returned.
 *
 * INPUTS
 *		connectionHandle	XConnection for the recording
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppContext			-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getContextByConnection	(XCONNECTION			connectionHandle,
											 RASP_CONTEXT		  **ppContext)
{
	RASP_CONTEXT		   *pContext;

	/*
	  Look for a RASP Context with the specified XConnection and a valid
	  Metadata Context Handle.  If found, return it.
	 */
	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		if ((pContext->connectionHandle == connectionHandle) &&
			(pContext->masterConHandle != META_NULL_HANDLE))
		{
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	/*
	  Context not found, return error status.
	 */
	MetaUtlPrintf(META_MESSAGE_ERROR, "meta_rsp getContextByConnection: Can't find Context for XConnection %u!",
				  connectionHandle);
	*ppContext = NULL;
	return(META_FAIL_INVALID_CONTEXT);
}


/******************************************************************************
 *
 * getContextByMeta -- get Metadata's RASP Context
 *
 * This function returns a pointer to a Context Descriptor, after checking that
 * the Context Handle is valid.
 *
 * INPUTS
 *		masterConHandle		the Metadata Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppContext			-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getContextByMeta	(META_CONTEXT			masterConHandle,
									 RASP_CONTEXT		  **ppContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	*ppContext = &RaspContext[contextOff];
	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaRaspStat -- print information about a context
 *
 * This function shows the current status of a context.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaRaspStat	(META_CONTEXT		masterConHandle,
							 int				fullStat)
{
	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	RASP_CONTEXT		   *pContext;
	XCONNECTION				statusConnection;
	XI64					pcrDeviation64;
	XLONG					pcrDeviation;
	XLONG					tempHigh;

	MetaUtlPrintf(moduleDebug, helloString);

	MetaUtlPrintf(moduleDebug, "MetaRaspStat: %u ticks/second; %u notification registrations.",
				  raspTicksPerSecond,
				  numEventNotifyFuncs);

	if (((metaStatus = getContextByMeta(masterConHandle, &pContext)) == META_SUCCESS) &&
		(pContext->masterConHandle == masterConHandle))
	{
		statusConnection = pContext->connectionHandle;
		MetaUtlPrintf(moduleDebug, "MetaRaspStat: Con %u, xCon %u; max interval %u ticks, %u packets.",
					  masterConHandle,
					  statusConnection,
					  pContext->maxIntervalTicks,
					  pContext->maxIntervalPackets);
		if (pContext->pcrEvents > 0)
		{
			XI64Mul(&pcrDeviation64, &pContext->pcrSinceFirst, &raspTicksPerSecond64);
			XI64Div(&pcrDeviation64, &pcrDeviation64, &pcr32PerSecond64);
			XI64Sub(&pcrDeviation64, &pContext->ticksSinceFirstPcr, &pcrDeviation64);
			XI64GetLong(&pcrDeviation64, &tempHigh, (XULONG * ) &pcrDeviation);
			MetaUtlPrintf(moduleDebug, "MetaRaspStat: %u PCR events; ticks deviation %d:%d; total %d.",
						  pContext->pcrEvents,
						  pContext->pcrDeviationMin,
						  pContext->pcrDeviationMax,
						  pcrDeviation);
		}
	}
	else
	{
		/*
		  If we can't find this Context, that probably means it's open only for
		  Playback.  Pass a dummy XConnection to RaspHighStat below.
		 */
		MetaUtlPrintf(moduleDebug, "MetaRaspStat can't find Context %u.",
					  masterConHandle);
		statusConnection = 0xffffffff;
	}

	/*
	  Finally, tell the RASP High Level Component to print its status.
	 */
	if ((raspStatus = RaspHighStat(statusConnection, fullStat)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "RaspHighStat returned status %u.",
					  raspStatus);
		return(META_FAIL_RASP_HIGH_LEVEL);
	}

	return(META_SUCCESS);
}
