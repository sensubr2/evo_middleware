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

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_rsp.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stddef.h>
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_sup.h"
#include "meta_rsp.h"
#include "meta_params.h"
#include "meta_mem.h"

#if (!defined META_BUILD_MHA) || (defined META_BUILD_CUNIT)
#include "porting.h"
#else
#include "MHA_porting.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_RSP_FILE_ID, "META_RSP");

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

/*
  Define parameters for the RASP High Level task.  The stack size is based on a
  suggestion by Aharon Rozenhauz, and may be changed in the future as needed.
 */
#ifdef META_FOXTEL_IQ2
#define TASK_STACK_SIZE			20000
#else
#define TASK_STACK_SIZE			8000
#endif

/*
  Define the maximum number of Event Notification Functions that may be
  registered.
 */
#define MAX_EVENT_NOTIFY_FUNCS	6

/*
	CQ520127: MDI Defensive Code: Handle case on MPEG4 stream when get RASP
	event with large packet - causing events after it to be discarded
	In stream of 100 mbit/sec is a bit less than 15000 packets per second,
	We do not want to allow to save an event that is 100 seconds greater than the last
	event - as defensive code - as it is most probably this bad rasp event
*/
#define MAX_VALID_TIME_BETWEEN_EVENTS	100000

#define MAX_VALID_PACKETS_BETWEEN_EVENTS	15000 * MAX_VALID_TIME_BETWEEN_EVENTS

/*
  Define the maximum number of  rasp events in the reordering queue.
  According to the spec there can be up to 100 ms difference between the queues
  so this is the maximum number of events that may arrive in 100 ms.
 */
#ifdef META_BUILD_ES_PES_INDEXING
#define MAX_EVENTS_IN_REORDERING_QUEUE	40
#else
#define MAX_EVENTS_IN_REORDERING_QUEUE	1
#endif

/******************** TYPE DEFINITIONS ****************************************/

typedef enum _ERROR_STATE
{
	ERROR_INVALID		= 0,
	OPEN_FAILED,
	PREPARE_FAILED
} ERROR_STATE;

typedef enum
{
	NOTIFY_INVALID		= 0,
	CLOSE_NOTIFIED
} NOTIFY_STATE;

typedef struct _RASP_CONTEXT
{
	META_CONTEXT			masterConHandle;
	XCONNECTION				connectionHandle;
	RASP_HIGH_CONTEXT       raspHighConHandle;
	XBOOL                   inUse;
	META_CONTEXT_STATE		state;
	ERROR_STATE				errorState;
	NOTIFY_STATE			notifyState;
	int                     attachRaspHighCon;
	META_PID				pcrPid;
	XULONG					pcrEvents;
	XULONG					pcrLast;
	XULONG					ticksAtPcrLast;
	XI64					pcrSinceFirst;
	XI64					ticksSinceFirstPcr;
	int						pcrDeviationMin;
	int						pcrDeviationMax;
	META_ERROR_REASON		lastErrorReason;
	META_PACKET_NUM			lastTpHeaderEventPacket;
	META_PACKET_NUM			lastTpPayloadEventPacket;
	META_PACKET_NUM			lastPacketBeforeHandshake;	/* Last packet before handshake of beginning of recording is done */
	META_PACKET_NUM			handShakePacket;			/* The packet from beginning of Rasp events in which the recording should start */
	META_TIME				lastTpHeaderEventTime;
	META_TIME				lastTpPayloadEventTime;
	META_TIME				tpHeaderAccumulatedTime;
	META_TIME				tpPayloadAccumulatedTime;
	META_TIME				lastTimeBeforeHandshake;	/* Time of last packet before handshake of beginning of recording */
	META_TIME				handShakeTime;				/* The time from beginning of Rasp events in which the recording should start */
	XULONG					tpHeaderTicksAtAccumulated;
	XULONG					tpPayloadTicksAtAccumulated;
	XULONG					maxIntervalPackets;
	XULONG					maxIntervalTicks;
	XULONG					lastTpHeaderTicks;
	XULONG					lastTpPayloadTicks;
	META_RASP_EVENT			tpHeaderReorderingQueue[MAX_EVENTS_IN_REORDERING_QUEUE];
	META_RASP_PAYLOAD_QUEUE_EVENT			tpPayloadReorderingQueue[MAX_EVENTS_IN_REORDERING_QUEUE];
	int						firstUsedEntryInTpHeaderQueue;
	int						firstUsedEntryInTpPayloadQueue;
	int						firstAvailableEntryInTpHeaderQueue;
	int						firstAvailableEntryInTpPayloadQueue;
	XBOOL					bReorderingNeeded; /* The value will be set by the callback of prepare as only rsph_cdi.c has this info */
	XBOOL					bRecordingIsRunning;		/*	To be used whether to notify meta_sup that recording is running */
	META_FN_STOP_PACKET_NOTIFY	fnStopPacketNotify;
	XBOOL					bStopPacketNotifyWasCalled;
	META_PACKET_NUM			synchStopPacket;			/*	synchronized stop packet with MS during stop record, relevant to rasp sharing */
	META_TIME				synchStopTime;				/*	synchronized stop time with MS during stop record, relevant to rasp sharing */
} RASP_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS openRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url);

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity);

static META_STATUS runRecordNotify	(META_CONTEXT				masterConHandle);

static META_STATUS stopRecordNotify	(META_CONTEXT				masterConHandle);

static META_STATUS freeRecordNotify	(META_CONTEXT				masterConHandle);

static META_STATUS closeRecordNotify	(META_CONTEXT				masterConHandle);

#ifdef META_RASP_SHARING
static META_STATUS getLockExistingRaspContext(META_CONTEXT		 masterConHandle,
											  XCONNECTION	 	 connectionHandle,
										      RASP_HIGH_CONTEXT	*pRaspHighConHandle);
#endif

static META_STATUS commonRaspEventValidation(	RASP_CONTEXT			   *pContext,
										XCONNECTION 				connectionHandle,
										XBOOL						isLastEvent,
										XBOOL						isHeaderEvent,
										META_PACKET_NUM 			currentEventPacket,
										XULONG						currentEventTicks,
										XBOOL						*pbIsFirstRecordedPkt);

static void commonRaspEventLastPacketValidation	(XCONNECTION	 	 		connectionHandle,
												RASP_CONTEXT			   *pContext,
												META_PACKET_NUM				*pThisLastEventPacket,
												META_TIME					*pThisLastEventTime);

static META_STATUS commonRaspEventHandshakeHandling(RASP_CONTEXT		*pContext,
													META_PACKET_NUM		*pPacketNumber,
													META_TIME			*pEventTime,
													XBOOL				*pbSendEvent,
													XBOOL				*pbAddFirstRecoredDescriptor);

static void raspHeaderEventNotify	(XCONNECTION	 	 			connectionHandle,
									 RASP_HIGH_CONTEXT			    raspHighConHandle,
							 		 const COMMON_RASP_EVENT	   *pRaspEvent,
							 		 const XUCHAR		           *pPacketPayload,
							 		 unsigned int			        payloadLength,
							 		 XBOOL							isLastEvent);

static void raspHeaderEventNotifyByContext (XCONNECTION	 	 			connectionHandle,
											RASP_CONTEXT			   *pContext,
									  		const COMMON_RASP_EVENT	   *pRaspEvent,
									  		const XUCHAR			   *pPacketPayload,
									  		unsigned int				payloadLength,
									  		XBOOL						isLastEvent);

static void raspPayloadQueueEventNotify	(XCONNECTION	 	 				connectionHandle,
										 RASP_HIGH_CONTEXT  				raspHighConHandle,
							 			 const RASP_PAYLOAD_QUEUE_EVENT	   *pRaspPayloadQueueEvent,
							 			 XBOOL								isLastEvent);

static void raspPayloadQueueEventNotifyByContext (XCONNECTION	 	 				connectionHandle,
												  RASP_CONTEXT	   					*pContext,
								 				  const RASP_PAYLOAD_QUEUE_EVENT    *pRaspPayloadQueueEvent,
								 				  XBOOL								 isLastEvent);

static void resetRaspEventFieldsInContext(RASP_CONTEXT				*pContext);

static void raspOrderHeaderQueueEvent	(RASP_CONTEXT			   *pContext,
							 			 META_RASP_EVENT	       *pMetaRaspEvent);

static void raspOrderPayloadQueueEvent	(RASP_CONTEXT			   		*pContext,
							 			 META_RASP_PAYLOAD_QUEUE_EVENT	*pMetaRaspPayloadQueueEvent);

static void raspReleaseOrderedEventsByHeaderEvent	(
								RASP_CONTEXT			   *pContext,
								META_TIME					eventTime,
								META_PACKET_NUM				eventPkt
								);

static void raspReleaseOrderedEventsByPayloadEvent	(
								RASP_CONTEXT			   *pContext,
								META_TIME					eventTime,
								META_PACKET_NUM 			eventPkt
								);

static void commonRaspReleaseOrderedEvent(
								RASP_CONTEXT			   *pContext
								);

static void raspReleaseOrderedEventsByTime	(
								RASP_CONTEXT			   *pContext,
								META_TIME					eventTime
							 	);

static void raspNotifyAboutEvent	(RASP_CONTEXT	  *pContext,
									 META_RASP_EVENT  *pEventToNotifyAbout);

static void raspNotifyClientsAboutEvent	(RASP_CONTEXT	   *pContext,
										 META_RASP_EVENT   *pEventToNotifyAbout);


static void raspNotifyAboutPayloadQueueEvent	(RASP_CONTEXT			  		 *pContext,
												 META_RASP_PAYLOAD_QUEUE_EVENT	 *pEventToNotifyAbout);

static void raspNotifyClientsAboutPayloadQueueEvent	(RASP_CONTEXT					 *pContext,
												 	 META_RASP_PAYLOAD_QUEUE_EVENT	 *pEventToNotifyAbout);


static void raspOtherNotify	(XCONNECTION 			connectionHandle,
							 RASP_HIGH_CONTEXT		raspHighConHandle,
							 RHI_NOTIFY_ID			notifyId,
							 RHI_STATUS				raspStatus,
							 const char			   *message,
							 void					*extraInfo);

static void raspDebugNotify	(RASP_HIGH_CONTEXT      raspHighConHandle,
							 RHI_DEBUG_ID			notifyId,
							 const char			   *message);

static void handleOpenNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus);

#ifdef META_RASP_SHARING
static void handleExistingConNotify	(XCONNECTION			connectionHandle,
									 RASP_HIGH_CONTEXT		raspHighConHandle,
							 		 RHI_NOTIFY_ID			notifyId,
							 		 RHI_STATUS				raspStatus);
#endif

static void handlePrepareNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus,
								 void					*extraInfo);

static void handleRunNotify	(XCONNECTION			connectionHandle,
							 RASP_HIGH_CONTEXT		raspHighConHandle,
							 RHI_NOTIFY_ID			notifyId,
							 RHI_STATUS				raspStatus);

static void handleStopNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus);

static void handleFreeNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus,
								 void				   *extraInfo);

static void handleCloseNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus);

static META_STATUS handleFree	(RASP_CONTEXT	       	   *pContext);


static META_STATUS validateEvent	(RASP_CONTEXT       		   *pContext,
									 const META_PACKET_NUM	   		*pCurrentEventPacket,
									  const XULONG					*pCurrentEventTicks,
									 const META_PACKET_NUM			*pLastEventPacket,
									 const XULONG					*pLastTicks);


#ifdef HR20
static META_STATUS processEventPcr	(RASP_CONTEXT       		   *pContext,
									 const COMMON_RASP_EVENT	   *pRaspEvent);
#endif
static META_STATUS getContextByConMeta   (XCONNECTION		    connectionHandle,
										  META_CONTEXT			masterConHandle,
										  RASP_CONTEXT		  **ppContext);

static META_STATUS getContextByConRasp(XCONNECTION		    connectionHandle,
									   RASP_HIGH_CONTEXT    raspHighConHandle,
									   RASP_CONTEXT		  **ppContext);


static META_STATUS getContextByMeta	(META_CONTEXT			masterConHandle,
									 RASP_CONTEXT		  **ppContext);

static META_STATUS getContextByRaspMeta	(RASP_HIGH_CONTEXT      raspHighConHandle,
										 META_CONTEXT			masterConHandle,
									 	 RASP_CONTEXT		  **ppContext);

static META_STATUS getNextRaspContext(RASP_HIGH_CONTEXT    raspHighConHandle,
							   		  META_CONTEXT_OFF	   *pOffset,
							   		  RASP_CONTEXT	      **ppContext);

static META_STATUS raspHandleError(RASP_HIGH_CONTEXT    raspHighConHandle,
								   META_CONTEXT_STATE	state,
								   RHI_STATUS			rhiStatus);

static META_STATUS raspHandleErrorByContext(RASP_CONTEXT			   *pContext,
										   META_CONTEXT_STATE		state,
										   RHI_STATUS				status);

static void clearHandshakePacketTimeValues(META_ACTION_TYPE		actionType,
													 RASP_CONTEXT  *pContext);


static void getLargestPacketTimeFromBeginRasp (	RASP_CONTEXT  		*pContext,
												META_PACKET_NUM 	*pLargestEventPkt,
												META_TIME			*pLargestEventTime);


static META_STATUS getLargestPacketTimeFromBeginRecord (RASP_CONTEXT  		*pContext,
														XBOOL				bPrintDebug,
														META_PACKET_NUM 	*pLargestEventPkt,
														META_TIME			*pLargestEventTime);

static META_STATUS subtractPacketAndTime ( 	META_PACKET_NUM 	*pPktToSubtractFrom,
											META_PACKET_NUM 	*pPktToSubtract,
											META_PACKET_NUM		*pPktResult,
											META_TIME			*pTimeToSubtractFrom,
											META_TIME			*pTimeToSubtract,
											META_TIME			*pTimeResult );


/******************** MODULE-LEVEL DATA ***************************************/

static META_REC_STATE_NOTIFY_FUNCS	recNotifyFuncs	= {
														openRecordNotify,
														prepareRecordNotify,
														runRecordNotify,
														stopRecordNotify,
														freeRecordNotify,
														closeRecordNotify,
														XTRUE /* Wait for callback */
													   };

static META_FN_RASP_EVENT_NOT		aEventNotifyFuncs[MAX_EVENT_NOTIFY_FUNCS];
static META_FN_RASP_PAYLOAD_QUEUE_EVENT_NOT		aPayloadQueueEventNotifyFuncs[MAX_EVENT_NOTIFY_FUNCS];
static META_FN_LAST_UNREPORTED_PTS_NOTIFY		aLastUnreportedPtsNotifyFunc[MAX_EVENT_NOTIFY_FUNCS];
static int							numEventNotifyFuncs = 0;
static int							numPayloadQueueEventNotifyFuncs = 0;
static int							numLastUnreportedPtsNotifyFuncs = 0;

static XULONG						raspTicksPerSecond;
static XI64							raspTicksPerSecond64;
static XI64							pcr32PerSecond64;
static XI64							msecPerSecond64;

static XULONG						maxPacketsBetweenEvents;
static XULONG						maxTicksBetweenEvents;

static RASP_CONTEXT					*RaspContext;
static XULONG						*PMaxContexts;

static META_OS_SEMAPHORE			rspSem = NULL;
static META_OS_SEMAPHORE			rspStartStopSem = NULL;


RASP_HIGH_CONTEXT                   raspHighConHandleCount;

/* Capabilities of the Rasp */
static COMMON_RASP_CAPS						raspCapabilities;
static COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS	raspPayloadQueueCapabilities;
static XBOOL								bCapsIsValid;
static XBOOL								*pbMpeg2IframeIndexingEnabledInCfgFile;
static XBOOL								*pbPtsIndexingEnabledInCfgFile;
#ifdef META_RASP_SHARING
	static RASP_HIGH_CONTEXT					existingRaspCon; /* there is only one open at a time so one is enough */
#endif

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaRaspInit	(unsigned int		maxBufferedEvents)
{
	META_DEBUG_DEFINE_FUNC("MetaRaspInit");

	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	int						osStatus;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif
	bCapsIsValid = XFALSE;

#if 0
	/* RONNI - TBD - is this correct? */
	memset(RaspContext, 0, sizeof(RASP_CONTEXT) * (*PMaxContexts));
#endif

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for RaspContext.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(RASP_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(RASP_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(RASP_CONTEXT), (*PMaxContexts * sizeof(RASP_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	/* Init of the counter of the Rasp High Context Handle.
	   This number will be always incremented.
	*/
	raspHighConHandleCount = 0;

	/* Create a new semaphores. The semaphores are initially unlocked (0). */
	if ((osStatus = NDS_OS_CreateSemaphore(&rspSem, 1)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1( "NDS_OS_CreateSemaphore returned status %d!", osStatus);
		return(META_FAIL_RTOS);
	}
	if ((osStatus = NDS_OS_CreateSemaphore(&rspStartStopSem, 1)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1( "NDS_OS_CreateSemaphore returned status %d!", osStatus);
		return(META_FAIL_RTOS);
	}

	if ((raspStatus = RaspHighInit(	maxBufferedEvents,
									TASK_STACK_SIZE,
									raspHeaderEventNotify,
									raspPayloadQueueEventNotify,
									raspOtherNotify,
									raspDebugNotify)) != XSTATUS_OK)
	{
		META_PRINT_FATAL_1( "RaspHighInit returned status %u.",
					  raspStatus);
		return(META_FAIL_RASP_HIGH_LEVEL);
	}

	/*
	  Now register for notification of Context opening and closing, to act on
	  start and stop of Recording.
	 */
	if ((metaStatus = MetaRegAppRecordNotify(&recNotifyFuncs)) != META_SUCCESS)
	{
		return(metaStatus);
	}

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRaspShutdown(void)
{
	META_DEBUG_DEFINE_FUNC("MetaRaspShutdown");

	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	metaStatus = META_SUCCESS;

	if (rspSem)
	{
		NDS_OS_DestroySemaphore(rspSem);
	}
	if (rspStartStopSem)
	{
		NDS_OS_DestroySemaphore(rspStartStopSem);
	}

	raspStatus = RaspHighShutdown();
	if (raspStatus != XSTATUS_OK)
	{
		META_PRINT_FATAL_0( "RaspHighShutdown failed");
		metaStatus = META_FAILURE;
	}

	return metaStatus;
}

/*===========================================================================*/
META_STATUS MetaRaspSecondInit(void)
{

	META_DEBUG_DEFINE_FUNC("MetaMwSecondInit");

	RASP_CONTEXT				*pContext;
	META_STATUS					metaStatus;

	/*	  Allocate and initialize RaspContext.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(RASP_CONTEXT)), META_NULL_HANDLE, (void **) &RaspContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[*PMaxContexts];
		 pContext++)
	{
		pContext->masterConHandle						= META_NULL_HANDLE;
		pContext->raspHighConHandle 					= RASP_NULL_HANDLE;
		pContext->inUse 								= XFALSE;
		pContext->state 								= META_STATE_INVALID;
		pContext->errorState							= ERROR_INVALID;
		pContext->notifyState							= NOTIFY_INVALID;
		pContext->attachRaspHighCon 					= 0;
		pContext->lastErrorReason						= META_ERROR_REASON_NO_ERROR;
		resetRaspEventFieldsInContext(pContext);
		XI64SetLong(&pContext->handShakePacket, 0, 0);
		XI64SetLong(&pContext->handShakeTime, 0, 0);
		pContext->fnStopPacketNotify					= NULL;
		pContext->bStopPacketNotifyWasCalled			= XFALSE;
		MetaUtlSetInvalidUI64(&pContext->synchStopPacket);
		MetaUtlSetInvalidUI64(&pContext->synchStopTime);
	}

META_EXIT_POINT:
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRaspEnableRasp	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaRaspEnableRasp");

	META_STATUS					metaStatus;
	XSTATUS						raspStatus;
	XBOOL						bTickEventSupported;

	META_PRINT_DEBUG_0 ("starting..");

	metaStatus = META_SUCCESS;
	raspStatus = RaspHighEnableRasp(&raspCapabilities, &raspPayloadQueueCapabilities);
	if (raspStatus != XSTATUS_OK)
	{
		META_PRINT_WARN_1( "RaspHighEnableRasp returned status %u, ligitimate only for digibox",
					  raspStatus);
		metaStatus = META_FAIL_RASP_HIGH_LEVEL;
	}
	else
	{
		bCapsIsValid = XTRUE;
		/* print capabilities */
		META_PRINT_DEBUG_8("Supported capabilities: events=0x%lx: %s%s%s%s%s%s%s",
							raspCapabilities.supported_events,
							((raspCapabilities.supported_events & COMMON_FIRST_RECORDED_PACKET) == COMMON_FIRST_RECORDED_PACKET)?"FIRST_PACKET  ":"",
							((raspCapabilities.supported_events & COMMON_INTERNAL_RASP_TICK) == COMMON_INTERNAL_RASP_TICK)?"TICK  ":"",
							((raspCapabilities.supported_events & COMMON_PAYLOAD_UNIT_START_INDICATOR) == COMMON_PAYLOAD_UNIT_START_INDICATOR)?"PUSI  ":"",
							((raspCapabilities.supported_events & COMMON_CHANGES_ES_TO_NOT_SCRAMBLED) == COMMON_CHANGES_ES_TO_NOT_SCRAMBLED)?"CHANGE_ES_TO_NOT_SCRAMBLED  ":"",
							((raspCapabilities.supported_events & COMMON_CHANGES_ES_TO_EVEN_SCRAMBLED) == COMMON_CHANGES_ES_TO_EVEN_SCRAMBLED)?"CHANGE_ES_TO_EVEN_SCRAMBLED  ":"",
							((raspCapabilities.supported_events & COMMON_CHANGES_ES_TO_ODD_SCRAMBLED) == COMMON_CHANGES_ES_TO_ODD_SCRAMBLED)?"CHANGE_ES_TO_ODD_SCRAMBLED  ":"",
							((raspCapabilities.supported_events & COMMON_RANDOM_ACCESS_INDICATOR) == COMMON_RANDOM_ACCESS_INDICATOR)?"COMMON_RANDOM_ACCESS_INDICATOR  ":"");
		META_PRINT_DEBUG_7("%s%s%s%s%s%s%s",
							((raspCapabilities.supported_events & COMMON_DISCONTINUITY_INDICATOR)== COMMON_DISCONTINUITY_INDICATOR)?"DISCONTINUITY_INDICATOR  ":"",
							((raspCapabilities.supported_events & COMMON_ES_PRIORITY_INDICATOR) == COMMON_ES_PRIORITY_INDICATOR)?"ES_PRIORITY_INDICATOR  ":"",
							((raspCapabilities.supported_events & COMMON_PCR_FLAG) == COMMON_PCR_FLAG)?"PCR  ":"",
							((raspCapabilities.supported_events & COMMON_OPCR_FLAG) == COMMON_OPCR_FLAG)?"OPCR  ":"",
							((raspCapabilities.supported_events & COMMON_SPLICING_POINT_FLAG) == COMMON_SPLICING_POINT_FLAG)?"SPLICING_POINT  ":"",
							((raspCapabilities.supported_events & COMMON_TRANSPORT_PRIVATE_DATA_FLAG) == COMMON_TRANSPORT_PRIVATE_DATA_FLAG  )?"PRIVATE_DATA  ":"",
							((raspCapabilities.supported_events & COMMON_ADAPTATION_FIELD_EXTENSION_FLAG) == COMMON_ADAPTATION_FIELD_EXTENSION_FLAG)?"ADAPTATION_FIELD_EXTENSION  ":"");

		META_PRINT_DEBUG_5("ticksPerSecond=%lu, numRasps=%d, maxEventsInFifo=%d, "
							"numPayloadBuffers = %d, numFilters=%d",
							raspCapabilities.event_timer_rate,
							raspCapabilities.num_rasps,
							raspCapabilities.max_event_num_in_fifo,
							raspCapabilities.num_of_payload_buffers,
							raspCapabilities.number_of_filters);
		META_PRINT_DEBUG_7("Features: event_generation_every_slot_time=%s, PCR_stamp=%s, local_clock_stamp=%s, "
							"trigger_by_event=%s, trigger_by_time=%s, get_timer_in_ticks=%s, tp_payload_indexing=%s ",
							(raspCapabilities.event_generation_every_slot_time == XTRUE)? "TRUE":"FALSE",
							(raspCapabilities.PCR_stamp == XTRUE)? "TRUE":"FALSE",
							(raspCapabilities.local_clock_stamp == XTRUE)? "TRUE":"FALSE",
							(raspCapabilities.trigger_by_event == XTRUE)? "TRUE":"FALSE",
							(raspCapabilities.trigger_by_time == XTRUE)? "TRUE":"FALSE",
							(raspCapabilities.get_timer_in_ticks == XTRUE)? "TRUE":"FALSE",
							(raspCapabilities.tp_payload_indexing == XTRUE)? "TRUE":"FALSE");

		/* if payload indexing is supported, print its capabilities */
		if (raspCapabilities.tp_payload_indexing == XTRUE)
		{
			META_PRINT_DEBUG_4("Supported Payload Queue capabilities: pesEvents=0x%lx, %s%s%s ",
								raspPayloadQueueCapabilities.supported_pes_events,
								((raspPayloadQueueCapabilities.supported_pes_events & COMMON_FIRST_RECORDED_PACKET) == COMMON_FIRST_RECORDED_PACKET)?"FIRST_PACKET  ":"",
								((raspPayloadQueueCapabilities.supported_pes_events & COMMON_INTERNAL_RASP_TICK) == COMMON_INTERNAL_RASP_TICK)?"TICK	":"",
								((raspPayloadQueueCapabilities.supported_pes_events & RASP_PAYLOAD_PES_EVENT_PTS) == RASP_PAYLOAD_PES_EVENT_PTS)?"PTS	":"");
			META_PRINT_DEBUG_4("esEncodingFormats=0x%lx, maxEventsInFifo=%d, numFilters=%d, tp_payload_data_block_version=0x%x",
								raspPayloadQueueCapabilities.supported_es_encoding_formats,
								raspPayloadQueueCapabilities.max_event_num_in_fifo,
								raspPayloadQueueCapabilities.number_of_filters,
								raspPayloadQueueCapabilities.tp_payload_data_block_version);
			META_PRINT_DEBUG_5("esEvents=0x%lx, %s%s%s%s",
								raspPayloadQueueCapabilities.supported_es_events,
								((raspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START) == MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START)?"SEQUENCE_START  ":"",
								((raspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START) == MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START)?"I_PIC_START  ":"",
								((raspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START) == MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START)?"B_PIC_START  ":"",
								((raspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START) == MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START)?"P_PIC_START  ":"");
			META_PRINT_DEBUG_4("Features: local_clock_stamp=%s, trigger_by_event=%s, trigger_by_time=%s, es_mpeg2_frame_field=%s",
								(raspPayloadQueueCapabilities.local_clock_stamp == XTRUE)? "TRUE":"FALSE",
								(raspPayloadQueueCapabilities.trigger_by_event == XTRUE)? "TRUE":"FALSE",
								(raspPayloadQueueCapabilities.trigger_by_time == XTRUE)? "TRUE":"FALSE",
								(raspPayloadQueueCapabilities.es_mpeg2_frame_field == XTRUE)? "TRUE":"FALSE");
		}

	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaParGetParameter (	META_PARAMS_TYPE_MPEG_2_I_FRAME_INDEXING_ENABLED,
										 	(void**)&pbMpeg2IframeIndexingEnabledInCfgFile);

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaParGetParameter (	META_PARAMS_TYPE_PTS_INDEXING_ENABLED,
												(void**)&pbPtsIndexingEnabledInCfgFile);
		}

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_0("MetaParGetParameter failed");
		}
	}


	if (metaStatus == META_SUCCESS)
	{
		/* Compare rasp capabilities with config file features */
 		if (raspCapabilities.tp_payload_indexing == XFALSE)
		{
			if (*pbPtsIndexingEnabledInCfgFile == XTRUE)
			{
				META_PRINT_ERROR_0("Conflict between rasp capablities and config file. "
									"Rasp does not support TP Payload Indexing "
									"but config file says Pts indexing is enabled");
				metaStatus = META_FAILURE;
			}
			if (*pbMpeg2IframeIndexingEnabledInCfgFile == XTRUE)
			{
				META_PRINT_ERROR_0("Conflict between rasp capablities and config file. "
									"Rasp does not support TP Payload Indexing "
									"but config file says Mpeg2 iframe indexing is enabled");
				metaStatus = META_FAILURE;
			}
		}
		else
		{
			/* payload indexing is supported, check to see if the proper events are supported */

			if (	((raspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START) != MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START)
				||	((raspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START) != MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START)
				||	((raspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START) != MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START)
				||	((raspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START) != MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START)
				)
			{
				/* Mpeg2 iframe indexing relies on the above events*/
				if (*pbMpeg2IframeIndexingEnabledInCfgFile == XTRUE)
				{
					/*	Rasp does NOT support the ES events needed for Mpeg2 Iframe indexing
						but config file says Mpeg2 iframe indexing is enabled	*/
					META_PRINT_ERROR_0("Conflict between rasp capablities and config file. "
										"Rasp does not support the ES events needed for Mpeg2 Iframe indexing "
										"but config file says Mpeg2 iframe indexing is enabled");
					metaStatus = META_FAILURE;
				}

			}
			else
			{
				if (*pbMpeg2IframeIndexingEnabledInCfgFile == XFALSE)
				{
					/*	Rasp support the ES events needed for Mpeg2 Iframe indexing
						but config file says Mpeg2 iframe indexing is NOT enabled	*/
					META_PRINT_WARN_0("Rasp support the ES events needed for Mpeg2 Iframe indexing "
									"but config file says Mpeg2 iframe indexing is NOT enabled, "
									"checking if tick events are supported by the rasp");

					bTickEventSupported = XFALSE;
					metaStatus = MetaRspIsTickEventSupported(&bTickEventSupported);
					if (bTickEventSupported == XFALSE)
					{
						META_PRINT_ERROR_0("Tick events are not supported and Mpeg2 iframe "
							"indexing is not enabled in config file. Since no indexing is "
							"available - returning META_FAILURE");
						metaStatus = META_FAILURE;
					}
				}
			}
			if (metaStatus == META_SUCCESS)
			{
				if ((raspPayloadQueueCapabilities.supported_pes_events & RASP_PAYLOAD_PES_EVENT_PTS) != RASP_PAYLOAD_PES_EVENT_PTS)
				{
					/* PTS indexing relies on the above event */
					if (*pbPtsIndexingEnabledInCfgFile == XTRUE)
					{
						/*	Rasp does NOT support the PTS event needed for PTS indexing
							but config file says PTS indexing is enabled	*/
						META_PRINT_ERROR_0("Conflict between rasp capablities and config file. "
											"Rasp does not support the PTS event "
											"but config file says PTS indexing is enabled");
						metaStatus = META_FAILURE;
					}
				}
				else
				{
					if (*pbPtsIndexingEnabledInCfgFile == XFALSE)
					{
						/*	Rasp supports the PTS event needed for PTS indexing
							but config file says PTS indexing is NOT enabled	*/
						META_PRINT_WARN_0("Rasp supports the PTS event "
										"but config file says PTS indexing is NOT enabled");
					}
				}
			}
		}
	}


	if (metaStatus == META_SUCCESS)
	{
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
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRaspRegEventNotify	(META_FN_RASP_EVENT_NOT		fnEventNotify)
{

	if (numEventNotifyFuncs >= MAX_EVENT_NOTIFY_FUNCS)
	{
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aEventNotifyFuncs[numEventNotifyFuncs++] = fnEventNotify;

	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaRaspRegPayloadQueueEventNotify	(META_FN_RASP_PAYLOAD_QUEUE_EVENT_NOT		fnPayloadQueueEventNotify)
{

	META_DEBUG_DEFINE_FUNC("MetaRaspRegPayloadQueueEventNotify");

	META_PRINT_DEBUG_1( "registering notification function #%d",
					  numPayloadQueueEventNotifyFuncs+1);

	if (numPayloadQueueEventNotifyFuncs >= MAX_EVENT_NOTIFY_FUNCS)
	{
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aPayloadQueueEventNotifyFuncs[numPayloadQueueEventNotifyFuncs++] = fnPayloadQueueEventNotify;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaRaspRegLastUnreportedPtsNotify	(META_FN_LAST_UNREPORTED_PTS_NOTIFY			fnLastUnreportedPtsNotify)
{

	if (numLastUnreportedPtsNotifyFuncs >= MAX_EVENT_NOTIFY_FUNCS)
	{
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aLastUnreportedPtsNotifyFunc[numLastUnreportedPtsNotifyFuncs++] = fnLastUnreportedPtsNotify;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaRaspGetRaspHighConHandle (XCONNECTION			connectionHandle,
										  META_CONTEXT			masterConHandle,
										  RASP_HIGH_CONTEXT    *pRaspHighConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaRaspGetRaspHighConHandle");

	RASP_CONTEXT		   *pContext;
	META_STATUS				metaStatus;
	XSTATUS					raspStatus;

	META_PRINT_DEBUG_2( "xCon = 0x%lx , MDI con = 0x%lx",
					  connectionHandle,
					  masterConHandle);

	if ((metaStatus = getContextByConMeta(connectionHandle, masterConHandle, &pContext)) == META_SUCCESS)
	{
		META_PRINT_DEBUG_4( "xCon = 0x%lx , MDI con = 0x%lx, Rasp Con = %lu, rasp attach count (before attaching) = %u",
						  pContext->connectionHandle,
						  pContext->masterConHandle,
						  pContext->raspHighConHandle,
						  pContext->attachRaspHighCon);

		if(pContext->raspHighConHandle == RASP_NULL_HANDLE)
		{
			if (*pRaspHighConHandle == RASP_NULL_HANDLE)
			{
				raspHighConHandleCount++;
				pContext->raspHighConHandle = raspHighConHandleCount;
			}
			/* in case of RASP sharing the same raspConHandle is used and thre is no need to allocate */
			else
			{
				pContext->raspHighConHandle = *pRaspHighConHandle;
			}

			if( (raspStatus = RaspOpen(connectionHandle,pContext->raspHighConHandle)) != XSTATUS_OK)
			{
				META_PRINT_FATAL_1( "RaspOpen returned status %u.",
						  raspStatus);
				return (META_FAILURE);
			}
		}

		*pRaspHighConHandle = pContext->raspHighConHandle;

		metaStatus = MetaUtlAcquireContextSem(masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			return(metaStatus);
		}
		pContext->attachRaspHighCon++;
		MetaUtlReleaseContextSem(masterConHandle);

		META_PRINT_DEBUG_4( "xCon = 0x%lx , MDI con = 0x%lx, Rasp Con = %lu, rasp attach count (after attaching)= %u.",
				  pContext->connectionHandle,
				  pContext->masterConHandle,
				  pContext->raspHighConHandle,
				  pContext->attachRaspHighCon);
	}
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRaspRelRaspHighConHandle (RASP_HIGH_CONTEXT    raspHighConHandle,
										  META_CONTEXT		   masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaRaspRelRaspHighConHandle");

	RASP_CONTEXT		   *pContext;
	META_STATUS             metaStatus;
	XSTATUS                 raspStatus;

	META_PRINT_DEBUG_2( "rasp con = %lu MDI con = 0x%lx.",
					  raspHighConHandle, masterConHandle);

	if ((metaStatus = getContextByRaspMeta(raspHighConHandle, masterConHandle, &pContext)) == META_SUCCESS)
	{
		META_PRINT_DEBUG_4( "xCon = 0x%lx, MDI con = 0x%lx, rasp Con = %lu, rasp attach count (before detaching) = %u",
				pContext->connectionHandle,
			    pContext->masterConHandle,
			    pContext->raspHighConHandle,
			    pContext->attachRaspHighCon);

		metaStatus = MetaUtlAcquireContextSem(masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			return(metaStatus);
		}

		if(pContext->attachRaspHighCon > 0)
		{
			pContext->attachRaspHighCon--;
		}
		else
		{
			META_PRINT_FATAL_1( "The attach count of the Rasp high con handle is = %u",
						pContext->attachRaspHighCon);
			pContext->attachRaspHighCon = 0;
		}

		if (pContext->attachRaspHighCon == 0)
		{
			MetaUtlReleaseContextSem(masterConHandle);

			if( (raspStatus = RaspClose(pContext->connectionHandle, raspHighConHandle)) != XSTATUS_OK)
			{
				META_PRINT_FATAL_1( "RaspClose returned status %u.",
						  raspStatus);
				metaStatus = META_FAILURE;
			}
		}
		else
		{
			MetaUtlReleaseContextSem(masterConHandle);
		}
	}

	META_PRINT_DEBUG_4( "xCon = 0x%lx, MDI con = 0x%lx, rasp Con = %lu, rasp attach count (after detaching) = %u",
					  pContext->connectionHandle,
					  pContext->masterConHandle,
					  pContext->raspHighConHandle,
					  pContext->attachRaspHighCon);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRspGetLastRaspEvent (META_CONTEXT		masterConHandle,
									 META_TIME		   *pLastRaspEventTime,
									 META_PACKET_NUM   *pLastRaspEventPkt)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("MetaRspGetLastRaspEvent");
#endif

	META_STATUS			metaStatus;
	RASP_CONTEXT	   *pContext;
	META_TIME		    lastRaspEventTime;
	META_PACKET_NUM	    lastRaspEventPkt;

#ifdef META_FULL_MODULE_DEBUG
		META_HEX64					hex64Buffer;
		META_HEX64					hex64Buffer2;
		META_HEX64					hex64Buffer3;
		META_HEX64					hex64Buffer4;
		META_HEX64					hex64Buffer5;
		META_HEX64					hex64Buffer6;
#endif

	metaStatus = getContextByMeta(masterConHandle, &pContext);

	if (   (metaStatus == META_SUCCESS)
		&& (pContext->masterConHandle == masterConHandle))
	{
		/* We must use CS because of raspHeaderEventNotify */
		NDS_OS_Enter_Critical();
		metaStatus = getLargestPacketTimeFromBeginRecord(pContext, XFALSE, &lastRaspEventPkt, &lastRaspEventTime);
		NDS_OS_Exit_Critical();

		META_PRINT_TRACE_7( "con=0x%lx: lastTpHeaderEventTime=%s, lastTpPayloadEventTime=%s "
							"lastTpHeaderEventPacket=%s, lastTpPayloadEventPacket = %s, "
							"handShakePacket=%s, handShakeTime=%s",
							masterConHandle,
					  		MetaUtlXi64ToHex(pContext->lastTpHeaderEventTime,hex64Buffer),
							MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime,hex64Buffer2),
							MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket,hex64Buffer3),
							MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket,hex64Buffer4),
							MetaUtlXi64ToHex(pContext->handShakePacket,hex64Buffer5),
							MetaUtlXi64ToHex(pContext->handShakeTime,hex64Buffer6));

		if (pLastRaspEventTime != NULL)
		{
			*pLastRaspEventTime = lastRaspEventTime;
		}
		if (pLastRaspEventPkt != NULL)
		{
			*pLastRaspEventPkt = lastRaspEventPkt;
		}
	}

	return(metaStatus);
}



/*===========================================================================*/
META_STATUS MetaRspIsIframeIndexingSupported(XBOOL *pBIframeIndexingSupported)
{
	META_DEBUG_DEFINE_FUNC("MetaRspIsIframeIndexingSupported");

	META_STATUS			metaStatus;

	metaStatus = META_SUCCESS;

	if (bCapsIsValid == XFALSE)
	{
		META_PRINT_WARN_0( "Driver capabilities not yet queried");
		metaStatus = META_FAILURE;
	}
	else
	{
		/*
			If bCapsIsValid is XTRUE it means RaspHighEnableRasp was called and
			raspCapabilities and raspPayloadQueueCapabilities are initialized.
			Also, if this API was called it means MetaRaspEnableRasp returned SUCCESS
			and we already checked for conflicts between rasp caps and config
			file and there are no conflicts - hence the value in config file is
			returned and no need to check for conflicts again.
		*/
		*pBIframeIndexingSupported = *pbMpeg2IframeIndexingEnabledInCfgFile;
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRspIsPtsIndexingSupported(XBOOL *pbPtsIndexingSupportedInCfgFile)
{
	META_DEBUG_DEFINE_FUNC("MetaRspIsPtsIndexingSupported");

	META_STATUS			metaStatus;

	metaStatus = META_SUCCESS;

	if (bCapsIsValid == XFALSE)
	{
		META_PRINT_WARN_0( "Driver capabilities not yet queried");
		metaStatus = META_FAILURE;
	}
	else
	{
		/*
			If bCapsIsValid is XTRUE it means RaspHighEnableRasp was called and
			raspCapabilities and raspPayloadQueueCapabilities are initialized.
			Also, if this API was called it means MetaRaspEnable returned SUCCESS
			and we already checked for conflicts between rasp caps and config
			file and there are no conflicts - hence the value in config file is
			returned and no need to check for conflicts again.
		*/
		*pbPtsIndexingSupportedInCfgFile = *pbPtsIndexingEnabledInCfgFile;
	}

	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaRspIsTickEventSupported(XBOOL *pBTickEventSupported)
{
	META_DEBUG_DEFINE_FUNC("MetaRspIsTickEventSupported");

	META_STATUS			metaStatus;

	metaStatus = META_SUCCESS;

	if (bCapsIsValid == XFALSE)
	{
		META_PRINT_WARN_0( "Driver capabilities not yet queried");
		metaStatus = META_FAILURE;
	}
	else
	{
		if ((raspCapabilities.supported_events & COMMON_INTERNAL_RASP_TICK) == COMMON_INTERNAL_RASP_TICK)
		{
			*pBTickEventSupported = XTRUE;
		}
		else
		{
			*pBTickEventSupported = XFALSE;
		}
	}

	return(metaStatus);
}

#ifdef META_RASP_SHARING
/*===========================================================================*/
META_STATUS MetaRspCoordinateFirstAvailablePacket (
								META_CONTEXT 	   	masterConHandle,
								META_PACKET_NUM	   	*pSuggestedPacket,
								XULONG 				pktInterval,
								META_PACKET_NUM 	*pFinalPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaRspCoordinateFirstAvailablePacket");

	RASP_CONTEXT	   *pContext;
	META_STATUS			metaStatus;
	META_PACKET_NUM		pktInterval64;
	META_PACKET_NUM		skipPktMultiplier;
	META_PACKET_NUM		temp64;

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer1;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_3("(mcon=0x%lx, interval=%lu, MS suggested pkt=%s)",
					masterConHandle,
					pktInterval,
					MetaUtlXi64ToHex(*pSuggestedPacket,hex64Buffer));

	metaStatus = getContextByMeta(masterConHandle, &pContext);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't allocate Context 0x%lx!", masterConHandle);
	}
	else
	{
		XI64SetLong(&pktInterval64,0,pktInterval);

		NDS_OS_Enter_Critical();

		getLargestPacketTimeFromBeginRasp(	pContext,
										  	&pContext->lastPacketBeforeHandshake,
										  	&pContext->lastTimeBeforeHandshake);

		/*
		   Handshake packet must be higher than the last received packet from Rasp.
		   The case when last packet equals suggested or suggested + X intervals for
		   simplicity purposes is treated as if another interval should be skipped
		   In case no RASP events were received the suggested packet can be used
		   (expected to be 0)
		 */

		if(   (XI64GR(pSuggestedPacket, &pContext->lastPacketBeforeHandshake)
		   || (MetaUtlTestInvalidUI64(&(pContext->lastPacketBeforeHandshake)))))
		{
			pContext->handShakePacket = *pSuggestedPacket;
		}
		else
		{
			/*
			      skipPktMultiplier = (( lastPacketBeforeHandshake - pSuggestedPacket ) / pktInterval64 ) + 1
			      handShakePacket = pSuggestedPacket + pktInterval64 * skipPktMultiplier
			*/

			XI64Sub(&temp64,&pContext->lastPacketBeforeHandshake,pSuggestedPacket);
			XI64Div(&temp64, &temp64, &pktInterval64);
			XI64Add(&skipPktMultiplier,&temp64,&One64);

			XI64Mul(&temp64, &skipPktMultiplier, &pktInterval64);
			XI64Add(&pContext->handShakePacket,pSuggestedPacket,&temp64);
		}

		NDS_OS_Exit_Critical();

		*pFinalPacket = pContext->handShakePacket;

		META_PRINT_DEBUG_5("(con=0x%lx xCon=0x%lx) last pkt and time before handshake=%s %s, handshake packet %s",
						pContext->masterConHandle,
						pContext->connectionHandle,
						MetaUtlXi64ToHex(pContext->lastPacketBeforeHandshake,hex64Buffer),
						MetaUtlXi64ToHex(pContext->lastTimeBeforeHandshake,hex64Buffer1),
						MetaUtlXi64ToHex(pContext->handShakePacket,hex64Buffer2));
	}

	return (metaStatus);
}
#endif

#ifdef META_RASP_SHARING
/*===========================================================================*/
META_STATUS MetaRspStopRecAtLastRaspEvent (
								META_CONTEXT				masterConHandle,
								META_FN_STOP_PACKET_NOTIFY	fnStopPacketNotify)
{
	META_DEBUG_DEFINE_FUNC("MetaRspStopRecAtLastRaspEvent");

	RASP_CONTEXT	   *pContext;
	META_STATUS			metaStatus;
	XSTATUS				raspStatus;

	META_PRINT_DEBUG_1("con=0x%lx", masterConHandle);

	metaStatus = getContextByMeta(masterConHandle, &pContext);

	if (metaStatus == META_SUCCESS)
	{
		pContext->fnStopPacketNotify = fnStopPacketNotify;
		raspStatus = RaspGetLastRaspPacketAndTime(pContext->connectionHandle,
												  pContext->raspHighConHandle);
		if (raspStatus != XSTATUS_OK)
		{
			metaStatus = META_FAILURE;
		}
	}
	else
	{
		metaStatus = META_FAILURE;
		META_PRINT_FATAL_1( "can't find a matching Context 0x%lx!", masterConHandle);
	}

	return (metaStatus);
}
#endif

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * openRecordNotify -- start RASP processing for a recording
 *
 * This function is called at the start of Recording.  If the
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

static META_STATUS openRecordNotify	(META_CONTEXT			masterConHandle,
									 XCONNECTION			connectionHandle,
									 META_FILE_DIR			src_url)
{
	META_DEBUG_DEFINE_FUNC("openRecordNotify");

	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;
	RASP_HIGH_CONTEXT			raspHighConHandle;
	MASTER_CONTEXT_INFO			masterConInfo;
	int							osStatus;

	raspHighConHandle 	= RASP_NULL_HANDLE;

	META_PRINT_DEBUG_2( "(con=0x%lx, xcon=0x%lx) ...",
				  masterConHandle,
				  connectionHandle);

	/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle,
										XTRUE,
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(metaStatus);
		}
	}
	else
	{
		META_PRINT_ERROR_1("MetaUtlGetMasterContextInfo failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	/* Get an available RASP Context Descriptor, returning error if none. */
	if ((osStatus = NDS_OS_RequestSemaphore(rspStartStopSem)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1("NDS_OS_RequestSemaphore returned status %d!", osStatus);
		return(META_FAIL_RTOS);
	}

	metaStatus = getContextByConMeta(connectionHandle, masterConHandle, &pContext);

	if ((osStatus = NDS_OS_ReleaseSemaphore(rspStartStopSem)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1("NDS_OS_ReleaseSemaphore returned status %d!", osStatus);
		return(META_FAIL_RTOS);
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't allocate Context 0x%lx!", masterConHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Now set up the RASP Context for this Recording.
		 */
		resetRaspEventFieldsInContext(pContext);

		clearHandshakePacketTimeValues(masterConInfo.actionType, pContext);

#ifdef META_RASP_SHARING
		metaStatus = getLockExistingRaspContext(masterConHandle, connectionHandle, &raspHighConHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "can't get existing rasp high context handle for MDI con 0x%lx!", masterConHandle);
		}
#endif

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaRaspGetRaspHighConHandle (connectionHandle, masterConHandle, &raspHighConHandle);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_1( "can't get the rasp high context handle 0x%lx!", masterConHandle);
			}
		}
	}

	/*
	  Pls note that if the rasp high task has higher priority than the current
	  task, then RaspOpen can be called from within MetaRaspGetRaspHighConHandle
	  and the callback handleOpenNotify can be called before
	  MetaRaspGetRaspHighConHandle is returned and thus the state will be
	  META_STATE_OPEN or OPEN_FAILED.

	  If the state is already opened, i.e. the rasp has already been called and
	  it is not because of the call above to MetaRaspGetRaspHighConHandle, notify.
	*/

	if (metaStatus == META_SUCCESS)
	{
		if (   (pContext->state == META_STATE_OPEN)
			&& (pContext->attachRaspHighCon > 1)
		   )
		{
			metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
										 META_STATE_OPEN,
										 META_SUCCESS,
										 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
										 Zero64,
										 Zero64);
			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_2("MetaSupRecordNotify failed for con=0x%lx, metaStatus=%d",
	                                pContext->masterConHandle,
	                                metaStatus);
			}
		}
		/* if open has already called and failed, notify */
		else if (   (pContext->errorState == OPEN_FAILED)
				 && (pContext->attachRaspHighCon > 1)
				)
		{
			metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
											 META_STATE_OPEN,
											 META_FAIL_RASP_HIGH_LEVEL,
											 META_ERROR_CONTEXT_FAILURE,
											 Zero64,
											 Zero64);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_2("MetaSupRecordNotify failed for con=0x%lx, metaStatus=%d",
	                                pContext->masterConHandle,
	                                metaStatus);
			}
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_WARN_2(
				"Milestone : con = 0x%lx has rasp con = 0x%lx ",
				masterConHandle,
				raspHighConHandle);
	}

	return(metaStatus);
}


/******************************************************************************
 *
 * prepareRecordNotify -- start RASP processing for a recording
 *
 * This function is called at the start of Recording.  If the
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

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("prepareRecordNotify");

	META_STATUS					metaStatus;
	XSTATUS						raspStatus;
	RASP_CONTEXT			   *pContext;
	META_TRANSPORT_STREAM_TYPE	tsType;
	RASP_TS_MODE				rspTsMode;
	MASTER_CONTEXT_INFO			masterConInfo;
	XULONG						eventMask;
    RASP_INDEXER_EVENT_TYPE		eventType;
	XBOOL						bTickEventSupported;

	eventType = RASP_EVENT_TYPE;
	metaStatus	= META_SUCCESS;
	bTickEventSupported = XFALSE;
	eventMask = 0;

	META_PRINT_DEBUG_1( "(con=0x%lx) ...", masterConHandle);

	/*	get master context info -
	to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
									masterConHandle,
									XTRUE,
									&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(metaStatus);
		}
	}
	else
	{
		META_PRINT_ERROR_1("MetaUtlGetMasterContextInfo failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	if (	(prepareActivity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP)
		&&	(metaStatus == META_SUCCESS)
		)
	{
		/*
		  Get an available RASP Context Descriptor, returning error if none.
		 */
		metaStatus = getContextByMeta(masterConHandle, &pContext);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "can't allocate Context 0x%lx!",
						  masterConHandle);
		}

		if (metaStatus == META_SUCCESS)
		{
			if(pContext->masterConHandle != masterConHandle)
			{
				META_PRINT_ERROR_2( "pContext->masterConHandle=0x%lx is different from masterConHandle=0x%lx",
									pContext->masterConHandle,
									masterConHandle);
				metaStatus = META_FAIL_INVALID_CONTEXT;
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			if (   (pContext->state != META_STATE_OPEN)
				&& (pContext->state != META_STATE_FREE)
			   )
			{
				META_PRINT_ERROR_2(
					"the state is not OPEN or FREE,"
					" context 0x%lx, state %d",
					masterConHandle,
					pContext->state);
				metaStatus = META_FAIL_INTERNAL;
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus=MetaMwGetTransportStreamType (masterConHandle, &tsType);
			if (	(metaStatus != META_SUCCESS)
				||	(tsType == META_TRANSPORT_STREAM_UNDEF)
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
		/*
		  Set filter for PCRs, if we want to test this.
		 */
#ifdef PCR_EVENT_TEST
			metaStatus = MetaMwGetPid(masterConHandle, META_PCR_PID, &pContext->pcrPid);
			if (	(metaStatus == META_SUCCESS)
				 &&	(pContext->pcrPid != META_INVALID_PID)
			   )
			{
				META_PRINT_DEBUG_1( "PCR PID %u.",
							  pContext->pcrPid);
				raspStatus = RaspAddPidFilter(	pContext->connectionHandle,
												pContext->raspHighConHandle,
												pContext->pcrPid,
												COMMON_PCR_FLAG, RASP_EVENT_TYPE);
				if (raspStatus != XSTATUS_OK)
				{
					META_PRINT_FATAL_1( "RaspAddPidFilter for PCR PID returned status = %u!",
								  raspStatus);
					metaStatus = META_FAILURE;
				}
			}
#else
			pContext->pcrPid = META_INVALID_PID;
#endif
			pContext->pcrEvents = 0;
		}

		/* Start RASP processing */
		if (metaStatus == META_SUCCESS)
		{
			if(tsType == META_TRANSPORT_STREAM_MPEG2)
			{
				rspTsMode = RASP_TS_MODE_MPEG2;
			}
			else
			{
				rspTsMode = RASP_TS_MODE_DSS;
			}

			eventMask = COMMON_FIRST_RECORDED_PACKET;

			metaStatus = MetaRspIsTickEventSupported(&bTickEventSupported);

			if (bTickEventSupported)
			{
#ifndef META_BUILD_ES_PES_INDEXING
			    /*	we don't want to overload the system with tick events as well in case
				    we have es_pes indexing.
				    We'll add tick events to mask only in case there is no es_pes indexing and
				    rasp supports internal tick.
			    */
				eventMask |= COMMON_INTERNAL_RASP_TICK;
#else
#if 0
			    /* 	if Broadcast download (BDL) - no need to receive Rasp ticks, only the
				    first recorded packet. But due to IMS 335518, tick events are recorded.
				    IMS 335518 - if there is no tick events the driver doesn't react as expected.

			    if (masterConInfo.actionType == META_ACTION_TYPE_BDL)
				{
					eventMask |= COMMON_INTERNAL_RASP_TICK;
				}
				*/

				eventMask |= COMMON_INTERNAL_RASP_TICK;
#endif
				eventMask |= COMMON_INTERNAL_RASP_TICK;
#endif
			}
			if ((raspStatus = RaspPrepare(	pContext->connectionHandle,
											pContext->raspHighConHandle,
											eventMask,
											eventType,
											rspTsMode))
				!= XSTATUS_OK)
			{
				META_PRINT_FATAL_1( "RaspPrepare returned status %u.", raspStatus);
				metaStatus = META_FAILURE;
			}
		}
	}/*if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP)*/

	if (	(prepareActivity == META_PREPARE_ACTIVITY_OPEN_INDEX_FILES)
		&&	(metaStatus == META_SUCCESS)
		)
	{
		metaStatus = MetaSupRecordNotify(masterConHandle,
										 META_STATE_PREPARE,
										 META_SUCCESS,
										 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
										 Zero64,
										 Zero64);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_2("MetaSupRecordNotify failed for con=0x%lx, metaStatus=%d",
	                            pContext->masterConHandle,
	                            metaStatus);
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * runRecordNotify -- start RASP processing for a recording
 *
 * This function is called at the start of Recording.  If the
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

static META_STATUS runRecordNotify	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("runRecordNotify");

	META_STATUS					metaStatus;
	XSTATUS						raspStatus;
	RASP_CONTEXT			   *pContext;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_DEBUG_1( "(con=0x%lx) ...",
				  masterConHandle);

	/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle,
										XTRUE,
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(metaStatus);
		}
	}
	else
	{
		META_PRINT_ERROR_1("MetaUtlGetMasterContextInfo failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	/*
	  Get an available RASP Context Descriptor, returning error if none.
	 */
	metaStatus = getContextByMeta(masterConHandle, &pContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't allocate Context 0x%lx!", masterConHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		if(pContext->masterConHandle != masterConHandle)
		{
			META_PRINT_ERROR_2( "pContext->masterConHandle=0x%lx is different from masterConHandle=0x%lx",
								pContext->masterConHandle,
								masterConHandle);
			metaStatus = META_FAIL_INVALID_CONTEXT;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if(   (pContext->state != META_STATE_PREPARE)
		   && (pContext->state != META_STATE_STOP))
		{
			META_PRINT_ERROR_2( "context 0x%lx wrong state %u",
						  masterConHandle,
						  pContext->state);
			metaStatus = META_FAIL_INTERNAL;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((raspStatus = RaspRun(pContext->connectionHandle, pContext->raspHighConHandle)) != XSTATUS_OK)
		{
			META_PRINT_FATAL_1( "RaspRun returned status %u.",
						  raspStatus);
			metaStatus = META_FAILURE;
		}
	}

	return(metaStatus);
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

static META_STATUS stopRecordNotify	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("stopRecordNotify");

	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	RASP_CONTEXT		   *pContext;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_PRINT_DEBUG_1( "(con=0x%lx) ...", masterConHandle);

	/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle,
										XTRUE,
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(metaStatus);
		}
	}
	else
	{
		META_PRINT_ERROR_1("MetaUtlGetMasterContextInfo failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	/*
	  Get the RASP Descriptor for the Context.
	 */
	metaStatus = getContextByMeta(masterConHandle, &pContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't find Context 0x%lx!", masterConHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		if (pContext->masterConHandle != masterConHandle)
		{
			META_PRINT_ERROR_2( "pContext->masterConHandle=0x%lx is different from masterConHandle=0x%lx",
								pContext->masterConHandle,
								masterConHandle);
			metaStatus = META_FAIL_INVALID_CONTEXT;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if(pContext->state != META_STATE_RUN)
		{
			META_PRINT_DEBUG_1( "no need to stop, the state is not RUN, context 0x%lx", masterConHandle);
			metaStatus = META_FAIL_INTERNAL;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((raspStatus = RaspStop(pContext->connectionHandle, pContext->raspHighConHandle)) != XSTATUS_OK)
		{
			META_PRINT_FATAL_1( "RaspStop returned status %u.",
						  raspStatus);
			metaStatus = META_FAILURE;
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * freeRecordNotify -- stop RASP processing for a recording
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

static META_STATUS freeRecordNotify	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("freeRecordNotify");

	META_STATUS				metaStatus;
	RASP_CONTEXT		   *pContext;
	MASTER_CONTEXT_INFO		masterConInfo;
	int 					i;

	META_PRINT_DEBUG_1( "(con=0x%lx) ...", masterConHandle);

	/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle,
										XTRUE,
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(metaStatus);
		}
	}
	else
	{
		META_PRINT_ERROR_1("MetaUtlGetMasterContextInfo failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	/*
	  Get the RASP Descriptor for the Context.
	 */
	metaStatus = getContextByMeta(masterConHandle, &pContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't find Context 0x%lx!",  masterConHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		if (pContext->masterConHandle != masterConHandle)
		{
			META_PRINT_ERROR_2( "pContext->masterConHandle=0x%lx is different from masterConHandle=0x%lx",
								pContext->masterConHandle,
								masterConHandle);
			metaStatus = META_FAIL_INVALID_CONTEXT;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if(pContext->state == META_STATE_OPEN)
		{
			META_PRINT_DEBUG_2( "context 0x%lx no need to free, the state is OPENED %u",
						  masterConHandle,
						  pContext->state);
		}
		else if(   (pContext->state != META_STATE_PREPARE)
				&& (pContext->state != META_STATE_STOP))
		{
			META_PRINT_ERROR_2( "context 0x%lx wrong state %u",
								masterConHandle,
								pContext->state);
			metaStatus = META_FAIL_INTERNAL;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
		  Now set up the RASP Context for the next Recording or resume recording.
		 */
#ifdef META_RASP_SHARING
		/* using critical section in order to avoid copy (at getLockExistingRaspContext) during reseting */
		NDS_OS_Enter_Critical();
#endif
		pContext->firstUsedEntryInTpHeaderQueue 		= 0;
		pContext->firstUsedEntryInTpPayloadQueue		= 0;
		pContext->firstAvailableEntryInTpHeaderQueue	= 0;
		pContext->firstAvailableEntryInTpPayloadQueue	= 0;
		pContext->bReorderingNeeded					= XFALSE; /* RONNI - TBD - this is for testing only; for real it should be initialized to one queue*/
		MetaUtlSetInvalidUI64(&pContext->lastTpHeaderEventPacket);
		MetaUtlSetInvalidUI64(&pContext->lastTpPayloadEventPacket);
		MetaUtlSetInvalidUI64(&pContext->lastPacketBeforeHandshake);
		MetaUtlSetInvalidUI64(&pContext->lastTpHeaderEventTime);
		MetaUtlSetInvalidUI64(&pContext->lastTpPayloadEventTime);
		MetaUtlSetInvalidUI64(&pContext->tpHeaderAccumulatedTime);
		MetaUtlSetInvalidUI64(&pContext->tpPayloadAccumulatedTime);
		MetaUtlSetInvalidUI64(&pContext->lastTimeBeforeHandshake);

		pContext->bStopPacketNotifyWasCalled		= XFALSE;
		MetaUtlSetInvalidUI64(&pContext->synchStopPacket);
		MetaUtlSetInvalidUI64(&pContext->synchStopTime);

		/*
			handShakePacket and handShakeTime are not cleared here on purpose.
			Their clearing is done at last packet of recording
			to make sure that events that could be received after last packet due to sharing of connection with live
			are disregarded from after getting the last packet
		*/
		pContext->tpHeaderTicksAtAccumulated			= 0;
		pContext->tpPayloadTicksAtAccumulated			= 0;
		pContext->maxIntervalPackets					= 0;
		pContext->maxIntervalTicks						= 0;
		pContext->lastTpHeaderTicks 					= 0;
		pContext->lastTpPayloadTicks					= 0;
		pContext->bRecordingIsRunning					= XFALSE;

		for (i=0; i<MAX_EVENTS_IN_REORDERING_QUEUE; i++)
		{
			MetaUtlSetInvalidUI64(&pContext->tpHeaderReorderingQueue[i].eventTime);
			MetaUtlSetInvalidUI64(&pContext->tpHeaderReorderingQueue[i].packetNumber);
			MetaUtlSetInvalidUI64(&pContext->tpPayloadReorderingQueue[i].eventTime);
			MetaUtlSetInvalidUI64(&pContext->tpPayloadReorderingQueue[i].packetNumber);
		}
#ifdef META_RASP_SHARING
		NDS_OS_Exit_Critical();
#endif

		/*
		  if we get here, we want to call FREE if the state is either PREPARE
		  or STOP as those are the only valid states after which FREE should
		  come.  If we got here from OPEN, it means that the prepare failed.
		 */
		if(pContext->state != META_STATE_OPEN)
		{
			metaStatus = handleFree(pContext);
		}
		else
		{
			/*
				If we got here in state OPEN, that means that prepare
				failed at some point (since only once prepare is successful
				the state is changed to PREPARE).
				When prepare of rasp fails asynchronously, handleFree() was
				already called from the error in PREPARE, so no more error
				recovery is needed. meta_sup calls FREE, and we arrive here
				with the state OPEN.  Since we do not call handleFree above,
				the callback to meta_sup will not occur, so generate it here.
			*/
			metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
											 META_STATE_FREE,
											 META_SUCCESS,
											 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
											 Invalid64,
											 Invalid64);
		    if (metaStatus != META_SUCCESS)
		    {
			    META_PRINT_ERROR_2("MetaSupRecordNotify failed for con=0x%lx, metaStatus=%d",
	                                pContext->masterConHandle,
	                                metaStatus);
		    }
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * closeRecordNotify -- stop processing for a recording
 *
 * This function is called at the end of Recording.
 *
 * INPUTS
 *		masterConHandle			Metadata Context
 *		contextMode				indicates whether Record or Play is stopping
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static META_STATUS closeRecordNotify	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("closeRecordNotify");

	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_PRINT_DEBUG_1( "(con=0x%lx) ...", masterConHandle);

	/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle,
										XTRUE,
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(metaStatus);
		}
	}
	else
	{
		META_PRINT_ERROR_1("MetaUtlGetMasterContextInfo failed on con=0x%lx", masterConHandle);
		return(metaStatus);
	}

	/*
	  Get the Descriptor for the Context.
	 */
	metaStatus = getContextByMeta(masterConHandle, &pContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't find Descriptor for Context 0x%lx!",
					  masterConHandle);
	}

	if (metaStatus == META_SUCCESS)
	{
		if(pContext->masterConHandle != masterConHandle)
		{
			META_PRINT_ERROR_2( "pContext->masterConHandle=0x%lx is different from masterConHandle=0x%lx",
								pContext->masterConHandle,
								masterConHandle);
			metaStatus = META_FAIL_INVALID_CONTEXT;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		/*
			We might get here as a result of kipul of failure during open, and it is possible
			that we get here before the openNotify has been received from the rasp, in which
			case the state will be INVALID
		*/
		if (   (pContext->state != META_STATE_OPEN)
			&& (pContext->state != META_STATE_FREE)
			&& (pContext->state != META_STATE_INVALID)
		   )
		{
			META_PRINT_ERROR_2( "context 0x%lx wrong state %u",
						  masterConHandle,
						  pContext->state);
			metaStatus = META_FAIL_INTERNAL;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_3( "call to release the rasp handle - rasp con=%lu, xCon = 0x%lx, mdi con = 0x%lx ...",
					  pContext->raspHighConHandle,
					  pContext->connectionHandle,
					  pContext->masterConHandle);

		metaStatus = MetaRaspRelRaspHighConHandle (pContext->raspHighConHandle, masterConHandle);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1( "failed to release the rasp high context of MDI con = 0x%lx!",
						  masterConHandle);
		}
	}

	return(metaStatus);
}

#ifdef META_RASP_SHARING
/******************************************************************************
 *
 * getLockExistingRaspContext -- convert the asynchronous call to synchronous call
 *
 * This function is called during open.
 * checking if there is a context with the same rasp.
 * if there is such a context the, the relevant fields will be copied to the new context
 * the copy done where but not at openRecordNotify, since it should be done at the rasp high context,
 * in order to avoid race condition of closing rasp / getting events during coping the context
 *
 * INPUTS
 *		masterConHandle			Metadata Context
 *		connectionHandle			xcon
 *
 * OUTPUTS
 *		pRaspHighConHandle		the rasp context for this xcon.
 *								would be NULL in all cases except rasp sharing
 *
 ******************************************************************************/
static META_STATUS getLockExistingRaspContext(META_CONTEXT		 masterConHandle,
											  XCONNECTION	 	 connectionHandle,
										      RASP_HIGH_CONTEXT	*pRaspHighConHandle)
{
	META_DEBUG_DEFINE_FUNC("getLockExistingRaspContext");

	XSTATUS					raspStatus;
	META_STATUS				metaStatus;
	int						osStatus;
	META_CONTEXT_OFF		conOffset;
	RASP_CONTEXT			*pContext;
	RASP_CONTEXT			*pOtherContext;
	RASP_CONTEXT			*pBestContext;
	int 					i;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
#endif

	META_PRINT_DEBUG_1( "(xcon=0x%lx) ", connectionHandle);

	*pRaspHighConHandle = RASP_NULL_HANDLE;
	pBestContext = NULL;

	metaStatus = getContextByMeta(masterConHandle, &pContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1( "can't find Descriptor for Context 0x%lx!", masterConHandle);
		return(metaStatus);
	}

	if ((osStatus = NDS_OS_RequestSemaphore(rspSem)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1("NDS_OS_RequestSemaphore returned status %d!", osStatus);
		return(META_FAIL_RTOS);
	}

	raspStatus = RaspGetLockExistingRaspHandleWithSameRasp(connectionHandle);

	if (raspStatus == XSTATUS_OK)
	{
		if ((osStatus = NDS_OS_RequestSemaphore(rspSem)) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("NDS_OS_RequestSemaphore returned status %d!", osStatus);
			return(META_FAIL_RTOS);
		}

		/*
		   The matching RASP high context for this xcon was set in the notification
		   function from the RASP.
		  */
		if (pContext->errorState == ERROR_INVALID)
		{
			*pRaspHighConHandle = existingRaspCon;
		}
		else
		{
			META_PRINT_FATAL_1( "RaspGetLockExistingRaspHandleWithSameRasp returns %u!", pContext->errorState);
			metaStatus = META_FAILURE;
		}

		if ((osStatus = NDS_OS_ReleaseSemaphore(rspSem)) != NDS_OS_STATUS_OK)
		{
			META_PRINT_FATAL_1("NDS_OS_ReleaseSemaphore returned status %d!", osStatus);
			return(META_FAIL_RTOS);
		}

		if (metaStatus == META_SUCCESS)
		{
			if (*pRaspHighConHandle == RASP_NULL_HANDLE)
			{
				META_PRINT_DEBUG_1("RASP Context was not found for xCon 0x%lx", connectionHandle);
			}
			else
			{
				META_PRINT_DEBUG_2("RASP Context 0x%lx was found for xCon 0x%lx", *pRaspHighConHandle, connectionHandle);

				conOffset = 0;
				/* using critical section in order to avoid copy while resetting value at freeRecordNotify*/
				NDS_OS_Enter_Critical();

				/* looking for the best context, in order to copy the events data from.
					the context rank is (according to the context state):
						1. running context, since it has all the fields updated.
						2. open / prepare - all the fields are updated.
						3. stop - only if the relevant fields haven't been reset yet, since it reset at free, before changing the state to freed
						4. stop -after resetting the relevant fields
						5. free - the fields where already reset

						2 & 3 are equivalent
						4 & 5 are equivalent
				*/
				while (metaStatus == META_SUCCESS)
				{
					metaStatus = getNextRaspContext(*pRaspHighConHandle, &conOffset, &pOtherContext);
					conOffset++;
					if (metaStatus != META_SUCCESS)
					{
						/* they are no more contexts */
						break;
					}
					if (pOtherContext->state == META_STATE_RUN)
					{
						/* during run all the needed fields are initailezed, no need to look for better context */
						pBestContext = pOtherContext;
						break;
					}

					if (pBestContext == NULL)
					{
						/* this is the first context */
						pBestContext = pOtherContext;
						continue;
					}

					if ((pOtherContext->state == META_STATE_OPEN) || (pOtherContext->state == META_STATE_PREPARE))
					{
						/* during open and prepare all the relevant fields are initialiezed (but we don't check valEvents) */
						pBestContext = pOtherContext;
						continue;
					}

					if (	(pOtherContext->state == META_STATE_STOP)
						&&	(	(pBestContext->state == META_STATE_FREE)
							||	(	(pBestContext->state == META_STATE_STOP)
								&&	(MetaUtlTestInvalidUI64 (&pBestContext->lastTpHeaderEventPacket))
								&&	(MetaUtlTestInvalidUI64 (&pBestContext->lastTpPayloadEventPacket))
								&&	(	(!MetaUtlTestInvalidUI64 (&pOtherContext->lastTpHeaderEventPacket))
									||	(!MetaUtlTestInvalidUI64 (&pOtherContext->lastTpPayloadEventPacket))))))
					{
						/* since the context fields are reset during free but BEFORE changing the state to free,
							context that have "stop" state may have reset values.
						if the pOtherContext state is stop and the pBestContext state  is free, stop is better (stop may be not reset)
						if the both (pOtherContext and pBestContext) state is stop and pOtherContext wasn't reset yet, use it */
						pBestContext = pOtherContext;
						continue;
					}
				}
				/* fixing the getNextRaspContext status */
				metaStatus = META_SUCCESS;

				pContext->pcrPid = pBestContext->pcrPid;
				pContext->pcrEvents = pBestContext->pcrEvents;
				pContext->pcrLast = pBestContext->pcrLast;
				pContext->ticksAtPcrLast = pBestContext->ticksAtPcrLast;
				pContext->pcrSinceFirst = pBestContext->pcrSinceFirst;
				pContext->ticksSinceFirstPcr = pBestContext->ticksSinceFirstPcr;
				pContext->pcrDeviationMin = pBestContext->pcrDeviationMin;
				pContext->pcrDeviationMax = pBestContext->pcrDeviationMax;
				pContext->lastTpHeaderEventPacket = pBestContext->lastTpHeaderEventPacket;
				pContext->lastTpPayloadEventPacket = pBestContext->lastTpPayloadEventPacket;
				pContext->lastTpHeaderEventTime = pBestContext->lastTpHeaderEventTime;
				pContext->lastTpPayloadEventTime = pBestContext->lastTpPayloadEventTime;
				pContext->tpHeaderAccumulatedTime = pBestContext->tpHeaderAccumulatedTime;
				pContext->tpPayloadAccumulatedTime = pBestContext->tpPayloadAccumulatedTime;
				pContext->tpHeaderTicksAtAccumulated = pBestContext->tpHeaderTicksAtAccumulated;
				pContext->tpPayloadTicksAtAccumulated = pBestContext->tpPayloadTicksAtAccumulated;
				pContext->maxIntervalPackets = pBestContext->maxIntervalPackets;
				pContext->maxIntervalTicks = pBestContext->maxIntervalTicks;
				pContext->lastTpHeaderTicks = pBestContext->lastTpHeaderTicks;
				pContext->lastTpPayloadTicks = pBestContext->lastTpPayloadTicks;
				for (i=0; i<MAX_EVENTS_IN_REORDERING_QUEUE; i++)
				{
					pContext->tpHeaderReorderingQueue[i].eventTime= pBestContext->tpHeaderReorderingQueue[i].eventTime;
					pContext->tpHeaderReorderingQueue[i].packetNumber = pBestContext->tpHeaderReorderingQueue[i].packetNumber;
					pContext->tpPayloadReorderingQueue[i].eventTime= pBestContext->tpPayloadReorderingQueue[i].eventTime;
					pContext->tpPayloadReorderingQueue[i].packetNumber = pBestContext->tpPayloadReorderingQueue[i].packetNumber;
				}
				pContext->firstUsedEntryInTpHeaderQueue = pBestContext->firstUsedEntryInTpHeaderQueue;
				pContext->firstUsedEntryInTpPayloadQueue = pBestContext->firstUsedEntryInTpPayloadQueue;
				pContext->firstAvailableEntryInTpHeaderQueue = pBestContext->firstAvailableEntryInTpHeaderQueue;
				pContext->firstAvailableEntryInTpPayloadQueue = pBestContext->firstAvailableEntryInTpPayloadQueue;

				NDS_OS_Exit_Critical();

				META_PRINT_TRACE_8( "(con=0x%lx, xCon=0x%lx) tpHeaderTicksAtAccumulated=0x%lx tpPayloadTicksAtAccumulated=0x%lx "
									"lastTpHeaderEventPacket=%s lastTpPayloadEventPacket=%s tpHeaderAccumulatedTime=%s tpPayloadAccumulatedTime=%s",
									masterConHandle,
									connectionHandle,
									pContext->tpHeaderTicksAtAccumulated,
									pContext->tpPayloadTicksAtAccumulated,
									MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket,hex64Buffer),
									MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket,hex64Buffer1),
									MetaUtlXi64ToHex(pContext->tpHeaderAccumulatedTime,hex64Buffer2),
									MetaUtlXi64ToHex(pContext->tpPayloadAccumulatedTime,hex64Buffer3));

				META_PRINT_TRACE_4( "(con=0x%lx, xCon=0x%lx) context data was copied from  con=0x%lx, xCon=0x%lx",
									masterConHandle,
									connectionHandle,
									pBestContext->masterConHandle,
									pBestContext->connectionHandle);
			}
		}
	}
	else
	{
		metaStatus = META_FAILURE;
		META_PRINT_ERROR_1 ("RaspGetLockExistingRaspHandleWithSameRasp failed with stat=%d", raspStatus);
	}

	return (metaStatus);

}
#endif


/******************************************************************************
 *
 * commonRaspEventValidation -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		raspHighConHandle	rasp connection for the recording
 *		connectionHandle		xConn of the
 *		isLastEvent			is it the last event (triggered by stop)
 *		pRaspEvent			-> event received from the RASP Low Level
 *		pPacketPayload		-> pointer to teh payload of the packet
 *		payloadLength			-> length of the payload
 *		isLastEvent			-> tells if it is the last event of the stream
 *		queueId				-> ID of the queue the event came from
 *
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static META_STATUS commonRaspEventValidation(	RASP_CONTEXT			   *pContext,
										XCONNECTION 				connectionHandle,
										XBOOL						isLastEvent,
										XBOOL						isHeaderEvent,
										META_PACKET_NUM 			currentEventPacket,
										XULONG						currentEventTicks,
										XBOOL						*pbIsFirstRecordedPkt)

{
	META_DEBUG_DEFINE_FUNC("commonRaspEventValidation");

	META_TIME					lastEventTime;
	XULONG						ticksSinceAccumulated;
	META_TIME					*pThisAccumulatedTime;
	META_PACKET_NUM 			*pThisLastEventPacket;
	META_TIME					*pThisLastEventTime;
	XULONG						*pThisTicksAtAccumulated;
	XULONG						*pThisLastTicks;
	META_STATUS					metaStatus;
	META_STATUS					valEventStatus;

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer1;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	metaStatus = META_SUCCESS;


	if (isHeaderEvent == XTRUE)
	{
		pThisAccumulatedTime = &(pContext->tpHeaderAccumulatedTime);
		pThisLastEventTime = &(pContext->lastTpHeaderEventTime);
		pThisLastEventPacket = &(pContext->lastTpHeaderEventPacket);
		pThisLastTicks = &(pContext->lastTpHeaderTicks);
		pThisTicksAtAccumulated = &(pContext->tpHeaderTicksAtAccumulated);
	}
	else
	{
		pThisAccumulatedTime = &(pContext->tpPayloadAccumulatedTime);
		pThisLastEventTime = &(pContext->lastTpPayloadEventTime);
		pThisLastEventPacket = &(pContext->lastTpPayloadEventPacket);
		pThisLastTicks = &(pContext->lastTpPayloadTicks);
		pThisTicksAtAccumulated = &(pContext->tpPayloadTicksAtAccumulated);
	}

	*pbIsFirstRecordedPkt	= XFALSE;

	/* ignoring last event if the event wasn't triggered by my xConn,
	otherwise we will come across valEvent, since event that was generated before the last event will appear after it.
	i.e. events that recieved at raspStop (RHL) for of other connection, on the same rasp,
		between sendRemainingRaspEvent and DEMUX_RASP_GET_TIMER_AND_TP_NUMBER */
	META_GO((isLastEvent == XFALSE) || (connectionHandle == pContext->connectionHandle));

	/*
		The following is used to determine when to notify about Record Running.
		This should be done only when the first rasp packet is received, regardless
		of which queue it came from.
 		If we are in Live - don't consider first recording packet, since pContext->handShakePacket will be infinity
		If we are in Recording but the event received is smaller than the handshake packet, don't consider that recording started
		If we are in Recording, and recording was started before, don't consider that recording started
	*/
	if (   (XI64GE(&currentEventPacket,&pContext->handShakePacket))
		&& (pContext->bRecordingIsRunning == XFALSE))
	{
		*pbIsFirstRecordedPkt = XTRUE;
	}

	/*
	  If this is the first event from the specific queue in the recording, initialize fields.
	 */
	if (MetaUtlTestInvalidUI64(pThisAccumulatedTime))
	{
		/*
		 	 Do not ignore the event even if COMMON_FIRST_RECORDED_PACKET
		 	 isn't set as it might be set only for one of the queues.
		 */

        XI64SetLong(&lastEventTime, 0, 0);
		NDS_OS_Enter_Critical();
		XI64SetLong(&pContext->lastTpHeaderEventPacket, 0, 0);
		XI64SetLong(&pContext->lastTpPayloadEventPacket, 0, 0);
		XI64SetLong(&pContext->lastTpHeaderEventTime, 0, 0);
		XI64SetLong(&pContext->lastTpPayloadEventTime, 0, 0);
		NDS_OS_Exit_Critical();
		XI64SetLong(&pContext->tpHeaderAccumulatedTime, 0, 0);
		XI64SetLong(&pContext->tpPayloadAccumulatedTime, 0, 0);
		pContext->tpHeaderTicksAtAccumulated	= currentEventTicks;
		pContext->tpPayloadTicksAtAccumulated	= currentEventTicks;
		pContext->lastTpHeaderTicks = currentEventTicks;
		pContext->lastTpPayloadTicks = currentEventTicks;

		pContext->maxIntervalPackets	= 0;
		pContext->maxIntervalTicks		= 0;
	}
	/*
	  If this isn't the first event in the recording, update fields.
	 */
	else
	{
		/* In case of out of order between the queues in the first event this is not an error */
		if (	(XI64Equal0(pThisAccumulatedTime))
			&&	(XI64Equal0(pThisLastEventTime))
			&&	(XI64Equal0(pThisLastEventPacket))
			&&  (currentEventTicks < *pThisLastTicks))
		{
			META_PRINT_WARN_4("rasp con=0x%lx, xCon receiver= 0x%lx, "
							  "out of order between the queues in the first event this is not an error "
							  "currentEventTicks [%lu] < *pThisLastTicks [%lu]",
							  pContext->raspHighConHandle,
							  pContext->connectionHandle,
							  currentEventTicks,
							  *pThisLastTicks);

			metaStatus = META_FAILURE;
			META_GO_IMMEDIATE();
		}


		/* If either the packet number or the time is out of order, aborting after print calculating and printing the event time. */
		valEventStatus = validateEvent(pContext, &currentEventPacket, &currentEventTicks, pThisLastEventPacket, pThisLastTicks);

		/*  Compute the number of ticks since the last whole second.  If it's more than a second, we'll adjust the counters accordingly. */
		ticksSinceAccumulated = currentEventTicks - *pThisTicksAtAccumulated;
		if (ticksSinceAccumulated >= raspTicksPerSecond)
		{
			/* Add 1 second to the accumulated time (whole seconds) and adjust
			  ticksSinceAccumulated.  We make sure that the latter ends up less
			  than a second, in order to get a reasonable result in the time
			  computation below.  Note that this will introduce some error if
			  ticksSinceAccumulated starts off as more than 2 seconds, which
			  would indicate a problem in the RASP. */
			XI64Add(pThisAccumulatedTime, pThisAccumulatedTime, &msecPerSecond64);
			ticksSinceAccumulated = ticksSinceAccumulated % raspTicksPerSecond;

			/* Now set ticksAtAccumulated to be consistent with the RASP timer and ticksSinceAccumulated,
				do it only if this event is valid (otherwise the discriptor must not be changed) */
			if (valEventStatus == META_SUCCESS)
			{
				*pThisTicksAtAccumulated = currentEventTicks - ticksSinceAccumulated;
			}
		}
		/*
		  Now use the accumulated whole seconds, plus the time since then, to
		  compute the time of the event.
		 */
		XI64SetLong(&lastEventTime, 0, ticksSinceAccumulated);
		XI64Mul(&lastEventTime, &lastEventTime, &msecPerSecond64);
		XI64Div(&lastEventTime, &lastEventTime, &raspTicksPerSecond64);
		XI64Add(&lastEventTime, &lastEventTime, pThisAccumulatedTime);

		if (valEventStatus != META_SUCCESS)
		{
			/* When isLast==XTRUE there is a driver bug which makes valEventStatus != META_SUCCESS */
			if (isLastEvent != XTRUE)
			{
				META_PRINT_ERROR_5("rasp con=0x%lx, xCon = 0x%lx, mdi con = 0x%lx: Event validation failed: isLastEvent=%s, isHeaderEvent=%s",
					pContext->raspHighConHandle,
					pContext->connectionHandle,
					pContext->masterConHandle,
					(isLastEvent == XTRUE)? "XTRUE" : "XFALSE",
					(isHeaderEvent == XTRUE)? "XTRUE" : "XFALSE");
				META_PRINT_ERROR_7("rasp con=0x%lx, xCon = 0x%lx, mdi con = 0x%lx: Event validation failed: "
					"eventPkt=%s, eventTime=%s lastEventPkt=%s, lastEventTime=%s",
					pContext->raspHighConHandle,
					pContext->connectionHandle,
					pContext->masterConHandle,
					MetaUtlXi64ToHex(currentEventPacket, hex64Buffer),
					MetaUtlXi64ToHex(lastEventTime, hex64Buffer1),
					MetaUtlXi64ToHex(*pThisLastEventPacket, hex64Buffer2),
					MetaUtlXi64ToHex(*pThisLastEventTime, hex64Buffer3));
				META_GO_IMMEDIATE();
			}
			else
			{
				META_PRINT_WARN_5("rasp con=0x%lx, xCon = 0x%lx, mdi con = 0x%lx: Event validation failed: isLastEvent=%s, isHeaderEvent=%s",
					pContext->raspHighConHandle,
					pContext->connectionHandle,
					pContext->masterConHandle,
					(isLastEvent == XTRUE)? "XTRUE" : "XFALSE",
					(isHeaderEvent == XTRUE)? "XTRUE" : "XFALSE");
				META_PRINT_WARN_7("rasp con=0x%lx, xCon = 0x%lx, mdi con = 0x%lx: Event validation failed: "
					"eventPkt=%s, eventTime=%s lastEventPkt=%s, lastEventTime=%s",
					pContext->raspHighConHandle,
					pContext->connectionHandle,
					pContext->masterConHandle,
					MetaUtlXi64ToHex(currentEventPacket, hex64Buffer),
					MetaUtlXi64ToHex(lastEventTime, hex64Buffer1),
					MetaUtlXi64ToHex(*pThisLastEventPacket, hex64Buffer2),
					MetaUtlXi64ToHex(*pThisLastEventTime, hex64Buffer3));
				META_GO_IMMEDIATE();
			}
		}
	}

	NDS_OS_Enter_Critical();
	*pThisLastEventTime 	= lastEventTime;
	*pThisLastEventPacket 	= currentEventPacket;
	NDS_OS_Exit_Critical();
	*pThisLastTicks			= currentEventTicks;


	META_PRINT_TRACE_5( "(con=0x%lx, xCon=0x%lx), current event : time = %s, pkt = %s tick = 0x%lx",
				  pContext->masterConHandle,
				  pContext->connectionHandle,
				  MetaUtlXi64ToHex(*pThisLastEventTime,hex64Buffer),
				  MetaUtlXi64ToHex(*pThisLastEventPacket,hex64Buffer2),
				 currentEventTicks);
META_EXIT_POINT:
	return metaStatus;
}

/******************************************************************************
 *
 * commonRaspEventLastPacketValidation --
 *
 * INPUTS
 *		xCon					XConn of generator of event to match with this receivers XCon
 *		pContext
 *		pThisLastEventPacket
 *		pThisLastEventTime
 *
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void commonRaspEventLastPacketValidation	(XCONNECTION	 	 		connectionHandle,
												RASP_CONTEXT			   *pContext,
												META_PACKET_NUM				*pThisLastEventPacket,
												META_TIME					*pThisLastEventTime)
{

	META_DEBUG_DEFINE_FUNC("commonRaspEventLastPacketValidation");

	META_FN_LAST_UNREPORTED_PTS_NOTIFY	   *pfnNotifyFunction;
	int							ptsValueWasReturned;
	META_PTS					lastUnreportedPts;
	META_ENTRY_TYPE				entryType;
	MASTER_CONTEXT_INFO 		masterConInfo;
	META_STATUS					metaStatus;
	XBOOL						bIsEntrySaved;
	META_PACKET_NUM				lastEventPacketFromBeginRecord;
	META_TIME					lastEventTimeFromBeginRecord;
#ifdef META_RASP_SHARING
	META_STATUS					status;
#endif
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer1;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif
	/*
		Last packet is the last one as a result of a call to
		DEMUX_RASP_GET_TIMER_AND_TP_NUMBER so we can
		be sure that nothing will come in the other queue greater
		than this

		Before this code is called, make sure that the entire
		queue has been emptied out.
		This is a result of RaspStop which is called from stopRecordNotify.
		The call to empty out the queue will be done in stopRecordNotify
		before the call to RaspStop to ensure that the queue is emptied
		out before here.
	*/

	metaStatus = META_SUCCESS;

	META_PRINT_WARN_4(
		"Milestone : (con=0x%lx, xCon of receiver=0x%lx), last event before stop: time (milli)=%s, packet=%s",
		pContext->masterConHandle,
		connectionHandle,
		MetaUtlXi64ToHex(*pThisLastEventTime,hex64Buffer),
		MetaUtlXi64ToHex(*pThisLastEventPacket,hex64Buffer2));

	/*	Don't handle this event if last event was already handled before (as a result of MS calling
		MetaMstStopRecAtLastRaspEvent) */
	if (pContext->bStopPacketNotifyWasCalled == XTRUE)
	{
		META_PRINT_WARN_2(
			"(con=0x%lx), bStopPacketNotifyWasCalled is XTRUE, not handling this event,"
			"just exist. synchStopPacket=%s, ",
			pContext->masterConHandle,
			MetaUtlXi64ToHex(pContext->synchStopPacket,hex64Buffer));
		META_GO_IMMEDIATE();
	}

	/*	This is now possible in case the RASP failed to retrieve the last packet and time,
		MDI is still informed with "lastEvent" but its value will be invalid */
	META_GO_SET_ERROR_2((!MetaUtlTestInvalidUI64(pThisLastEventTime)) || (!MetaUtlTestInvalidUI64(pThisLastEventPacket)),
						metaStatus, META_FAILURE,
				        "Milestone : (con=0x%lx, xCon=0x%lx), last event is INVALID (rasp error), just return",
				        pContext->masterConHandle,
				        connectionHandle);

	if (MetaIndexIsEntrySaved(pContext->masterConHandle,
				 			  &bIsEntrySaved) != META_SUCCESS)
	{
		/*
		  try to record the latest recorded entry anyway.
		*/
		bIsEntrySaved = XTRUE;
		META_PRINT_ERROR_2( "(con=0x%lx, xCon=0x%lx): failed by MetaIndexIsEntrySaved routine.",
					  pContext->masterConHandle,
					  pContext->connectionHandle);
	}

	metaStatus = MetaUtlGetMasterContextInfo(pContext->masterConHandle,XTRUE,&masterConInfo);

	META_GO_ERROR_3(metaStatus==META_SUCCESS,
					"MetaUtlGetMasterContextInfo failed (status= %d %s), context 0x%lx",
					metaStatus,
					MetaUtlStatusToString(metaStatus),
					pContext->masterConHandle);

	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		/* Translate the time and packet from start of Rasp events to start of recording,
		See MetaRspCoordinateFirstAvailablePacket and commonRaspEventHandshakeHandling for more info. */
		metaStatus = subtractPacketAndTime(	pThisLastEventPacket,
											&pContext->handShakePacket,
											&lastEventPacketFromBeginRecord,
											pThisLastEventTime,
											&pContext->handShakeTime,
											&lastEventTimeFromBeginRecord);

		META_GO_ERROR_6(metaStatus==META_SUCCESS,
						"subtractPacketAndTime failed. context 0x%lx, xcon 0x%lx, pkt=%s, time=%s hs pkt %s hs time %s",
						pContext->masterConHandle,
						pContext->connectionHandle,
						MetaUtlXi64ToHex(*pThisLastEventPacket, hex64Buffer1),
						MetaUtlXi64ToHex(*pThisLastEventTime, hex64Buffer2),
						MetaUtlXi64ToHex(pContext->handShakePacket, hex64Buffer3),
						MetaUtlXi64ToHex(pContext->handShakeTime, hex64Buffer));
	}

	/*
	Regarding Xconnection check, since because of Rasp sharing, last packet is sent both for end of Recording and
	end of Live to Http, need to make sure that last packet received is really last packet of this connection.
	Therefore if this context is not recording, or if it's recording, but last packet was sent on another context / connection -
	disregard the last packet
	*/
	if(		(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	    &&	(bIsEntrySaved == XFALSE)
	    &&	(!XI64Equal0(&lastEventPacketFromBeginRecord))
	  )
	{
		/*
		   In MPEG4 streams, we store entry at packet 0 only AFTER the first
		   I-frame has been detected (including the I-frame length).
		   If the recording is very short and no I-frame has been detected and
		   the recording is stopped (we are in the case of last rasp event) then
		   we store an entry at packet 0 and then the last entry.
		  */
		META_PRINT_WARN_2( "(con=0x%lx, xCon=0x%lx): Force to record index entry for packet 0,"
					  " Before recording last index entry.",
					  pContext->masterConHandle,
					  pContext->connectionHandle);

		if (MetaIndexRecordEntry (pContext->masterConHandle,
								  Zero64,
								  Zero64,
								  META_ENTRY_TYPE_TIME,
								  0,
								  Invalid64) != META_SUCCESS)
		{
			META_PRINT_ERROR_2( "(con=0x%lx, xCon=0x%lx): failed to record first event.",
						  pContext->masterConHandle,
						  pContext->connectionHandle);
		}
	}

	/*
	Regarding Xconnection check, since because of Rasp sharing, last packet is sent both for end of Recording and
	end of Live to Http, need to make sure that last packet received is really last packet of this connection.
	Therefore if it's this context is not recording, or if it's recording, but last packet was sent on another context / connection -
	disregard the last packet
	*/

	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		entryType = META_ENTRY_TYPE_TIME;

		ptsValueWasReturned = 0;
		/*	Only one module (meta_idv/iup/aud is active during recording,
			hence only one notification should return 1		*/
		for (pfnNotifyFunction = &aLastUnreportedPtsNotifyFunc[0];
			pfnNotifyFunction < &aLastUnreportedPtsNotifyFunc[numLastUnreportedPtsNotifyFuncs];
			pfnNotifyFunction++)
		{
			ptsValueWasReturned += (**pfnNotifyFunction) (pContext->masterConHandle, &lastUnreportedPts);
		}

		if (ptsValueWasReturned > 1)
		{
			META_PRINT_ERROR_2  (
						"(con=0x%lx, xCon=0x%lx): got more than one last unreported PTS",
						pContext->masterConHandle,
						pContext->connectionHandle);
			MetaUtlSetInvalidUI64(&lastUnreportedPts);
		}
		else if (ptsValueWasReturned == 0)
		{
			META_PRINT_WARN_2  (
						"(con=0x%lx, xCon=0x%lx): No last unreported PTS",
						pContext->masterConHandle,
						pContext->connectionHandle);
			MetaUtlSetInvalidUI64(&lastUnreportedPts);

		}
		else if (	(ptsValueWasReturned == 1)
				&&	(!MetaUtlTestInvalidUI64(&lastUnreportedPts))
				)
		{
			META_PRINT_DEBUG_3(
						"(con=0x%lx, xCon=0x%lx): last unreported PTS value = %s",
						pContext->masterConHandle,
						pContext->connectionHandle,
						MetaUtlXi64ToHex(lastUnreportedPts,hex64Buffer));
			entryType |= META_ENTRY_TYPE_PTS;
		}

		if (MetaIndexRecordEntry (pContext->masterConHandle,
								 lastEventTimeFromBeginRecord,
								 lastEventPacketFromBeginRecord,
								 entryType,
								 0,
								 lastUnreportedPts) != META_SUCCESS)
		{
			META_PRINT_ERROR_2( "(con=0x%lx, xCon=0x%lx): failed to record the last event.",
						  pContext->masterConHandle,
						  pContext->connectionHandle);
		}
	}

META_EXIT_POINT:

	if (	(pContext->connectionHandle == connectionHandle)
		&&	(pContext->bStopPacketNotifyWasCalled == XFALSE)
		)
	{
		/*	Clear handShakePacket and handShakeTime to make sure that in shared connection (recording + live to http),
			rasp events after last packet is received will be ignored.	*/
		clearHandshakePacketTimeValues(masterConInfo.actionType, pContext);
	}

#ifdef META_RASP_SHARING

	/*	MS expects to get the last absolute last event offset
		i.e without subtructing the handshake packet.

		In case of an error from rasp, pThisLastEventPacket and pThisLastEventTime
		will be invalid values. But MS still expects to get the stop packet notification
		in case MetaMstStopRecAtLastRaspEvent was called.
		Inform MS of an error by sending the invalid packet value and FAILURE status.	*/

	XI64Set(&pContext->synchStopPacket, pThisLastEventPacket);
	XI64Set(&pContext->synchStopTime, pThisLastEventTime);

	/*	Notify MS of the last offset in the recording */
	if (	(pContext->fnStopPacketNotify != NULL)
		&&	(pContext->bStopPacketNotifyWasCalled == XFALSE)
		)
	{
		if ((MetaUtlTestInvalidUI64(pThisLastEventPacket)) || (metaStatus != META_SUCCESS))
		{
			status = META_FAILURE;
			META_PRINT_ERROR_6(
			    "(con=0x%lx, xCon=0x%lx), fnStopPacketNotify was called, status=%s, metaStatus=%s. "
			    "synchStopPacket=%s, synchStopTime(milli)=%s",
			    pContext->masterConHandle,
			    connectionHandle,
			    MetaUtlStatusToString(status),
			    MetaUtlStatusToString(metaStatus),
			    MetaUtlXi64ToHex(pContext->synchStopPacket,hex64Buffer),
			    MetaUtlXi64ToHex(pContext->synchStopTime,hex64Buffer2));
		}
		else
		{
			status = META_SUCCESS;
		}

		(*pContext->fnStopPacketNotify) (pContext->masterConHandle,
										 pContext->synchStopPacket,
										 status);
		pContext->fnStopPacketNotify = NULL;
		NDS_OS_Enter_Critical();
		pContext->bStopPacketNotifyWasCalled = XTRUE;
		NDS_OS_Exit_Critical();

		META_PRINT_WARN_5(
			    "Milestone : (con=0x%lx, xCon=0x%lx), fnStopPacketNotify was called, status=%s. "
			    " synchStopPacket=%s, synchStopTime(milli)=%s",
			    pContext->masterConHandle,
			    connectionHandle,
			    MetaUtlStatusToString(status),
			    MetaUtlXi64ToHex(pContext->synchStopPacket,hex64Buffer),
			    MetaUtlXi64ToHex(pContext->synchStopTime,hex64Buffer2));
	}

#endif

	return;
}

/******************************************************************************
 *
 * commonRaspEventHandshakeHandling -- Handles cases of when handshake time of recording has to be handled
 *
 * This function checks if event should be sent (recording is running) or shouldn't be sent (we are in live
 * or beginning of record before running).
 * If event should be sent, the packet number and time is adjusted to be from beginning of recording and
 *		not from beginning of running of RASP
 * If handshake time was not yet calculated and the current packet can be used to
 * calculate it then it is calculated.
 * If packet is received after handshake was done, but the packet number is before handshake packet, this
 *		packet and time is saved for later calculation of handshake time.
 *
 * INPUTS
 *		pContext			context of record
 *		pPacketNumber		event's packet number
 *		pTime				event's time
 *
 * OUTPUTS
 *		pbSendEvent			Whether this event should be sent as notification to other modules
 *							(for example during Live without Recording it should not be sent)
 *
 *		pPacketNumber		if pbSendEvent is trune then the updated event's packet number
 *		pTime				if pbSendEvent is trune then the updated event's time
 *		pbAddFirstRecoredDescriptor		adding first recorded descriptor to the rasp event
 *										(in case it has the same packet as the handshake)
 *
 ******************************************************************************/
static META_STATUS commonRaspEventHandshakeHandling(RASP_CONTEXT		*pContext,
													META_PACKET_NUM		*pPacketNumber,
													META_TIME			*pTime,
													XBOOL				*pbSendEvent,
													XBOOL				*pbAddFirstRecoredDescriptor)
{
	META_DEBUG_DEFINE_FUNC("commonRaspEventHandshakeHandling");

	META_STATUS					metaStatus;
	META_RASP_EVENT			  	firstRecordedEvent;

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	metaStatus 						= META_SUCCESS;
	*pbSendEvent 					= XFALSE;
	*pbAddFirstRecoredDescriptor 	= XFALSE;

	META_PRINT_TRACE_3("(masterCon=0x%lx, pkt=%s, time=%s",
						pContext->masterConHandle,
						MetaUtlXi64ToHex(*pPacketNumber,hex64Buffer),
						MetaUtlXi64ToHex(*pTime,hex64Buffer1));

	/* Only if we are in the running state all events are relevant */
	if(   (!MetaUtlTestInvalidUI64(&pContext->handShakeTime))
	   && (pContext->state == META_STATE_RUN))
	{
		*pbSendEvent = XTRUE;
	}
	else if (   (!MetaUtlTestInvalidUI64(&pContext->handShakePacket))
			 && (pContext->state == META_STATE_RUN))
	{
		/*
		  handshake was done and handshake Packet was established but handshake
		  time was not yet set.
		  Events may be relevant only when the state is run.
		  MS run is after MDI run and handshake is called during MS run.
		 */
		if (XI64GR(&pContext->handShakePacket,pPacketNumber))
		{
			pContext->lastPacketBeforeHandshake 	= *pPacketNumber;
			pContext->lastTimeBeforeHandshake 		= *pTime;

			META_PRINT_DEBUG_2("(Last packet before handshake updated, pkt=%s, time=%s",
				MetaUtlXi64ToHex(*pPacketNumber,hex64Buffer),
				MetaUtlXi64ToHex(*pTime,hex64Buffer1));
		}
		else
		{
			/* packet received that can be used for calculating handshake time */
			if (XI64Equal(&pContext->handShakePacket,pPacketNumber))
			{
				pContext->handShakeTime = *pTime;
				*pbAddFirstRecoredDescriptor = XTRUE;
			}
			else
			{
				metaStatus = MetaIndexGetInterpolation(
											pContext->lastPacketBeforeHandshake,
											*pPacketNumber,
											pContext->handShakePacket,
											pContext->lastTimeBeforeHandshake,
											*pTime,
											&pContext->handShakeTime) ;

				/*
				  A first recorded header event is sent even if this function was called from
				  raspNotifyAboutPayloadQueueEvent
				*/
				if (metaStatus == META_SUCCESS)
				{
					XI64Set(&firstRecordedEvent.packetNumber,	&Zero64);
					XI64Set(&firstRecordedEvent.eventTime,			&Zero64);
					firstRecordedEvent.eventDescriptor	= COMMON_FIRST_RECORDED_PACKET;
					firstRecordedEvent.event_type		= RASP_EVENT_TYPE;
					firstRecordedEvent.payloadLength	= 0;
					firstRecordedEvent.pcr32			= 0;
					firstRecordedEvent.pid				= META_INVALID_PID;
					firstRecordedEvent.pPacketPayload	= NULL;

					raspNotifyClientsAboutEvent(pContext, &firstRecordedEvent);

				}
				else
				{
					META_PRINT_FATAL_0("MetaIndexGetInterpolation failed");
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				*pbSendEvent = XTRUE;
				META_PRINT_WARN_4("Milestone : (con=0x%lx, xCon=0x%lx) handshake pkt=%s, time calculated=%s",
									pContext->masterConHandle,
									pContext->connectionHandle,
									MetaUtlXi64ToHex(pContext->handShakePacket,hex64Buffer),
									MetaUtlXi64ToHex(pContext->handShakeTime,hex64Buffer1));
			}
		}
	}
	else
	{
		/* do nothing - we are in the middle of live and recording is not running, event is discarded */
		META_PRINT_TRACE_0("Event disregarded since we are not in the middle of recording");
	}

	if (*pbSendEvent == XTRUE)
	{
		XI64Sub(pPacketNumber,	pPacketNumber,	&pContext->handShakePacket);
		XI64Sub(pTime, pTime, &pContext->handShakeTime);

		META_PRINT_TRACE_2("(After subtracting, pkt=%s, time=%s",
						MetaUtlXi64ToHex(*pPacketNumber,hex64Buffer),
						MetaUtlXi64ToHex(*pTime,hex64Buffer1));
	}

	return (metaStatus);
}


/******************************************************************************
 *
 * raspHeaderEventNotify -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *	   	connectionHandle 		   xConnection of the event if relevant - used for events that are relevant only to 1 xConn, i.e. last packet
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *		pPacketPayload		-> pointer to teh payload of the packet
 *		payloadLength			-> length of the payload
 *		isLastEvent			-> tells if it is the last event of the stream
 *		queueId				-> ID of the queue the event came from
 *
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspHeaderEventNotify	(XCONNECTION					connectionHandle,
									 RASP_HIGH_CONTEXT				raspHighConHandle,
									 const COMMON_RASP_EVENT	   *pRaspEvent,
									 const XUCHAR				   *pPacketPayload,
									 unsigned int					payloadLength,
									 XBOOL							isLastEvent)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("raspHeaderEventNotify");
#endif

	META_STATUS				 metaStatus;
	RASP_CONTEXT			*pContext;
	META_CONTEXT_OFF		 conOffset;

	META_PRINT_TRACE_2( "rasp con=0x%lx, xCon of generator=0x%lx ...", raspHighConHandle, connectionHandle);

	conOffset = 0;
	metaStatus = getNextRaspContext(raspHighConHandle, &conOffset, &pContext);
	while(metaStatus == META_SUCCESS)
	{
		raspHeaderEventNotifyByContext(connectionHandle, pContext, pRaspEvent, pPacketPayload, payloadLength, isLastEvent);

		conOffset++;
		metaStatus = getNextRaspContext(raspHighConHandle, &conOffset, &pContext);
	}
}

/******************************************************************************
 *
 * raspHeaderEventNotifyByContext -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *	   	connectionHandle 		   xConnection of the event if relevant - used for events that are relevant only to 1 xConn, i.e. last packet
 *		pContext			rasp descriptor
 *		pRaspEvent			-> event received from the RASP Low Level
 *		pPacketPayload		-> pointer to teh payload of the packet
 *		payloadLength			-> length of the payload
 *		isLastEvent			-> tells if it is the last event of the stream
 *		queueId				-> ID of the queue the event came from
 *
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void raspHeaderEventNotifyByContext (XCONNECTION					connectionHandle,
											RASP_CONTEXT			   *pContext,
									  		const COMMON_RASP_EVENT	   *pRaspEvent,
									  		const XUCHAR			   *pPacketPayload,
									  		unsigned int				payloadLength,
									  		XBOOL						isLastEvent)
{
	META_DEBUG_DEFINE_FUNC("raspHeaderEventNotifyByContext");

	META_RASP_EVENT 				metaRaspEvent;
	XBOOL							bIsFirstRecordedPkt;
	META_STATUS						metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64						hex64Buffer1;
	META_HEX64						hex64Buffer2;
	META_HEX64						hex64Buffer3;
	META_HEX64						hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	metaStatus = META_SUCCESS;

	META_PRINT_TRACE_4( "rasp con=0x%lx, xCon receiver= 0x%lx, xCon generator=0x%lx, mdi con = 0x%lx.",
						  pContext->raspHighConHandle,
						  pContext->connectionHandle,
						  connectionHandle,
						  pContext->masterConHandle);

	META_PRINT_TRACE_4( "Header Queue Event: event_descriptor=0x%lx, pid=0x%lx, pkt=%s, timer=0x%lx (ticks)",
						pRaspEvent->event_descriptor,
						pRaspEvent->pid,
						MetaUtlXi64ToHex(pRaspEvent->packet_number, hex64Buffer1),
						pRaspEvent->timer);

	/*	In case we received from rasp an invalid event packet and timer is zero - it is an error.
		Need to check if we need to notify to MS (in case of rasp sharing) */
	if (	(MetaUtlTestInvalidUI64(&pRaspEvent->packet_number))
		&&	(pRaspEvent->timer == 0))
	{
		META_PRINT_ERROR_4("rasp con=0x%lx, xCon = 0x%lx, mdi con = 0x%lx: "
							"Received an invalid event packet and timer is zero, isLastEvent=%s",
							pContext->raspHighConHandle,
							pContext->connectionHandle,
							pContext->masterConHandle,
							(isLastEvent == XTRUE)? "XTRUE" : "XFALSE");
		metaStatus = META_FAILURE;
		META_GO_IMMEDIATE();
	}
	metaStatus = commonRaspEventValidation(
							pContext,
							connectionHandle,
							isLastEvent,
							XTRUE,
							pRaspEvent->packet_number,
							pRaspEvent->timer,
							&bIsFirstRecordedPkt);
	META_GO(metaStatus == META_SUCCESS);

	if (	(	XI64GR(&(pContext->lastTpPayloadEventPacket), &(pContext->lastTpHeaderEventPacket))
			&&	!XI64GE(&(pContext->lastTpPayloadEventTime), &(pContext->lastTpHeaderEventTime)))
		||
			(	XI64GR(&(pContext->lastTpHeaderEventPacket), &(pContext->lastTpPayloadEventPacket))
			&&	!XI64GE(&(pContext->lastTpHeaderEventTime), &(pContext->lastTpPayloadEventTime)))
			)
	{
		META_PRINT_WARN_6("rasp con=0x%lx, xCon receiver= 0x%lx, the header and payload queues aren’t synchronized, if it occurs too often the indexing will be faulty "
							"pContext->lastTpPayloadEventPacket=%s, &(pContext->lastTpHeaderEventPacket=%s"
							" pContext->lastTpPayloadEventTime=%s, (pContext->lastTpHeaderEventTime=%s",
						  pContext->raspHighConHandle,
						  pContext->connectionHandle,
						  MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket, hex64Buffer4),
						  MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket, hex64Buffer1),
						  MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime, hex64Buffer2),
						  MetaUtlXi64ToHex(pContext->lastTpHeaderEventTime, hex64Buffer3));
		metaStatus = META_FAILURE;
		META_GO_IMMEDIATE();
	}

	if (isLastEvent == XFALSE)
	{
		/*
			Build event
		*/

		metaRaspEvent.packetNumber		= pRaspEvent->packet_number;
		metaRaspEvent.eventTime			= pContext->lastTpHeaderEventTime;
		metaRaspEvent.eventDescriptor	= pRaspEvent->event_descriptor;
		metaRaspEvent.pid				= pRaspEvent->pid;
		metaRaspEvent.pcr32				= pRaspEvent->PCR;
		metaRaspEvent.pPacketPayload 	= pPacketPayload;
		metaRaspEvent.payloadLength		= payloadLength;
		metaRaspEvent.event_type 		= pRaspEvent->event_type;


		if (pContext->bReorderingNeeded == XTRUE)
		{
			/* Send it to reordering queue. */
			raspOrderHeaderQueueEvent( pContext,
							&metaRaspEvent);

			/*
				Notification functions are currently not called from here.
				For future support of notification of rasp events BEFORE reording,
				the notification functions will be called from here.
				Current support is only for notification of rasp events AFTER
				reordering, and calls to the notification functions will occur after
				the event leaves the reordering queue.
			*/
		}
		else
		{
			/* only one queue is used, no need to reorder, call notification functions */
			raspNotifyAboutEvent(pContext,&metaRaspEvent);
		}
	}

	if ((bIsFirstRecordedPkt == XTRUE) && (pContext->state == META_STATE_RUN))
	{
		META_PRINT_WARN_1("Milestone : con=0x%lx calling MetaSupRecordIsRunning...",
						  pContext->masterConHandle);

		pContext->bRecordingIsRunning = XTRUE;

		/* Notify meta_sup that record is running */
		MetaSupRecordIsRunning(pContext->masterConHandle);
	}

META_EXIT_POINT:

	if (	(isLastEvent == XTRUE)
		&&	(connectionHandle == pContext->connectionHandle))
	{
		/*	Release all events from the reordering queue

			Sending a time of Invalid will ensure that everything is
			released from the queue since the times of everything will
			be much smaller than the invalid.
		*/
		raspReleaseOrderedEventsByTime(pContext, Invalid64);

		commonRaspEventLastPacketValidation(connectionHandle,
											pContext,
											&pContext->lastTpHeaderEventPacket,
											&pContext->lastTpHeaderEventTime);
	}

	return;
}




/******************************************************************************
 *
 * raspPayloadQueueEventNotify -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *	   	connectionHandle 		   xConnection of the event if relevant - used for events that are relevant only to 1 xConn, i.e. last packet
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *		pPacketPayload		-> pointer to teh payload of the packet
 *		payloadLength			-> length of the payload
 *		isLastEvent			-> tells if it is the last event of the stream
 *		queueId				-> ID of the queue the event came from
 *
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspPayloadQueueEventNotify (XCONNECTION					connectionHandle,
										 RASP_HIGH_CONTEXT					raspHighConHandle,
										 const RASP_PAYLOAD_QUEUE_EVENT    *pRaspPayloadQueueEvent,
										 XBOOL								isLastEvent)

{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("raspPayloadQueueEventNotify");
#endif

		META_STATUS 			 metaStatus;
		RASP_CONTEXT			*pContext;
		META_CONTEXT_OFF		 conOffset;

		META_PRINT_TRACE_2( "rasp con=0x%lx, xcon generator=0x%lx ...", raspHighConHandle, connectionHandle);

		conOffset = 0;
		metaStatus = getNextRaspContext(raspHighConHandle, &conOffset, &pContext);
		while(metaStatus == META_SUCCESS)
		{
			raspPayloadQueueEventNotifyByContext(connectionHandle, pContext, pRaspPayloadQueueEvent, isLastEvent);

			conOffset++;
			metaStatus = getNextRaspContext(raspHighConHandle, &conOffset, &pContext);
		}
}

/******************************************************************************
 *
 * raspPayloadQueueEventNotifyByContext -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
  *		connectionHandle		    xConnection of the event if relevant - used for events that are relevant only to 1 xConn, i.e. last packet
 *		pContext				rasp descriptor
 *		pRaspEvent			-> event received from the RASP Low Level
 *		pPacketPayload		-> pointer to teh payload of the packet
 *		payloadLength			-> length of the payload
 *		isLastEvent			-> tells if it is the last event of the stream
 *		queueId				-> ID of the queue the event came from
 *
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspPayloadQueueEventNotifyByContext (XCONNECTION					connectionHandle,
												  RASP_CONTEXT						*pContext,
												  const RASP_PAYLOAD_QUEUE_EVENT	*pRaspPayloadQueueEvent,
												  XBOOL 							 isLastEvent)

{
	META_DEBUG_DEFINE_FUNC("raspPayloadQueueEventNotifyByContext");

	META_RASP_PAYLOAD_QUEUE_EVENT	metaRaspPayloadQueueEvent;
	XBOOL							bIsFirstRecordedPkt;
	META_STATUS						metaStatus;
	META_PACKET_NUM					lastPacket;
	META_TIME						lastTime;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer1;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
#endif

	metaStatus = META_SUCCESS;

	META_PRINT_TRACE_3( "rasp con=0x%lx, xCon = 0x%lx, mdi con = 0x%lx.",
				  pContext->raspHighConHandle,
				  pContext->connectionHandle,
				  pContext->masterConHandle);

	META_PRINT_TRACE_6( "Payload Queue Event: pesEventDescriptor=0x%lx, esEventDescriptor=0x%lx, pid=0x%lx, pkt=%s, pts=%s, timer=0x%lx (ticks)",
					pRaspPayloadQueueEvent->pesEventDescriptor,
					pRaspPayloadQueueEvent->esEventDescriptor,
				  	pRaspPayloadQueueEvent->pid,
					MetaUtlXi64ToHex(pRaspPayloadQueueEvent->packet_number, hex64Buffer1),
					MetaUtlXi64ToHex(pRaspPayloadQueueEvent->pts, hex64Buffer2),
					pRaspPayloadQueueEvent->timer);

	/*	In case we received from rasp an invalid event packet and timer is zero - it is an error.
		Need to check if we need to notify to MS (in case of rasp sharing) */
	if (	(MetaUtlTestInvalidUI64(&pRaspPayloadQueueEvent->packet_number))
		&&	(pRaspPayloadQueueEvent->timer == 0))
	{
		META_PRINT_ERROR_4("rasp con=0x%lx, xCon = 0x%lx, mdi con = 0x%lx: "
			                "Received an invalid event packet and timer is zero, isLastEvent=%s",
			                pContext->raspHighConHandle,
			                pContext->connectionHandle,
			                pContext->masterConHandle,
			                (isLastEvent == XTRUE)? "XTRUE" : "XFALSE");
		metaStatus = META_FAILURE;
		META_GO_IMMEDIATE();
	}

	metaStatus = commonRaspEventValidation(pContext,
							connectionHandle,
							isLastEvent,
							XFALSE,
							pRaspPayloadQueueEvent->packet_number,
							pRaspPayloadQueueEvent->timer,
							&bIsFirstRecordedPkt);
	META_GO(metaStatus == META_SUCCESS);

	if (	(	XI64GR(&(pContext->lastTpPayloadEventPacket), &(pContext->lastTpHeaderEventPacket))
			&&	!XI64GE(&(pContext->lastTpPayloadEventTime), &(pContext->lastTpHeaderEventTime)))
		||
			(	XI64GR(&(pContext->lastTpHeaderEventPacket), &(pContext->lastTpPayloadEventPacket))
			&&	!XI64GE(&(pContext->lastTpHeaderEventTime), &(pContext->lastTpPayloadEventTime)))
			)
	{
		META_PRINT_WARN_6("rasp con=0x%lx, xCon receiver= 0x%lx, the header and payload queues aren’t synchronized, if it occurs too often the indexing will be faulty "
							"pContext->lastTpPayloadEventPacket=%s, &(pContext->lastTpHeaderEventPacket=%s"
							" pContext->lastTpPayloadEventTime=%s, (pContext->lastTpHeaderEventTime=%s",
						  pContext->raspHighConHandle,
						  pContext->connectionHandle,
						  MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket, hex64Buffer4),
						  MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket, hex64Buffer1),
						  MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime, hex64Buffer2),
						  MetaUtlXi64ToHex(pContext->lastTpHeaderEventTime, hex64Buffer3));
		metaStatus = META_FAILURE;
		META_GO_IMMEDIATE();
	}

	if (isLastEvent == XFALSE)
	{
		/*
			Build event
		*/
		metaRaspPayloadQueueEvent.packetNumber			= pRaspPayloadQueueEvent->packet_number;
		metaRaspPayloadQueueEvent.eventTime				= pContext->lastTpPayloadEventTime;
		metaRaspPayloadQueueEvent.pesEventDescriptor	= pRaspPayloadQueueEvent->pesEventDescriptor;
		metaRaspPayloadQueueEvent.esEventDescriptor		= pRaspPayloadQueueEvent->esEventDescriptor;
		metaRaspPayloadQueueEvent.pid					= pRaspPayloadQueueEvent->pid;
		/*	pts is only valid in case RASP_PAYLOAD_PES_EVENT_PTS bit is set
		in the pesEventDescriptor field	*/
		if(!(pRaspPayloadQueueEvent->pesEventDescriptor & RASP_PAYLOAD_PES_EVENT_PTS))
		{
			MetaUtlSetInvalidUI64(&metaRaspPayloadQueueEvent.pts);
		}
		else
		{
			metaRaspPayloadQueueEvent.pts 				= pRaspPayloadQueueEvent->pts;
		}
		metaRaspPayloadQueueEvent.picType 				= pRaspPayloadQueueEvent->picType;


		if (pContext->bReorderingNeeded == XTRUE)
		{
			/* Send it to reordering queue. */
			raspOrderPayloadQueueEvent( pContext,
							&metaRaspPayloadQueueEvent);
			/*
				Notification functions are currently not called from here.
				For future support of notification of rasp events BEFORE reording,
				the notification functions will be called from here.
				Current support is only for notification of rasp events AFTER
				reordering, and calls to the notification functions will occur after
				the event leaves the reordering queue.
			*/
		}
		else
		{
			/* only one queue is used, no need to reorder, call notification functions */
			raspNotifyAboutPayloadQueueEvent(pContext,&metaRaspPayloadQueueEvent);
		}
	}

	if ((bIsFirstRecordedPkt == XTRUE) && (pContext->state == META_STATE_RUN))
	{
		META_PRINT_WARN_1("Milestone : con=0x%lx calling MetaSupRecordIsRunning...",
						  pContext->masterConHandle);

		pContext->bRecordingIsRunning = XTRUE;

		/* Notify meta_sup that record is running */
		MetaSupRecordIsRunning(pContext->masterConHandle);
	}

META_EXIT_POINT:

	if (	(isLastEvent == XTRUE)
		&&	(connectionHandle == pContext->connectionHandle))
	{
		/*	Release all events from the reordering queue

			Sending a time of Invalid will ensure that everything is
			released from the queue since the times of everything will
			be much smaller than the invalid.
		*/
		raspReleaseOrderedEventsByTime(pContext, Invalid64);

		MetaUtlSetInvalidUI64(&lastPacket);
		MetaUtlSetInvalidUI64(&lastTime);

		if (metaStatus == META_SUCCESS)
		{
			XI64Set(&lastPacket, &pContext->lastTpPayloadEventPacket);
			XI64Set(&lastTime, &pContext->lastTpPayloadEventTime);
		}

		commonRaspEventLastPacketValidation(connectionHandle,
											pContext,
											&lastPacket,
											&lastTime);

	}

	return;
}
/******************************************************************************
 *
 * resetRaspEventFieldsInContext -clear the context fields that releve to the rasp
 *
 * INPUTS
 *		pContext				rasp descriptor
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void resetRaspEventFieldsInContext(RASP_CONTEXT				*pContext)
{
	int i;

	pContext->pcrPid = META_INVALID_PID;
	pContext->pcrEvents = 0u;
	pContext->pcrLast = 0u;
	pContext->ticksAtPcrLast = 0u;
	MetaUtlSetInvalidUI64(&pContext->pcrSinceFirst);
	MetaUtlSetInvalidUI64(&pContext->ticksSinceFirstPcr);
	pContext->pcrDeviationMin = 0;
	pContext->pcrDeviationMax = 0;
	pContext->firstUsedEntryInTpHeaderQueue 		= 0;
	pContext->firstUsedEntryInTpPayloadQueue		= 0;
	pContext->firstAvailableEntryInTpHeaderQueue	= 0;
	pContext->firstAvailableEntryInTpPayloadQueue	= 0;
	pContext->bReorderingNeeded 					= XFALSE;
	MetaUtlSetInvalidUI64(&pContext->lastTpHeaderEventPacket);
	MetaUtlSetInvalidUI64(&pContext->lastTpPayloadEventPacket);
	MetaUtlSetInvalidUI64(&pContext->lastPacketBeforeHandshake);
	MetaUtlSetInvalidUI64(&pContext->lastTpHeaderEventTime);
	MetaUtlSetInvalidUI64(&pContext->lastTpPayloadEventTime);
	MetaUtlSetInvalidUI64(&pContext->tpHeaderAccumulatedTime);
	MetaUtlSetInvalidUI64(&pContext->tpPayloadAccumulatedTime);
	MetaUtlSetInvalidUI64(&pContext->lastTimeBeforeHandshake);
	pContext->tpHeaderTicksAtAccumulated			= 0;
	pContext->tpPayloadTicksAtAccumulated			= 0;
	pContext->maxIntervalPackets					= 0;
	pContext->maxIntervalTicks						= 0;
	pContext->lastTpHeaderTicks 					= 0;
	pContext->lastTpPayloadTicks					= 0;

	for (i=0; i<MAX_EVENTS_IN_REORDERING_QUEUE; i++)
	{
		MetaUtlSetInvalidUI64(&pContext->tpHeaderReorderingQueue[i].eventTime);
		MetaUtlSetInvalidUI64(&pContext->tpHeaderReorderingQueue[i].packetNumber);
		MetaUtlSetInvalidUI64(&pContext->tpPayloadReorderingQueue[i].eventTime);
		MetaUtlSetInvalidUI64(&pContext->tpPayloadReorderingQueue[i].packetNumber);
	}
}

/******************************************************************************
 *
 * raspOrderHeaderQueueEvent -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspOrderHeaderQueueEvent	(RASP_CONTEXT			   *pContext,
							 	META_RASP_EVENT	   			*pMetaRaspEvent)
{
	META_DEBUG_DEFINE_FUNC("raspOrderHeaderQueueEvent");

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_TRACE_1( "rasp con=%u ...",
				  pContext->raspHighConHandle);

	/*
		First put event into this queue.
		First check if queue is full, and if so, discard the event

		The queue is full if the FirstUsedEntry==FirstAvailableEntry and
		the FirstUsedEntry is really used (not invalid).
	*/
	if (	(pContext->firstUsedEntryInTpHeaderQueue == pContext->firstAvailableEntryInTpHeaderQueue)
		 &&	(!(MetaUtlTestInvalidUI64(&(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue].packetNumber))))
		)
	{
		/* Queue was full, discard event! */
		META_PRINT_WARN_5( "(con=0x%lx, xCon=0x%lx), Header Queue is full "
					"Discarding current event : time = %s, pkt = %s, desc=0x%lx).",
					  pContext->masterConHandle,
					  pContext->connectionHandle,
					  MetaUtlXi64ToHex(pMetaRaspEvent->eventTime,hex64Buffer),
					  MetaUtlXi64ToHex(pMetaRaspEvent->packetNumber,hex64Buffer2),
					  pMetaRaspEvent->eventDescriptor);
		return;
	}


	META_PRINT_TRACE_4( "Ordering event (con=0x%lx, xCon=0x%lx), current event : Header queue,  time = %s, pkt = %s ).",
				  pContext->masterConHandle,
				  pContext->connectionHandle,
				  MetaUtlXi64ToHex(pMetaRaspEvent->eventTime,hex64Buffer),
				  MetaUtlXi64ToHex(pMetaRaspEvent->packetNumber,hex64Buffer2));


	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].packetNumber	= pMetaRaspEvent->packetNumber;
	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].eventTime		= pMetaRaspEvent->eventTime;
	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].eventDescriptor	= pMetaRaspEvent->eventDescriptor;
	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].pid				= pMetaRaspEvent->pid;
	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].pcr32			= pMetaRaspEvent->pcr32;
	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].pPacketPayload 	= pMetaRaspEvent->pPacketPayload;
	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].payloadLength	= pMetaRaspEvent->payloadLength;
	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].event_type 		= pMetaRaspEvent->event_type;

	/* increment First Available Entry, wrapping around if necessary */
	pContext->firstAvailableEntryInTpHeaderQueue = (pContext->firstAvailableEntryInTpHeaderQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;


	/*
		Next release events that can be released
	*/
	raspReleaseOrderedEventsByHeaderEvent(pContext,
									pMetaRaspEvent->eventTime,
									pMetaRaspEvent->packetNumber);

}


/******************************************************************************
 *
 * raspOrderPayloadQueueEvent	 -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspOrderPayloadQueueEvent	(RASP_CONTEXT			   		*pContext,
							 			 META_RASP_PAYLOAD_QUEUE_EVENT	*pMetaRaspPayloadQueueEvent)
{
	META_DEBUG_DEFINE_FUNC("raspOrderPayloadQueueEvent");

#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_TRACE_1( "rasp con=%u ...",
				  pContext->raspHighConHandle);

	/*
		First put event into this queue.
		First check if queue is full, and if so, discard the event

		The queue is full if the FirstUsedEntry==FirstAvailableEntry and
		the FirstUsedEntry is really used (not invalid).
	*/
	if (	(pContext->firstUsedEntryInTpPayloadQueue == pContext->firstAvailableEntryInTpPayloadQueue)
		 &&	(!(MetaUtlTestInvalidUI64(&(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue].packetNumber))))
		)
	{
		/* Queue was full, discard event! */
		META_PRINT_WARN_6( "(con=0x%lx, xCon=0x%lx), Payload Queue is full "
					"Discarding current event : time = %s, pkt = %s pes desc=0x%lx es desc = 0x%lx).",
					  pContext->masterConHandle,
					  pContext->connectionHandle,
					  MetaUtlXi64ToHex(pMetaRaspPayloadQueueEvent->eventTime,hex64Buffer),
					  MetaUtlXi64ToHex(pMetaRaspPayloadQueueEvent->packetNumber,hex64Buffer2),
					  pMetaRaspPayloadQueueEvent->pesEventDescriptor,
					  pMetaRaspPayloadQueueEvent->esEventDescriptor);
		return;
	}


	META_PRINT_TRACE_4( "Ordering event (con=0x%lx, xCon=0x%lx), current event : Payload queue,  time = %s, pkt = %s ).",
				  pContext->masterConHandle,
				  pContext->connectionHandle,
				  MetaUtlXi64ToHex(pMetaRaspPayloadQueueEvent->eventTime,hex64Buffer),
				  MetaUtlXi64ToHex(pMetaRaspPayloadQueueEvent->packetNumber,hex64Buffer2));


	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].packetNumber			= pMetaRaspPayloadQueueEvent->packetNumber;
	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].eventTime				= pMetaRaspPayloadQueueEvent->eventTime;
	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].pesEventDescriptor	= pMetaRaspPayloadQueueEvent->pesEventDescriptor;
	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].esEventDescriptor		= pMetaRaspPayloadQueueEvent->esEventDescriptor;
	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].pid					= pMetaRaspPayloadQueueEvent->pid;
	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].pts					= pMetaRaspPayloadQueueEvent->pts;
	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].picType 				= pMetaRaspPayloadQueueEvent->picType;

	/* increment First Available Entry, wrapping around if necessary */
	pContext->firstAvailableEntryInTpPayloadQueue = (pContext->firstAvailableEntryInTpPayloadQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;


	/*
		Next release events that can be released
	*/
	raspReleaseOrderedEventsByPayloadEvent(pContext,
									pMetaRaspPayloadQueueEvent->eventTime,
									pMetaRaspPayloadQueueEvent->packetNumber);

}

/******************************************************************************
 *
 * raspReleaseOrderedEventsByHeaderEvent -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspReleaseOrderedEventsByHeaderEvent	(
								RASP_CONTEXT			   *pContext,
								META_TIME					eventTime,
								META_PACKET_NUM				eventPkt
								)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("raspReleaseOrderedEventsByHeaderEvent");
#endif

	META_RASP_EVENT			   			*pHeaderQueueFirstUsedEntry;
	META_RASP_PAYLOAD_QUEUE_EVENT		*pPayloadQueueFirstUsedEntry;
	META_TIME					eventTimeMinus100Milli;
	XI64						oneHundred64;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
#endif

	/*
		First go through both queues and release events that may be released in order.

		The following events should be released:
		In header (current) queue
		-	If there is event in payload queue with packet greater than currentEventPkt,
			so release everything in header queue (only the currentEvent should be
			in the header queue, since all other events will have been released when
			the last event of the payload queue arrived)
		-	Any event whose time is more that 100 ms less than the time of
			the current event.
		In payload (other) queue, any event whose packet is less than the packet of the current event

		The events must be released in pkt order, and if events from both queues are
		on the same packet, the one from the Header queue must be released first.
	*/

	XI64SetLong(&oneHundred64, 0, 100U);
	if (XI64GR(&eventTime, &oneHundred64))
	{
		XI64Sub(&eventTimeMinus100Milli, &eventTime, &oneHundred64);
	}
	else
	{
		XI64SetLong(&eventTimeMinus100Milli, 0, 0U);
	}

	/*
		Each pass in this loop will release ONE event from one of the queues until
		there are no more events to be released

		While (there still is at least one event to be released)
			Either in this queue an event with time less than eventTimeMinus100Milli
			Or in the other queue - an event with packet less than eventPkt
	*/
	pHeaderQueueFirstUsedEntry = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
	pPayloadQueueFirstUsedEntry = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);


	META_PRINT_TRACE_4( "Header queue time = %s, pkt = %s; Payload queue time = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->eventTime,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->eventTime,hex64Buffer3),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));


	META_PRINT_TRACE_3( "eventTimeMinus100Milli = %s, this eventTime=%s, eventPkt=%s",
		MetaUtlXi64ToHex(eventTimeMinus100Milli, hex64Buffer),
			MetaUtlXi64ToHex(eventTime,hex64Buffer2),
			MetaUtlXi64ToHex(eventPkt,hex64Buffer3));


	while( 		XI64GR(&eventTimeMinus100Milli, &(pHeaderQueueFirstUsedEntry->eventTime))
			||	(	(!MetaUtlTestInvalidUI64(&(pPayloadQueueFirstUsedEntry->packetNumber)))
				 &&	(XI64GE(&eventPkt, &(pPayloadQueueFirstUsedEntry->packetNumber)))
				 )
		 )
	{
		/*
			Release a single event in the proper order
			This function will update firstUsedEntryInTp[Header/Payload]Queue
		*/
		commonRaspReleaseOrderedEvent(pContext);

		/* update pointers for next round of while loop */
		pHeaderQueueFirstUsedEntry = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
		pPayloadQueueFirstUsedEntry = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);

		META_PRINT_TRACE_4( "Header queue time = %s, pkt = %s; Payload queue time = %s, pkt = %s ).",
				MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->eventTime,hex64Buffer),
				MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
				MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->eventTime,hex64Buffer3),
				MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));
	}

	/*
		At this point, all the events from the payload queue with packet less than currentEventPacket were
		released, and all events in header queue with time less than (currentEventTime - 100 milli).
		Still, if the header event that just arrived has a packet number less than the packet number of an entry
		in the payload queue, so this header event must be released.
		Example:
			Header			Payload
							100
							120
			110
		When 110 arrives in the header queue, based on the while above, it will release 100 from the payload
		queue.  But really 110 itself can be released since the Payload queue has an event with packet greater
		than it, 120.
		So here release the 110.

		Note that by the time we get here, the 100 will already have been released by the "while" loop above,
		so the first event in Payload queue (if it exists) will be the one that is greater than 110.
	*/
	if(		(!MetaUtlTestInvalidUI64( &(pPayloadQueueFirstUsedEntry->packetNumber)))
		&&	(XI64GR(&(pPayloadQueueFirstUsedEntry->packetNumber), &(pHeaderQueueFirstUsedEntry->packetNumber)))
	   )
	{
		/* release the firstUsedEntry in header queue */
		raspNotifyAboutEvent(pContext, pHeaderQueueFirstUsedEntry);
		/* Invalidate the entry in the queue so it can be reused */
		MetaUtlSetInvalidUI64(&(pHeaderQueueFirstUsedEntry->eventTime));
		MetaUtlSetInvalidUI64(&(pHeaderQueueFirstUsedEntry->packetNumber));

		/* increment First Used Entry, wrapping around if necessary */
		pContext->firstUsedEntryInTpHeaderQueue = (pContext->firstUsedEntryInTpHeaderQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;
		pHeaderQueueFirstUsedEntry = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
	}

	META_PRINT_TRACE_4( "No More Events to release from queue: Header queue time = %s, pkt = %s; Payload queue time = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->eventTime,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->eventTime,hex64Buffer3),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));

}


/******************************************************************************
 *
 * raspReleaseOrderedEventsByPayloadEvent -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspReleaseOrderedEventsByPayloadEvent	(
								RASP_CONTEXT			   *pContext,
								META_TIME					eventTime,
								META_PACKET_NUM				eventPkt
								)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("raspReleaseOrderedEventsByPayloadEvent");
#endif

	META_RASP_EVENT			   			*pHeaderQueueFirstUsedEntry;
	META_RASP_PAYLOAD_QUEUE_EVENT		*pPayloadQueueFirstUsedEntry;
	META_TIME					eventTimeMinus100Milli;
	XI64						oneHundred64;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
#endif

	/*
		First go through both queues and release events that may be released in order.

		The following events should be released:
		In payload (current) queue
		-	If there is event in header queue with packet greater than currentEventPkt,
			so release everything in payload queue (only the currentEvent should be
			in the payload queue, since all other events will have been released when
			the last event of the header queue arrived)
		-	Any event whose time is more that 100 ms less than the time of
			the current event.
		In header (other) queue, any event whose packet is less than the packet of the current event

		The events must be released in pkt order, and if events from both queues are
		on the same packet, the one from the Header queue must be released first.
	*/

	XI64SetLong(&oneHundred64, 0, 100U);
	if (XI64GR(&eventTime, &oneHundred64))
	{
		XI64Sub(&eventTimeMinus100Milli, &eventTime, &oneHundred64);
	}
	else
	{
		XI64SetLong(&eventTimeMinus100Milli, 0, 0U);
	}

	/*
		Each pass in this loop will release ONE event from one of the queues until
		there are no more events to be released

		While (there still is at least one event to be released)
			Either in this queue an event with time less than eventTimeMinus100Milli
			Or in the other queue - an event with packet less than eventPkt
	*/
	pHeaderQueueFirstUsedEntry = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
	pPayloadQueueFirstUsedEntry = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);


	META_PRINT_TRACE_4( "Header queue time = %s, pkt = %s; Payload queue time = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->eventTime,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->eventTime,hex64Buffer3),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));


	META_PRINT_TRACE_3("eventTimeMinus100Milli = %s, this eventTime=%s, eventPkt=%s",
		MetaUtlXi64ToHex(eventTimeMinus100Milli, hex64Buffer),
			MetaUtlXi64ToHex(eventTime,hex64Buffer2),
			MetaUtlXi64ToHex(eventPkt,hex64Buffer3));


	while( 		XI64GR(&eventTimeMinus100Milli, &(pPayloadQueueFirstUsedEntry->eventTime))
			||	(	(!MetaUtlTestInvalidUI64(&(pHeaderQueueFirstUsedEntry->packetNumber)))
				 &&	(XI64GE(&eventPkt, &(pHeaderQueueFirstUsedEntry->packetNumber)))
				 )
		 )
	{
		/*
			Release a single event in the proper order
			This function will update firstUsedEntryInTp[Header/Payload]Queue
		*/
		commonRaspReleaseOrderedEvent(pContext);

		/* update pointers for next round of while loop */
		pHeaderQueueFirstUsedEntry = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
		pPayloadQueueFirstUsedEntry = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);

		META_PRINT_TRACE_4( "Header queue time = %s, pkt = %s; Payload queue time = %s, pkt = %s ).",
				MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->eventTime,hex64Buffer),
				MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
				MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->eventTime,hex64Buffer3),
				MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));
	}

	/*
		At this point, all the events from the header queue with packet less than currentEventPacket were
		released, and all events in payload queue with time less than (currentEventTime - 100 milli).
		Still, if the payload event that just arrived has a packet number less than the packet number of an entry
		in the header queue, so this payload event must be released.
		Example:
			Payload			Header
							100
							120
			110
		When 110 arrives in the payload queue, based on the while above, it will release 100 from the header
		queue.  But really 110 itself can be released since the header queue has an event with packet greater
		than it, 120.
		So here release the 110.

		Note that by the time we get here, the 100 will already have been released by the "while" loop above,
		so the first event in header queue (if it exists) will be the one that is greater than 110.
	*/
	if( 	(!MetaUtlTestInvalidUI64( &(pHeaderQueueFirstUsedEntry->packetNumber)))
		&&	(XI64GR(&(pHeaderQueueFirstUsedEntry->packetNumber), &(pPayloadQueueFirstUsedEntry->packetNumber)))
	   )
	{
		/* release the firstUsedEntry in payload queue */
		raspNotifyAboutPayloadQueueEvent(pContext, pPayloadQueueFirstUsedEntry);
		/* Invalidate the entry in the queue so it can be reused */
		MetaUtlSetInvalidUI64(&(pPayloadQueueFirstUsedEntry->eventTime));
		MetaUtlSetInvalidUI64(&(pPayloadQueueFirstUsedEntry->packetNumber));

		/* increment First Used Entry, wrapping around if necessary */
		pContext->firstUsedEntryInTpPayloadQueue = (pContext->firstUsedEntryInTpPayloadQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;
		pPayloadQueueFirstUsedEntry = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);
	}

	META_PRINT_TRACE_4( "No More Events to release from queue: Header queue time = %s, pkt = %s; Payload queue time = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->eventTime,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->eventTime,hex64Buffer3),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));

}

/******************************************************************************
 *
 * raspReleaseOrderedEventsByPayloadEvent -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void commonRaspReleaseOrderedEvent(
								RASP_CONTEXT			   *pContext
								)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("commonRaspReleaseOrderedEvent");
#endif

	META_RASP_EVENT			   			*pMetaRaspEventToRelease;
	META_RASP_PAYLOAD_QUEUE_EVENT		*pMetaRaspPayloadQueueEventToRelease;
	META_RASP_EVENT			   			*pHeaderQueueFirstUsedEntry;
	META_RASP_PAYLOAD_QUEUE_EVENT		*pPayloadQueueFirstUsedEntry;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
#endif
	XBOOL						bEventToReleaseIsHeaderEvent;
	XBOOL						bEventToReleaseIsPayloadEvent;

	pMetaRaspEventToRelease = NULL;
	pMetaRaspPayloadQueueEventToRelease = NULL;

	bEventToReleaseIsHeaderEvent	= XFALSE;
	bEventToReleaseIsPayloadEvent	= XFALSE;

	pHeaderQueueFirstUsedEntry = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
	pPayloadQueueFirstUsedEntry = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);

	META_PRINT_TRACE_4( "More Events to release from queue: Header queue time = %s, pkt = %s; Payload queue time = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->eventTime,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->eventTime,hex64Buffer3),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));

	if (XI64GR(	&(pHeaderQueueFirstUsedEntry->packetNumber),
				&(pPayloadQueueFirstUsedEntry->packetNumber)))
	{
		/* release rasp event from OTHER queue*/
		bEventToReleaseIsPayloadEvent = XTRUE;
	}
	else if (XI64GR(&(pPayloadQueueFirstUsedEntry->packetNumber),
					&(pHeaderQueueFirstUsedEntry->packetNumber)))
	{
		/* release rasp event from THIS queue*/
		bEventToReleaseIsHeaderEvent = XTRUE;
	}
	else
	{
		/*
			events in both queues have the same packet number, so
			release both events. 1st realese the event from the header queue first
			and then the event in the payload queue. Even if the time of the event in
			payload queue is smaller than the time in the header queue
			we want the PTS (payload queue) to arrive ATRER the RAI.
		*/
		bEventToReleaseIsHeaderEvent = XTRUE;
		bEventToReleaseIsPayloadEvent = XTRUE;
	}

	/* Release the event */
	if (bEventToReleaseIsHeaderEvent == XTRUE)
	{
		pMetaRaspEventToRelease = pHeaderQueueFirstUsedEntry;
		/* increment First Used Entry, wrapping around if necessary */
		pContext->firstUsedEntryInTpHeaderQueue = (pContext->firstUsedEntryInTpHeaderQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;

		raspNotifyAboutEvent(pContext, pMetaRaspEventToRelease);
		/* Invalidate the entry in the queue so it can be reused */
		MetaUtlSetInvalidUI64(&(pMetaRaspEventToRelease->eventTime));
		MetaUtlSetInvalidUI64(&(pMetaRaspEventToRelease->packetNumber));
	}

	if (bEventToReleaseIsPayloadEvent == XTRUE)
	{
		pMetaRaspPayloadQueueEventToRelease = pPayloadQueueFirstUsedEntry;
		/* increment First Used Entry, wrapping around if necessary */
		pContext->firstUsedEntryInTpPayloadQueue = (pContext->firstUsedEntryInTpPayloadQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;

		raspNotifyAboutPayloadQueueEvent(pContext, pMetaRaspPayloadQueueEventToRelease);
		/* Invalidate the entry in the queue so it can be reused */
		MetaUtlSetInvalidUI64(&(pMetaRaspPayloadQueueEventToRelease->eventTime));
		MetaUtlSetInvalidUI64(&(pMetaRaspPayloadQueueEventToRelease->packetNumber));
	}
}

/******************************************************************************
 *
 * raspReleaseOrderedEventsByTime -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspReleaseOrderedEventsByTime	(
								RASP_CONTEXT			   *pContext,
								META_TIME					eventTime
							 	)
{
	/*META_DEBUG_DEFINE_FUNC("raspReleaseOrderedEventsByTime");*/

	META_RASP_EVENT			   		*pMetaRaspEventToRelease;
	META_RASP_PAYLOAD_QUEUE_EVENT	*pMetaRaspPayloadQueueEventToRelease;
	META_RASP_EVENT					*pEventIteratorHeaderQueue;
	META_RASP_PAYLOAD_QUEUE_EVENT	*pEventIteratorPayloadQueue;
	META_TIME						eventTimeMinus100Milli;
	XI64							oneHundred64;
	XBOOL							bEventToReleaseIsHeaderEvent;


	/*
		First go through both queues and release events that may be released in order.

		The following events should be released from both queues:
		Any event whose time is more than 100 ms less than the time of
		the current event.

		The events must be released in pkt order, and if events from both queues are
		on the same packet, the one from the Header queue must be released first.
	*/

	pEventIteratorHeaderQueue = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
	pEventIteratorPayloadQueue = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);

	XI64SetLong(&oneHundred64, 0, 100U);
	if (XI64GR(&eventTime, &oneHundred64))
	{
		XI64Sub(&eventTimeMinus100Milli, &eventTime, &oneHundred64);
	}
	else
	{
		XI64SetLong(&eventTimeMinus100Milli, 0, 0U);
	}
	/*
		Each pass in this loop will release one event from the queue until
		there are no more events to be released

		While (there still is at least one event to be released)
			In either queue, an event with time less than eventTimeMinus100Milli
	*/

	while( 		XI64GR(&eventTimeMinus100Milli, &(pEventIteratorHeaderQueue->eventTime))
			||	XI64GR(&eventTimeMinus100Milli, &(pEventIteratorPayloadQueue->eventTime))
		 )
	{
		if (XI64GR(	&(pEventIteratorHeaderQueue->packetNumber),
					&(pEventIteratorPayloadQueue->packetNumber)))
		{
			/* release rasp event from PAYLOAD queue*/
			pMetaRaspPayloadQueueEventToRelease = pEventIteratorPayloadQueue;

			/* increment First Used Entry, wrapping around if necessary */
			pContext->firstUsedEntryInTpPayloadQueue = (pContext->firstUsedEntryInTpPayloadQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;

			/* update iterator */
			pEventIteratorPayloadQueue = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);

			bEventToReleaseIsHeaderEvent = XFALSE;
		}
		else
		{
			/*
				Packet number in Payload queue is greater than packet number in
				Header queue, or they are equal.  Either way, release rasp event from
				HEADER queue.
			*/
			pMetaRaspEventToRelease = pEventIteratorHeaderQueue;

			/* increment First Used Entry, wrapping around if necessary */
			pContext->firstUsedEntryInTpHeaderQueue = (pContext->firstUsedEntryInTpHeaderQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;

			/* update iterator */
			pEventIteratorHeaderQueue = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);

			bEventToReleaseIsHeaderEvent = XTRUE;
		}

		/* Release the event */
		if (bEventToReleaseIsHeaderEvent == XTRUE)
		{
			raspNotifyAboutEvent(pContext, pMetaRaspEventToRelease);
			/* Invalidate the entry in the queue so it can be reused */
			MetaUtlSetInvalidUI64(&(pMetaRaspEventToRelease->eventTime));
			MetaUtlSetInvalidUI64(&(pMetaRaspEventToRelease->packetNumber));
		}
		else
		{
			raspNotifyAboutPayloadQueueEvent(pContext, pMetaRaspPayloadQueueEventToRelease);
			/* Invalidate the entry in the queue so it can be reused */
			MetaUtlSetInvalidUI64(&(pMetaRaspPayloadQueueEventToRelease->eventTime));
			MetaUtlSetInvalidUI64(&(pMetaRaspPayloadQueueEventToRelease->packetNumber));
		}

	}
}


/******************************************************************************
 *
 * raspNotifyAboutEvent -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		pContext				rasp descriptor
 *		pEventToNotifyAbout	-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspNotifyAboutEvent	(RASP_CONTEXT	  *pContext,
									 META_RASP_EVENT  *pEventToNotifyAbout)
{
	META_DEBUG_DEFINE_FUNC("raspNotifyAboutEvent");

	META_STATUS			metaStatus;
	XBOOL				bSendEvent;
	XBOOL				bAddFirstRecoredDescriptor;

	metaStatus = commonRaspEventHandshakeHandling(pContext,
												  &pEventToNotifyAbout->packetNumber,
  												  &pEventToNotifyAbout->eventTime,
												  &bSendEvent,
												  &bAddFirstRecoredDescriptor);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1("commonRaspEventHandshakeHandling failed on con=0x%lx",
					  pContext->masterConHandle);
	}
	else if (bSendEvent == XFALSE)
	{
		META_PRINT_TRACE_1("commonRaspEventHandshakeHandling returned that event should not be notified to the modules on con=0x%lx!",
					  pContext->masterConHandle);
	}
	else /*event should be sent */
	{
		if (bAddFirstRecoredDescriptor == XTRUE)
		{
		 	pEventToNotifyAbout->eventDescriptor |= COMMON_FIRST_RECORDED_PACKET;
		}

		raspNotifyClientsAboutEvent(pContext, pEventToNotifyAbout);
	}
}

/******************************************************************************
 *
 * raspNotifyClientsAboutEvent -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		pContext	rasp connection for the recording
 *		pEventToNotifyAbout			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspNotifyClientsAboutEvent	(RASP_CONTEXT	   *pContext,
										 META_RASP_EVENT   *pEventToNotifyAbout)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("raspNotifyClientsAboutEvent");
#endif

	int 						suppressIndexGen;
	META_FN_RASP_EVENT_NOT	   *pfnNotifyFunction;
#ifdef META_FULL_MODULE_DEBUG
		META_HEX64					hex64Buffer;
		META_HEX64					hex64Buffer2;
#endif


	META_PRINT_TRACE_3( "Notifying about event on con=0x%lx: time = %s, pkt = %s; ",
			pContext->masterConHandle,
			MetaUtlXi64ToHex(pEventToNotifyAbout->eventTime,hex64Buffer),
			MetaUtlXi64ToHex(pEventToNotifyAbout->packetNumber,hex64Buffer2));

	suppressIndexGen				= 0;
	for (pfnNotifyFunction = &aEventNotifyFuncs[0];
		 pfnNotifyFunction < &aEventNotifyFuncs[numEventNotifyFuncs];
		 pfnNotifyFunction++)
	{
		suppressIndexGen += (**pfnNotifyFunction) (pContext->masterConHandle, pEventToNotifyAbout);
	}

	/*
	  Unless one of the Event Notification Functions told us not to, handle
	  Index Generation.
	 */
	if (!suppressIndexGen)
	{
		MetaIndexRaspEvent(	pContext->masterConHandle,
							pEventToNotifyAbout->eventTime,
							pEventToNotifyAbout->packetNumber,
							Invalid64);
	}
}

/******************************************************************************
 *
 * raspNotifyAboutPayloadQueueEvent	 -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
 *		pContext	rasp connection for the recording
 *		pEventToNotifyAbout			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspNotifyAboutPayloadQueueEvent	(RASP_CONTEXT					 *pContext,
												 META_RASP_PAYLOAD_QUEUE_EVENT	 *pEventToNotifyAbout)

{
	META_DEBUG_DEFINE_FUNC("raspNotifyAboutPayloadQueueEvent");

	META_STATUS			metaStatus;
	XBOOL				bSendEvent;
	XBOOL				bAddFirstRecoredDescriptor;

	metaStatus = commonRaspEventHandshakeHandling(pContext,
												  &pEventToNotifyAbout->packetNumber,
  												  &pEventToNotifyAbout->eventTime,
												  &bSendEvent,
												  &bAddFirstRecoredDescriptor);

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1("commonRaspEventHandshakeHandling failed on con=0x%lx",
					  pContext->masterConHandle);
	}
	else if (bSendEvent == XFALSE)
	{
		META_PRINT_TRACE_1("commonRaspEventHandshakeHandling returned that event should not be notified to the modules on con=0x%lx!",
					  pContext->masterConHandle);
	}
	else /*event should be sent */
	{
		if (bAddFirstRecoredDescriptor == XTRUE)
		{
		 	pEventToNotifyAbout->pesEventDescriptor |= COMMON_FIRST_RECORDED_PACKET;
		}

		raspNotifyClientsAboutPayloadQueueEvent(pContext, pEventToNotifyAbout);
	}
}

/******************************************************************************
 *
 * raspNotifyClientsAboutPayloadQueueEvent  -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 *
 *
 * INPUTS
 *		pContext		rasp connection for the recording
 *		pEventToNotifyAbout			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspNotifyClientsAboutPayloadQueueEvent	(RASP_CONTEXT					 *pContext,
												 	 META_RASP_PAYLOAD_QUEUE_EVENT	 *pEventToNotifyAbout)

{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("raspNotifyClientsAboutPayloadQueueEvent");
#endif


	META_FN_RASP_PAYLOAD_QUEUE_EVENT_NOT	   *pfnNotifyFunction;
	int							suppressIndexGen;

#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_TRACE_2( "Notifying about event: time = %s, pkt = %s; ",
				MetaUtlXi64ToHex(pEventToNotifyAbout->eventTime,hex64Buffer),
				MetaUtlXi64ToHex(pEventToNotifyAbout->packetNumber,hex64Buffer2));

	suppressIndexGen				= 0;
	for (pfnNotifyFunction = &aPayloadQueueEventNotifyFuncs[0];
		 pfnNotifyFunction < &aPayloadQueueEventNotifyFuncs[numPayloadQueueEventNotifyFuncs];
		 pfnNotifyFunction++)
	{
		suppressIndexGen += (**pfnNotifyFunction) (pContext->masterConHandle, pEventToNotifyAbout);
	}

	/*
	  Unless one of the Event Notification Functions told us not to, handle
	  Index Generation.
	 */
	if (!suppressIndexGen)
	{
		MetaIndexRaspEvent(	pContext->masterConHandle,
							pEventToNotifyAbout->eventTime,
							pEventToNotifyAbout->packetNumber,
							pEventToNotifyAbout->pts);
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
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the event
 *		status				the status of the event
 *		message				a message to be printed
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspOtherNotify	(XCONNECTION			connectionHandle,
							 RASP_HIGH_CONTEXT		raspHighConHandle,
							 RHI_NOTIFY_ID			notifyId,
							 RHI_STATUS				raspStatus,
							 const char			   *message,
							 void					*extraInfo)
{
	META_DEBUG_DEFINE_FUNC("raspOtherNotify");

	META_STATUS					metaStatus;
	XI64						zero;

	metaStatus = META_SUCCESS;
	XI64SetLong(&zero, 0, 0);

	META_PRINT_TRACE_3( "xcon=0x%lx rasp con=0x%lx, notifyID = %u ...",
						connectionHandle,
						raspHighConHandle,
						notifyId);
	if (raspStatus == RHI_SUCCESS)
	{
		if (message != NULL)
		{
			META_PRINT_DEBUG_1  ("RHI: message: %s", message);
		}
	}
	else
	{
		META_PRINT_ERROR_1  ("RHI: message: %s", message);
	}

	switch (notifyId)
	{
	case RHI_OPEN_ID:
		handleOpenNotify(connectionHandle, raspHighConHandle, notifyId, raspStatus);
		break;
	case RHI_PREPARE_ID:
		handlePrepareNotify(connectionHandle, raspHighConHandle, notifyId, raspStatus, extraInfo);
		break;
	case RHI_RUN_ID:
		handleRunNotify(connectionHandle, raspHighConHandle, notifyId, raspStatus);
		break;
	case RHI_STOP_ID:
		handleStopNotify(connectionHandle, raspHighConHandle, notifyId, raspStatus);
		break;
	case RHI_FREE_ID:
		handleFreeNotify(connectionHandle, raspHighConHandle, notifyId, raspStatus, extraInfo);
		break;
	case RHI_CLOSE_ID:
		handleCloseNotify(connectionHandle, raspHighConHandle, notifyId, raspStatus);
		break;
	case RHI_ERROR:
		raspHandleError(raspHighConHandle, META_STATE_RUNNING, raspStatus);
		break;
#ifdef META_RASP_SHARING
	case RHI_GET_LOCK_EXISTING_RASP_ID:
		handleExistingConNotify(connectionHandle, raspHighConHandle, notifyId, raspStatus);
		break;
#endif
	default:
		metaStatus = META_FAIL_INVALID_RASP_NOTIFY;
		break;
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_3( "(%lu, %u): status %u!",
					  raspHighConHandle,
					  notifyId,
					  metaStatus);
	}
}


/******************************************************************************
 *
 * raspDebugNotify -- RASP High debug notification function
 *
 * This function is called, by the RASP High Level component in order to print
 * a debug message
 *
 * INPUTS
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the debug level
 *		message				a message to be printed
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void raspDebugNotify	(RASP_HIGH_CONTEXT		raspHighConHandle,
							 RHI_DEBUG_ID			notifyId,
							 const char			   *message)
{
	META_DEBUG_DEFINE_FUNC("raspDebugNotify");

	switch (notifyId)
	{
	case RHI_WHAT_MSG:
		/* This is only used for the version string, so map to WARN*/
		META_PRINT_WARN_1  ("RHI: %s", message);
		break;
	case RHI_FATAL_MSG:
		META_PRINT_FATAL_1  ("RHI: %s", message);
		break;
	case RHI_ERROR_MSG:
		META_PRINT_ERROR_1  ("RHI: %s", message);
		break;
	case RHI_WARN_MSG:
		META_PRINT_WARN_1  ("RHI: %s", message);
		break;
	case RHI_DEBUG_MSG:
		META_PRINT_DEBUG_1  ("RHI: %s", message);
		break;
	case RHI_DEBUG_ALL_MSG:
		META_PRINT_TRACE_1  ("RHI: %s", message);
		break;
	default:
		META_PRINT_FATAL_2( "(rasp con=%lu): wrong notifyId %u!",
					  raspHighConHandle,
					  notifyId);
		break;
	}
}

/******************************************************************************
 *
 * handleOpenNotify -- RASP High open notification function
 *
 * INPUTS
 *		connectionHandle		xcon for the recording
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the event
 *		status				the status of the event
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void handleOpenNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus)
{
	META_DEBUG_DEFINE_FUNC("handleOpenNotify");

	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;

	META_PRINT_DEBUG_2( "rasp con=%lu, rasp status %d ...",
				  raspHighConHandle,
				  raspStatus);

	metaStatus = getContextByConRasp(connectionHandle, raspHighConHandle, &pContext);

	if (metaStatus == META_SUCCESS)
	{
		if (raspStatus == RHI_SUCCESS)
		{
			pContext->state = META_STATE_OPEN;
			/* if metadata context exist */
			if (pContext->masterConHandle != META_NULL_HANDLE)
			{
				metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
												 META_STATE_OPEN,
												 META_SUCCESS,
												 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
												 Zero64,
											 	 Zero64);
			}
		}
		else
		{
			metaStatus = raspHandleErrorByContext(pContext, META_STATE_OPEN, raspStatus);
			pContext->errorState = OPEN_FAILED;
			/* if metadata context exist */
			if (pContext->masterConHandle != META_NULL_HANDLE)
			{
				metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
												 META_STATE_OPEN,
												 META_FAIL_RASP_HIGH_LEVEL,
												 META_ERROR_CONTEXT_FAILURE,
												 Zero64,
											 	 Zero64);
			}
		}
	}
	else
	{
		/*
			Since we didn't get the context, we don't have a context with which
			to notify meta_sup.  This will cause meta_sup to wait infinitely for
			a callback from meta_rsp and will cause the system to be stuck.
		*/
		META_PRINT_FATAL_0( "failed call to getContextByRaspHigh"
			" This will cause it to be stuck!");
	}
}

#ifdef META_RASP_SHARING
/******************************************************************************
 *
 * handleExistingConNotify -- RASP High existing context notification function
 *
 *
 * INPUTS
 *		connectionHandle	xcon for the recording
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the event
 *		status				the status of the event
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void handleExistingConNotify(XCONNECTION 		connectionHandle,
									RASP_HIGH_CONTEXT 	raspHighConHandle,
								 	RHI_NOTIFY_ID	  	notifyId,
								 	RHI_STATUS		  	raspStatus)
{
	META_DEBUG_DEFINE_FUNC("handleExistingConNotify");

	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;
	int							osStatus;

	META_PRINT_DEBUG_3( "xcon =0x%lx, rasp con=%u, rasp status %d ...",
				  connectionHandle,
				  raspHighConHandle,
				  raspStatus);

	/* in Fusion, xcon is unique, the raspConHandle in the descriptor should be NULL */
	metaStatus = getContextByConRasp(connectionHandle, RASP_NULL_HANDLE, &pContext);

	if (metaStatus == META_SUCCESS)
	{
		if (raspStatus == RHI_SUCCESS)
		{
			existingRaspCon = raspHighConHandle;
		}
		else
		{
			pContext->errorState = OPEN_FAILED;
		}
	}
	else
	{
		META_PRINT_FATAL_1( "failed call to getContextByConRasp with xcon 0x%lx", connectionHandle);
	}

	if ((osStatus = NDS_OS_ReleaseSemaphore(rspSem)) != NDS_OS_STATUS_OK)
	{
		META_PRINT_FATAL_1("NDS_OS_ReleaseSemaphore returned status %d!", osStatus);
	}
}
#endif

/******************************************************************************
 *
 * handlePrepareNotify -- RASP High prepare notification function
 *
 * INPUTS
 *		connectionHandle		xcon for the recording
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the event
 *		status				the status of the event
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void handlePrepareNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus,
								 void					*extraInfo)
{
	META_DEBUG_DEFINE_FUNC("handlePrepareNotify");

	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	RASP_CONTEXT			   *pContext;

	META_PRINT_DEBUG_2( "rasp con=%lu, rasp status %d ...",
				  raspHighConHandle,
				  raspStatus);

	metaStatus = getContextByConRasp(connectionHandle, raspHighConHandle, &pContext);

	if (metaStatus == META_SUCCESS)
	{
		if (raspStatus == RHI_SUCCESS)
		{
			/*
			  Now Attach to the Recording. This ensures that it will remain active
			  (with the files open) until we've Detached from it.
			 */
			if ((metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
			{
				pContext->errorState = PREPARE_FAILED;
				metaStatus = handleFree(pContext);
				if (metaStatus != META_SUCCESS)
				{
					metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
													 META_STATE_PREPARE,
													 META_FAIL_RASP_HIGH_LEVEL,
													 META_ERROR_CONTEXT_FAILURE,
													 Zero64,
											 		 Zero64);
				}
				return;
			}

			metaStatus = MetaRecordAttach(pContext->masterConHandle);

			if ((tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
			{
				/* We cannot call MetaRecordDetach if MetaUtlReleaseContextSem has failed */
				pContext->errorState = PREPARE_FAILED;
				metaStatus = handleFree(pContext);
				if (metaStatus != META_SUCCESS)
				{
					metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
													 META_STATE_PREPARE,
													 META_FAIL_RASP_HIGH_LEVEL,
													 META_ERROR_CONTEXT_FAILURE,
													 Zero64,
											 		 Zero64);
				}
				return;
			}
			if (metaStatus == META_SUCCESS)
			{
				pContext->state = META_STATE_PREPARE;

				if (extraInfo != NULL)
				{
					/* update the context as to whether reordering queue is needed */
					pContext->bReorderingNeeded = ((RASP_ADDITIONAL_INFO_FOR_CALLBACK *)extraInfo)->bIsReorderingNeeded;

					metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
													 META_STATE_PREPARE,
													 META_SUCCESS,
													 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
													 Zero64,
												 	 Zero64);
				}
				else
				{

					metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
													 META_STATE_PREPARE,
													 META_FAIL_RASP_HIGH_LEVEL,
													 META_ERROR_CONTEXT_FAILURE,
													 Zero64,
											 		 Zero64);
				}
			}
		}
		else
		{
			pContext->errorState = PREPARE_FAILED;
			/*
				We don't care about the return status but don't want to
				get warning about return status ignored
			*/
			metaStatus = raspHandleErrorByContext(pContext, META_STATE_PREPARE, raspStatus);
			metaStatus = handleFree(pContext);
			if (metaStatus != META_SUCCESS)
			{
				metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
												 META_STATE_PREPARE,
												 META_FAIL_RASP_HIGH_LEVEL,
												 META_ERROR_CONTEXT_FAILURE,
												 Invalid64,
											 	 Invalid64);
			}
		}
	}
	else
	{
		/*
			Since we didn't get the context, we don't have a context with which
			to notify meta_sup.  This will cause meta_sup to wait infinitely for
			a callback from meta_rsp and will cause the system to be stuck.
		*/
		META_PRINT_FATAL_0( "failed call to getContextByRaspHigh"
			" This will cause it to be stuck!");
	}
}

/******************************************************************************
 *
 * handleRunNotify -- RASP High run notification function
 *
 * INPUTS
 *		connectionHandle		xcon for the recording
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the event
 *		status				the status of the event
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void handleRunNotify	(XCONNECTION			connectionHandle,
							 RASP_HIGH_CONTEXT		raspHighConHandle,
							 RHI_NOTIFY_ID			notifyId,
							 RHI_STATUS				raspStatus)
{
	META_DEBUG_DEFINE_FUNC("handleRunNotify");

	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;
	META_PACKET_NUM				largestEventPkt;
	META_TIME					largestEventTime;

	META_PRINT_DEBUG_2( "rasp con=%lu, rasp status %d ...",
				  raspHighConHandle,
				  raspStatus);

	metaStatus = getContextByConRasp(connectionHandle, raspHighConHandle, &pContext);
	if (metaStatus == META_SUCCESS)
	{
		if (raspStatus == RHI_SUCCESS)
		{
			getLargestPacketTimeFromBeginRecord(pContext, XTRUE, &largestEventPkt, &largestEventTime);
			pContext->state = META_STATE_RUN;
			metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
											 META_STATE_RUN,
											 META_SUCCESS,
											 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
											 largestEventPkt,
											 largestEventTime);
		}
		else
		{
			metaStatus = raspHandleErrorByContext(pContext, META_STATE_RUN, raspStatus);
			metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
											 META_STATE_RUN,
											 META_FAIL_RASP_HIGH_LEVEL,
											 META_ERROR_CONTEXT_FAILURE,
											 Invalid64,
											 Invalid64);
		}
	}
	else
	{
		/*
			Since we didn't get the context, we don't have a context with which
			to notify meta_sup.  This will cause meta_sup to wait infinitely for
			a callback from meta_rsp and will cause the system to be stuck.
		*/
		META_PRINT_FATAL_0( "failed call to getContextByRaspHigh"
			" This will cause it to be stuck!");
	}
}

/******************************************************************************
 *
 * handleStopNotify -- RASP High stop notification function
 *
 * INPUTS
 *		connectionHandle		xcon for the recording
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the event
 *		status				the status of the event
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void handleStopNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus)
{
	META_DEBUG_DEFINE_FUNC("handleStopNotify");

	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;

	META_PRINT_DEBUG_2( "rasp con=%lu, rasp status %d ...",
				  raspHighConHandle,
				  raspStatus);

	metaStatus = getContextByConRasp(connectionHandle, raspHighConHandle, &pContext);

	if (metaStatus == META_SUCCESS)
	{
        /*We are changing the state even if there is error in order to proceed closing*/
        pContext->state = META_STATE_STOP;
		if (raspStatus == RHI_SUCCESS)
		{
			metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
											 META_STATE_STOP,
											 META_SUCCESS,
											 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
											 Invalid64,
											 Invalid64);
		}
		else
		{
			metaStatus = raspHandleErrorByContext(pContext, META_STATE_STOP, raspStatus);
			metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
											 META_STATE_STOP,
											 META_FAIL_RASP_HIGH_LEVEL,
											 META_ERROR_CONTEXT_FAILURE,
											 Invalid64,
											 Invalid64);
		}
	}
	else
	{
		/*
			Since we didn't get the context, we don't have a context with which
			to notify meta_sup.  This will cause meta_sup to wait infinitely for
			a callback from meta_rsp and will cause the system to be stuck.
		*/
		META_PRINT_FATAL_0( "failed call to getContextByRaspHigh"
			" This will cause it to be stuck!");
	}
}

/******************************************************************************
 *
 * handleFreeNotify -- RASP High free notification function
 *
 * INPUTS
 *		connectionHandle		xcon for the recording
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the event
 *		status				the status of the event
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void handleFreeNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus,
								 void					*extraInfo)
{
	META_DEBUG_DEFINE_FUNC("handleFreeNotify");

	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;
	RASP_CONTEXT				*pContextIterator;
	META_CONTEXT_OFF		 	conIteratorOffset;

	META_PRINT_DEBUG_2( "rasp con=%lu, rasp status %d ...",
				  raspHighConHandle,
				  raspStatus);

	if ((metaStatus = getContextByConRasp(connectionHandle, raspHighConHandle, &pContext)) == META_SUCCESS)
	{
		/* if this function is called as a result to the call to freeRecordNotify */
		if (pContext->errorState == ERROR_INVALID)
		{
			/*
			  Detach from the Context.
			 */
			metaStatus = MetaRecordDetach(pContext->masterConHandle, META_ACTION_TYPE_RECORD);
            /*We are changing the state even if there is error in order to proceed closing*/
            pContext->state = META_STATE_FREE;
			if (raspStatus == RHI_SUCCESS)
			{
				metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
												 META_STATE_FREE,
												 META_SUCCESS,
												 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
												 Invalid64,
												 Invalid64);
			}
			else
			{
				metaStatus = raspHandleErrorByContext(pContext, META_STATE_FREE, raspStatus);
				metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
												 META_STATE_FREE,
												 META_FAIL_RASP_HIGH_LEVEL,
												 META_ERROR_CONTEXT_FAILURE,
												 Invalid64,
											 	 Invalid64);
			}

			/* the rasp low was really close */
			if (	(extraInfo != NULL)
				&&	(*(XBOOL*)(extraInfo) == XTRUE))
			{
				/* In order to support a shared connection that received initial values at open from shared connection,
				     but the rasp was closed so the initial values need to be reset. (MSCQ1071310) */
				conIteratorOffset = 0;
				metaStatus = getNextRaspContext(raspHighConHandle, &conIteratorOffset, &pContextIterator);
				while(metaStatus == META_SUCCESS)
				{
					META_PRINT_DEBUG_2( "calling resetRaspEventFieldsInContext hMc=0x%lx, master=0x%lx",
										pContextIterator->connectionHandle,
										pContextIterator->masterConHandle);

					resetRaspEventFieldsInContext(pContextIterator);

					conIteratorOffset++;
					metaStatus = getNextRaspContext(raspHighConHandle, &conIteratorOffset, &pContextIterator);
				}
			}
		}
		/*
		  If this function is called because RaspPrepare was called from
		  prepareRecordNotify has failed
		*/
		else if (pContext->errorState == PREPARE_FAILED)
		{
			/*
				CQ 386201 - [DMS70] Prepare activity never finishes due to unknown
							RASP failure
				The first time the code arrives here is if there is a problem in
				PREPARE so meta_rsp calls raspFree.  Here it reports back a
				prepare error to meta_sup, which then calls FREE as part of
				kipul.  We will arrive here again, adn if errorState is still PREPARE_FAILED,
				it will once again report to meta_sup about prepare failing, and
				meta_sup will call FREE as part of kipul.  This will be an endless loop.

				Thus errorState must be reset at this point to ERROR_INVALID to
				prevent this infinite loop.
			*/
			pContext->errorState = ERROR_INVALID;
			metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
											 META_STATE_PREPARE,
											 META_FAIL_RASP_HIGH_LEVEL,
											 META_ERROR_CONTEXT_FAILURE,
											 Invalid64,
											 Invalid64);
		}
	}
	else
	{
		/*
			Since we didn't get the context, we don't have a context with which
			to notify meta_sup.  This will cause meta_sup to wait infinitely for
			a callback from meta_rsp and will cause the system to be stuck.
		*/
		META_PRINT_FATAL_0( "failed call to getContextByRaspHigh"
			" This will cause it to be stuck!");
	}
}

/******************************************************************************
 *
 * handleCloseNotify -- RASP High close notification function
 *
 * INPUTS
 *		connectionHandle		xcon for the recording
 *		raspHighConHandle	rasp connection for the recording
 *		notifyId			identifies the event
 *		status				the status of the event
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void handleCloseNotify	(XCONNECTION			connectionHandle,
								 RASP_HIGH_CONTEXT		raspHighConHandle,
								 RHI_NOTIFY_ID			notifyId,
								 RHI_STATUS				raspStatus)
{
	META_DEBUG_DEFINE_FUNC("handleCloseNotify");

	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;

	META_PRINT_DEBUG_2( "rasp con=%lu, rasp status %d ...",
					  raspHighConHandle,
					  raspStatus);

	if ((metaStatus = getContextByConRasp(connectionHandle, raspHighConHandle, &pContext)) == META_SUCCESS)
	{

		if (pContext->notifyState != CLOSE_NOTIFIED)
		{
			if (raspStatus == RHI_SUCCESS)
			{
				metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
												 META_STATE_CLOSE,
												 META_SUCCESS,
												 META_ERROR_CONTEXT_FAILURE, /* this value is not used */
												 Invalid64,
											 	 Invalid64);
			}
			else
			{
				metaStatus = raspHandleErrorByContext(pContext, META_STATE_CLOSE, raspStatus);
				metaStatus = MetaSupRecordNotify(pContext->masterConHandle,
												 META_STATE_CLOSE,
												 META_FAIL_RASP_HIGH_LEVEL,
												 META_ERROR_CONTEXT_FAILURE,
												 Invalid64,
											 	 Invalid64);
			}

		}
		else
		{
			META_PRINT_FATAL_2( "rasp con=%lu, notifyState = %d !",
					  raspHighConHandle,
					  pContext->notifyState);
		}
		/*
		  Finally, invalidate the Descriptor to make it available for re-use.
		*/
		pContext->masterConHandle	= META_NULL_HANDLE;
		pContext->lastErrorReason	= META_ERROR_REASON_NO_ERROR;
		pContext->raspHighConHandle = RASP_NULL_HANDLE;
		pContext->state				= META_STATE_INVALID;
		pContext->errorState		= ERROR_INVALID;
		pContext->notifyState		= NOTIFY_INVALID;
		/* the isUse must be the last in order avoid freeing while allocatin of the same slot */
		pContext->inUse				= XFALSE;
	}
	else
	{
		/*
			Since we didn't get the context, we don't have a context with which
			to notify meta_sup.  This will cause meta_sup to wait infinitely for
			a callback from meta_rsp and will cause the system to be stuck.
		*/
		META_PRINT_FATAL_0( "failed call to getContextByRaspHigh"
			" This will cause it to be stuck!");
	}
}

/******************************************************************************
 *
 * handleFree -- RASP High complete free actions
 *
 * INPUTS
 *		pContext	context of record
 *
 * OUTPUTS
 *		returns			META_SUCCESS if OK, failure status if not
 *
 ******************************************************************************/

static META_STATUS handleFree	(RASP_CONTEXT	       	   *pContext)
{
	META_DEBUG_DEFINE_FUNC("handleFree");

	XSTATUS					raspStatus;

#ifdef PCR_EVENT_TEST
		if (pContext->pcrPid != META_INVALID_PID)
		{
			raspStatus = RaspRemovePidFilter(	pContext->connectionHandle,
												pContext->raspHighConHandle,
												pContext->pcrPid,
												COMMON_PCR_FLAG,
												RASP_EVENT_TYPE);
			if (raspStatus != XSTATUS_OK)
			{
				META_PRINT_FATAL_1( "RaspRemovePidFilter for PCR PID returned status = %u!",
							  raspStatus);

				return(META_FAILURE);
			}
		}
#endif

		if ((raspStatus = RaspFree(pContext->connectionHandle, pContext->raspHighConHandle)) != XSTATUS_OK)
		{
			META_PRINT_FATAL_1( "RaspFree returned status %u.",
						  raspStatus);

			return(META_FAILURE);
		}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * validateEvent -- validate a RASP Low Level Event
 *
 * This function is called, by raspHeaderEventNotify above, to check the validity of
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
									 const META_PACKET_NUM	   		*pCurrentEventPacket,
									  const XULONG					*pCurrentEventTicks,
									 const META_PACKET_NUM			*pLastEventPacket,
									 const XULONG					*pLastTicks)
{
	META_DEBUG_DEFINE_FUNC("validateEvent");

	META_STATUS					metaStatus;
	META_PACKET_NUM             packetSinceLast;
	XULONG                      tickSinceLast;
	META_TIME					tickSinceLast64;
	XLONG						tempHigh;
	META_PACKET_NUM             maxIntervalPackets64;
	META_PACKET_NUM				maxPacketsBetweenEvents64;
	XI64                        outOfOrderThreshold64;
	long						empty;
	MASTER_CONTEXT_INFO 		masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
#endif
	META_PACKET_NUM             raspEvPacketNum;

	XULONG						outOfOrderThreshold;
	outOfOrderThreshold = 0x80000000;

	XI64SetLong(&outOfOrderThreshold64, 0, outOfOrderThreshold);

	metaStatus = META_SUCCESS;

	/*
	  Compare the Event's packet number with that of the previous Event.
	  Save the interval if it's the biggest yet, and return error if too big.
	  If the packets are out of order, return error.
	 */
	raspEvPacketNum = *pCurrentEventPacket;
	XI64Sub(&packetSinceLast,&raspEvPacketNum, pLastEventPacket);

	/*
	 In case of out of order packet number, aborting.
    */

	if (XI64GR(&packetSinceLast, &outOfOrderThreshold64))
	{


		/* if there is no streaming for current connection, don't print, in order to keep the log silence
		i.e. events that recieved at raspStop (RHL) between sendRemainingRaspEvent and DEMUX_RASP_GET_TIMER_AND_TP_NUMBER */
		if (pContext->state == META_STATE_RUN)
		{
			META_PRINT_WARN_3( "valEvent(c=0x%lx) out of order packet: current %s, last %s",
						  	pContext->masterConHandle,
						  	MetaUtlXi64ToHex(*pCurrentEventPacket,hex64Buffer),
							MetaUtlXi64ToHex(*pLastEventPacket,hex64Buffer2));
		}

		return(META_FAILURE);
	}

	tickSinceLast = *pCurrentEventTicks - *pLastTicks;
	/*
	  In case of out of order ticks, aborting.
    */
	if (	(tickSinceLast > outOfOrderThreshold)
		&&	(pContext->state == META_STATE_RUN))
	{
		META_PRINT_WARN_3(	"valEvent(c=0x%lx) out of order time(ticks): current 0x%08lx last 0x%08lx"
							"igonring this error due to WP1386, legitimate only at signal loss",
							pContext->masterConHandle,
							*pCurrentEventTicks,
							*pLastTicks);
	}

	metaStatus = MetaUtlGetMasterContextInfo(pContext->masterConHandle,XTRUE,&masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		if (pContext->state == META_STATE_RUN)
		{
			META_PRINT_WARN_3	("MetaUtlGetMasterContextInfo failed (status= %d %s), context 0x%lx",
								metaStatus,
								MetaUtlStatusToString(metaStatus),
								pContext->masterConHandle);
		}
		return(metaStatus);
	}

	/* if broadcast download or live, don't validate the event */
	if (!META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		return (META_SUCCESS);
	}

	XI64SetLong(&maxIntervalPackets64, 0, pContext->maxIntervalPackets);

	/*if (packetSinceLast > pContext->maxIntervalPackets)*/
	if(XI64GR(&packetSinceLast, &maxIntervalPackets64))
	{
		XI64GetLong(&packetSinceLast, &empty, &pContext->maxIntervalPackets);
		/*pContext->maxIntervalPackets = packetSinceLast;*/
	}

	XI64SetLong(&maxPacketsBetweenEvents64, 0, maxPacketsBetweenEvents);

	/*if ((packetSinceLast == 0) || (packetSinceLast > maxPacketsBetweenEvents))*/
	if (	(	(XI64Equal0(&packetSinceLast))
			||	(XI64GR(&packetSinceLast, &maxPacketsBetweenEvents64)))
		&&	(pContext->state == META_STATE_RUN))
	{
		META_PRINT_WARN_4( "valEvent(c=0x%lx): Pkt %s, lastEventPkt %s, packetSinceLast %s",
			pContext->masterConHandle,
			MetaUtlXi64ToHex(*pCurrentEventPacket,hex64Buffer),
			MetaUtlXi64ToHex(*pLastEventPacket,hex64Buffer2),
			MetaUtlXi64ToHex(packetSinceLast,hex64Buffer3));
	}

	/*
	  Compare the Event's timer with that of the previous Event.
	  Save the interval if it's the biggest yet, and return error if too big.
	 */

	if (tickSinceLast > pContext->maxIntervalTicks)
	{
		pContext->maxIntervalTicks = tickSinceLast;
	}
	if (tickSinceLast > maxTicksBetweenEvents)
	{
		XI64SetLong(&tickSinceLast64, 0, tickSinceLast);
		XI64Mul(&tickSinceLast64, &tickSinceLast64, &msecPerSecond64);
		XI64Div(&tickSinceLast64, &tickSinceLast64, &raspTicksPerSecond64);
		XI64GetLong(&tickSinceLast64, &tempHigh, &tickSinceLast);
		if (pContext->state == META_STATE_RUN)
		{
			/*
				We have passed the threshold and thus think it is a
				rasp bug that we are getting such a large event.  Discard
				it so it won't prevent us from saving future valid events.
			*/
			if (tickSinceLast > MAX_VALID_TIME_BETWEEN_EVENTS)
			{
				META_PRINT_WARN_3(  "valEvent(c=0x%lx) very large time = %lu ms is greater than "
									"allowed threshold = %u ms: discarding",
									pContext->masterConHandle,
									tickSinceLast,
									MAX_VALID_TIME_BETWEEN_EVENTS);
				return(META_FAILURE);
			}
			else
			{
				META_PRINT_WARN_4( "valEvent(c=0x%lx): Tim 0x%08lx = 0x%08lx + %lu ms!",
								pContext->masterConHandle,
								*pCurrentEventTicks,
								*pLastTicks,
								tickSinceLast);
			}
		}
	}

	XI64SetLong(&maxPacketsBetweenEvents64, 0, MAX_VALID_PACKETS_BETWEEN_EVENTS);
	if (	(XI64GR(&packetSinceLast, &maxPacketsBetweenEvents64))
		&&	(pContext->state == META_STATE_RUN))
	{
		/*
			We have passed the threshold and thus think it is a
			rasp bug that we are getting such a large event.  Discard
			it so it won't prevent us from saving future valid events.
		*/
		META_PRINT_WARN_3( "valEvent(c=0x%lx) very large pkt = %s ms is greater than "
						"allowed threshold = %s : discarding",
						pContext->masterConHandle,
						MetaUtlXi64ToHex(packetSinceLast,hex64Buffer),
						MetaUtlXi64ToHex(maxPacketsBetweenEvents64,hex64Buffer2));
		return(META_FAILURE);
	}

	return(metaStatus);
}

#ifdef HR20
/******************************************************************************
 *
 * processEventPcr -- process PCR info in a RASP Event
 *
 * This function is called, by raspHeaderEventNotify above, to perform PCR-related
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
#endif

/******************************************************************************
 *
 * getContextByConMeta -- Return the context descriptor for the specified
 *						Xconnection and MDI context handle.
 *
 * INPUTS               connectionHandle  the specfied Xconnection.
 *                      masterConHandle   the specified MDI context handle.
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status otherwise.
 *		ppContext			-> Context Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getContextByConMeta   (XCONNECTION		    connectionHandle,
										  META_CONTEXT			masterConHandle,
										  RASP_CONTEXT		  **ppContext)
{
	META_DEBUG_DEFINE_FUNC("getContextByConMeta");

	RASP_CONTEXT		   *pContext;

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[*PMaxContexts];
		 pContext++)
	{
		if ((pContext->connectionHandle == connectionHandle) &&
			(pContext->masterConHandle == masterConHandle) &&
			(pContext->inUse == XTRUE) )
		{
			*ppContext = pContext;
			return(META_SUCCESS);
		}
		else if((pContext->connectionHandle == connectionHandle) &&
				(pContext->masterConHandle == META_NULL_HANDLE) &&
				(pContext->inUse == XTRUE))
		{
			pContext->masterConHandle = masterConHandle;
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[*PMaxContexts];
		 pContext++)
	{
		if (pContext->inUse == XFALSE)
		{
			pContext->inUse					= XTRUE;
			pContext->connectionHandle		= connectionHandle;
			pContext->masterConHandle		= masterConHandle;
			pContext->raspHighConHandle		= RASP_NULL_HANDLE;
			pContext->state					= META_STATE_INVALID;
			pContext->errorState			= ERROR_INVALID;
			pContext->notifyState			= NOTIFY_INVALID;
			pContext->bRecordingIsRunning	= XFALSE;
			pContext->fnStopPacketNotify	= NULL;
			pContext->bStopPacketNotifyWasCalled	= XFALSE;
			MetaUtlSetInvalidUI64(&pContext->synchStopPacket);
			MetaUtlSetInvalidUI64(&pContext->synchStopTime);
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	/*
	  Context not found, return error status.
	 */
	META_PRINT_FATAL_1( "Can't find Context for XConnection 0x%lx!",
				  connectionHandle);
	*ppContext = NULL;
	return(META_FAIL_INVALID_CONTEXT);
}

/******************************************************************************
 *
 * getContextByConRasp -- Return the context descriptor for the specified
 *						Rasp High context handle and xcon.
 *
 *		In shard RASP (Fusion homenetwork) - raspHighConHandle is not unique
 *
 * INPUTS
 *		connectionHandle     xcon
 *		raspHighConHandle   the specified Rasp High context handle.
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status otherwise.
 *		ppContext			-> Context Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getContextByConRasp  (XCONNECTION		    connectionHandle,
											   RASP_HIGH_CONTEXT    raspHighConHandle,
										  	   RASP_CONTEXT		  **ppContext)
{
	META_DEBUG_DEFINE_FUNC("getContextByConRasp");

	RASP_CONTEXT		   *pContext;

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[*PMaxContexts];
		 pContext++)
	{
		if(   (pContext->raspHighConHandle == raspHighConHandle)
		   && (pContext->connectionHandle == connectionHandle)
   		   && (pContext->inUse == XTRUE))
		{
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	/*
	  Context not found, return error status.
	 */
	META_PRINT_FATAL_2( "Can't find Context for Rasp High con %lu xcon 0x%lx!",
				       raspHighConHandle, connectionHandle);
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
	META_DEBUG_DEFINE_FUNC("getContextByMeta");

	RASP_CONTEXT		   *pContext;

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[*PMaxContexts];
		 pContext++)
	{
		if( (pContext->masterConHandle == masterConHandle) &&
			(pContext->inUse == XTRUE) )
		{
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	/*
	  Context not found, return error status.
	 */
	META_PRINT_FATAL_1( "Can't find Context for context %lu!",
				  masterConHandle);
	*ppContext = NULL;
	return(META_FAIL_INVALID_CONTEXT);
}

/******************************************************************************
 *
 * getContextByRaspMeta -- get Metadata's RASP Context and MDI context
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
static META_STATUS getContextByRaspMeta	(RASP_HIGH_CONTEXT      raspHighConHandle,
										 META_CONTEXT			masterConHandle,
									 	 RASP_CONTEXT		  **ppContext)
{
	META_DEBUG_DEFINE_FUNC("getContextByRaspMeta");

	RASP_CONTEXT		   *pContext;

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[*PMaxContexts];
		 pContext++)
	{
		if(   (pContext->masterConHandle == masterConHandle)
		   && (pContext->raspHighConHandle == raspHighConHandle)
		   && (pContext->inUse == XTRUE) )
		{
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	/*
	  Context not found, return error status.
	 */
	META_PRINT_FATAL_2( "Can't find Context for MDI con %lu RASP con %lu!",
				  masterConHandle, raspHighConHandle);
	*ppContext = NULL;
	return(META_FAIL_INVALID_CONTEXT);
}

/******************************************************************************
 * getNextRaspContext - gets the next RASP Context descriptor associated with the specified rasp Context
 *
 *   Context start searching from the given offset.
 *
 *  No need to protect this function.
 *  The following functions call this function:
 *  openRecordNotify called from meta_sup on the caller task
 *  RaspEvent/error/close notfiy callback functions called from rasp high
 *  (so they cannot interrupt one another)
 *  in openRecordNotify raspConHandle field is set last so if returned from this function
 *  the context is ready and can be used.
 *  There cannot be a case where a context is returned but freed symultaneously.
 *
 *	INPUTS
 *	  raspHighConHandle		RASP Context number
 *	  pOffset				The offset from which Play Contexts should
 *										be searched for.
 *
 *   OUTPUTS
 *   	 pOffset		if META_SUCCESS, the offset of the next RASP Context
 *     ppContext	if META_SUCCESS, the next RASP Context descriptor
 *
 *   returnS META_SUCCESS if successful,
 *
 */
/*===========================================================================*/
static META_STATUS getNextRaspContext(RASP_HIGH_CONTEXT    raspHighConHandle,
							   		META_CONTEXT_OFF	   *pOffset,
							   		RASP_CONTEXT	      **ppContext)
{
	for(; (*pOffset) < *PMaxContexts; (*pOffset)++)
	{
		if(RaspContext[*pOffset].raspHighConHandle == raspHighConHandle)
		{
			*ppContext = &RaspContext[*pOffset];
			return(META_SUCCESS);
		}
	}

	return(META_FAIL_NO_AVAIL_CONTEXT);
}

/******************************************************************************
*
* raspHandleError -- Handle RASP HIGH errors
*
* This function handles the rasp high error callback notifications, calls the MW
* to stop the recording, and sets the latest error value in the context structure
* to the reported error.
*
* *** The error is only during RUNNING state ***
*
* INPUTS
*		masterConHandle		the Metadata Context Handle
*		state				the context state
*		status				the RASP HIGH error notification code
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*
******************************************************************************/

static META_STATUS raspHandleError(RASP_HIGH_CONTEXT    raspHighConHandle,
								   META_CONTEXT_STATE		state,
								   RHI_STATUS				rhiStatus)
{
	META_DEBUG_DEFINE_FUNC("raspHandleError");

	META_STATUS 			 metaStatus;
	RASP_CONTEXT			*pContext;
	META_CONTEXT_OFF		 conOffset;

	META_PRINT_WARN_1( "rasp con=0x%lx ...", raspHighConHandle);

	if (state != META_STATE_RUNNING)
	{
		META_PRINT_WARN_1( "rasp con=0x%lx state is not running...", raspHighConHandle);
	}

	conOffset = 0;
	metaStatus = getNextRaspContext(raspHighConHandle, &conOffset, &pContext);

	/* notifying all the shared connctions, due to WP1386 */
	while(metaStatus == META_SUCCESS)
	{
		/* notify only for connection in state RUN (i.e. the connection is running) */
		if (pContext->state == META_STATE_RUN)
		{
			raspHandleErrorByContext(pContext, state, rhiStatus);
		}
		conOffset++;
		metaStatus = getNextRaspContext(raspHighConHandle, &conOffset, &pContext);
	}
	return META_SUCCESS;
}


/******************************************************************************
*
* raspHandleError -- Handle RASP HIGH errors
*
* This function handles the rasp high error callback notifications, calls the MW
* to stop the recording, and sets the latest error value in the context structure
* to the reported error.
*
*	*** handle error for all states ***
*
* INPUTS
*		masterConHandle		the Metadata Context Handle
*		state				the context state
*		status				the RASP HIGH error notification code
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*
******************************************************************************/

static META_STATUS raspHandleErrorByContext(RASP_CONTEXT			   *pContext,
										   META_CONTEXT_STATE		state,
										   RHI_STATUS				status)
{
	META_DEBUG_DEFINE_FUNC("raspHandleErrorByContext");

	META_STATUS 	returnStat;
	META_STATUS 	metaStatus;
	META_PACKET_NUM	largestEventPkt;
	META_TIME		largestEventTime;

	metaStatus = META_SUCCESS;
	returnStat = META_FAIL_RASP_HIGH_LEVEL;

	META_PRINT_FATAL_4( "context 0x%lx, xcon 0x%lx state %d status %d!",
				  pContext->masterConHandle,
				  pContext->connectionHandle,
				  state,
				  status);

	switch(status)
	{
	case RHI_ABORT_DEVICE_FATAL_ERROR:
		pContext->lastErrorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE;
		returnStat = META_FAIL_FATAL_DEVICE_FAILURE;
		break;
	case RHI_ABORT_DEVICE_ERROR:
		pContext->lastErrorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FAILURE;
		break;
	case RHI_ABORT_INTERNAL_FATAL_ERROR:
		pContext->lastErrorReason = META_ERROR_REASON_FATAL_INTERNAL_FAILURE;
		break;
	case RHI_ABORT_INTERNAL_ERROR:
		pContext->lastErrorReason = META_ERROR_REASON_INTERNAL_FAILURE;
		break;
	case RHI_ABORT_CONNECTION:
		/* If its an unknown error - treat as internal and fatal, because we don't know what caused it
		and how to recover */
		pContext->lastErrorReason = META_ERROR_REASON_FATAL_INTERNAL_FAILURE;
		break;
	case RHI_ABORT_CANNOT_OPEN:			/* will be translated to META_FAIL_FATAL_CANNOT_OPEN_DEVICE status of the MetaAbortRecord call */
		pContext->lastErrorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE;
		returnStat = META_FAIL_FATAL_CANNOT_OPEN_DEVICE;
		break;
	case RHI_ABORT_CANNOT_CLOSE:			/* will be translated to META_FAIL_FATAL_CANNOT_CLOSE_DEVICE status of the MetaAbortRecord call */
		pContext->lastErrorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE;
		returnStat = META_FAIL_FATAL_CANNOT_CLOSE_DEVICE;
		break;
	case RHI_ABORT_CANNOT_CONFIGURE:		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot configure the control device */
	case RHI_ABORT_CANNOT_CHANGE:		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot change TPID filters or other device settings */
	case RHI_ABORT_CANNOT_ATTACH:		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot attach RASP to the remux */
	case RHI_ABORT_CANNOT_OWN:			/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that the MW couldn't grant ownership of the device to the RASP task*/
		pContext->lastErrorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE;
		returnStat = META_FAIL_FATAL_DEVICE_FAILURE;
		break;
	case RHI_ABORT_IO_ERROR:				/* will be translated to META_FAIL_FATAL_DEVICE_IO_ERROR status of the MetaAbortRecord call */
		pContext->lastErrorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE;
		returnStat = META_FAIL_FATAL_DEVICE_IO_ERROR;
		break;
	case RHI_OVERFLOW:				/* will be translated to META_RASP_OVERFLOW status of the MetaAbortRecord call */
		pContext->lastErrorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FAILURE;
		returnStat = META_RASP_OVERFLOW;
		break;
	default:
		/* If its an unknown error - treat as internal and fatal, because we don't know what caused it
		and how to recover */
		pContext->lastErrorReason = META_ERROR_REASON_FATAL_INTERNAL_FAILURE;
		break;
	}

	/* The following are the only errors that occur in running_state */
	if (	(status == RHI_OVERFLOW)
		 ||	(status == RHI_ABORT_IO_ERROR)
	   )
	{
		getLargestPacketTimeFromBeginRecord(pContext, XTRUE, &largestEventPkt, &largestEventTime);

		metaStatus = MetaReportRecordError(pContext->masterConHandle,
												META_ERROR_CONTEXT_FAILURE,
												returnStat,
												largestEventTime,
												largestEventPkt,
												pContext->lastErrorReason);
	}

	return(metaStatus);
}

static void clearHandshakePacketTimeValues(META_ACTION_TYPE		actionType,
													 RASP_CONTEXT  *pContext)
{
	XI64SetLong(&pContext->handShakePacket, 0, 0);
	XI64SetLong(&pContext->handShakeTime, 0, 0);

#ifdef META_RASP_SHARING
	/*
	   In case of live RASP events are always discarded in meta_rsp.
	   In BDL the events should be sent to msm_rasp and thus they are
	   are not discarded but ignored in meta_ind
	*/
	if ((actionType == META_ACTION_TYPE_LIVE_TO_HTTP) ||
		(actionType == META_ACTION_TYPE_RECORD))
	{
		/* setting these values to invalid is a sign that coordination of first packet
			must be done before beginning of recording, or for live rasp events should always
			be disregarded */
		MetaUtlSetInvalidUI64(&pContext->handShakePacket);
		MetaUtlSetInvalidUI64(&pContext->handShakeTime);
	}
#endif
}

/******************************************************************************
*
* getLargestPacketTimeFromBeginRasp
*
* This function gets the largest rasp event packet and time from beginning of working of rasp (as opposed to beginning of recording).
* In recording not shared with live to http, these values are the same as largest packet and time from beginning of recording.
* In recording shared with live to http, if live to http started earlier, this is the largest event from start of working of rasp / start of live
*
*
* INPUTS
*		pContext				Rasp Context
*
* OUTPUTS
*		pLargestEventPkt		Largest Packet since beginning of working of Rasp
*		pLargestEventTime		Time of largest packet since beginning of working of Rasp
*
******************************************************************************/

static void getLargestPacketTimeFromBeginRasp (	RASP_CONTEXT  		*pContext,
												META_PACKET_NUM 	*pLargestEventPkt,
												META_TIME			*pLargestEventTime)
{
	/*
	There are times in the code that we need to access the largest
	packet and time.  Since we don't know what queue it was on,
	we use the following logic:
	If no events arrived on header queue
		return the largest of payload queue
	Else if no events arrived on payload queue
		return the largest of header queue
	Else
		return the larger of the largest of header queue and
 		largest of payload queue
*/
	META_DEBUG_DEFINE_FUNC("getLargestPacketTimeFromBeginRasp");

#ifndef META_NON_DEBUG
	META_HEX64						hex64Buffer1;
	META_HEX64						hex64Buffer2;
	META_HEX64						hex64Buffer3;
	META_HEX64						hex64Buffer4;
	META_HEX64						hex64Buffer5;
	META_HEX64						hex64Buffer6;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
	UNUSED_ARGUMENT(hex64Buffer5);
	UNUSED_ARGUMENT(hex64Buffer6);
#endif

	if (pContext->bReorderingNeeded == XTRUE)
	{
		if(!MetaUtlTestInvalidUI64(&pContext->lastTpHeaderEventPacket))
		{
			/*
			  If header queue has valid events and this is an mpeg4, return the last event in header queue.
			  We do this due to a driver bug, there could be a case where 2 events from header and payload can have the same packet but not the same time
			  so in case of mpeg4 we first check the header queue and take the last event from it.
			*/
			*pLargestEventPkt 	= pContext->lastTpHeaderEventPacket;
			*pLargestEventTime 	= pContext->lastTpHeaderEventTime;
			META_PRINT_TRACE_4("header queue has valid events and this is an mpeg4, retun the last event in header queue"
							"lastTpPayloadEventPacket= %s ,lastTpPayloadEventTime = %s , lastTpHeaderEventPacket = %s ,lastTpHeaderEventTime = %s" ,
							MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket, hex64Buffer1),
							MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime, hex64Buffer2),
							MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket,hex64Buffer3),
							MetaUtlXi64ToHex(pContext->lastTpHeaderEventTime,hex64Buffer4));
		}
        else
        {
			/* if this is an mpeg4 we want to return the last header but in this case it is invalied so we return the last payload*/
			*pLargestEventPkt 	= pContext->lastTpPayloadEventPacket;
			*pLargestEventTime 	= pContext->lastTpPayloadEventTime;
			META_PRINT_TRACE_2("header queue has invalid Packet Time, return payload queue even if it's invalid"
								"lastTpPayloadEventPacket= %s ,lastTpPayloadEventTime = %s" ,
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket, hex64Buffer1),
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime, hex64Buffer2));
         }
	}
	else
	{

		if (MetaUtlTestInvalidUI64(&pContext->lastTpHeaderEventPacket))
		{
			/* if header queue has invalid events, return payload queue even if it's invalid */
			*pLargestEventPkt 	= pContext->lastTpPayloadEventPacket;
			*pLargestEventTime 	= pContext->lastTpPayloadEventTime;
			META_PRINT_TRACE_2("header queue has invalid events, return payload queue even if it's invalid"
								"lastTpPayloadEventPacket= %s ,lastTpPayloadEventTime = %s" ,
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket, hex64Buffer1),
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime, hex64Buffer2));
		}
		else if (MetaUtlTestInvalidUI64(&pContext->lastTpPayloadEventPacket))
		{
			/* if both queues have invalid events - return invalid values */
			*pLargestEventPkt 	= pContext->lastTpHeaderEventPacket;
			*pLargestEventTime 	= pContext->lastTpHeaderEventTime;
			META_PRINT_TRACE_2("both queues have invalid events - return invalid values"
				"lastTpHeaderEventPacket = %s ,lastTpHeaderEventTime = %s" ,
				MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket,hex64Buffer2),
				MetaUtlXi64ToHex(pContext->lastTpHeaderEventTime,hex64Buffer3));
		}
		else if (XI64GR(&pContext->lastTpHeaderEventPacket,
				&pContext->lastTpPayloadEventPacket))
		{
			/* if both queues have valid events, and header queue event packet number is larger, return header queue values */
			*pLargestEventPkt 	= pContext->lastTpHeaderEventPacket;
			*pLargestEventTime 	= pContext->lastTpHeaderEventTime;

			META_PRINT_TRACE_4("both queues have valid events, and header queue event packet number is larger, return header queue values"
								"lastTpPayloadEventPacket= %s ,lastTpPayloadEventTime = %s , lastTpHeaderEventPacket = %s ,lastTpHeaderEventTime = %s" ,
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket, hex64Buffer1),
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime, hex64Buffer2),
								MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket,hex64Buffer3),
								MetaUtlXi64ToHex(pContext->lastTpHeaderEventTime,hex64Buffer4));
			/* due to a dirver bug, there is no synchronization between the queues time,
				So if the time is before the handshake time, use the other queue event, even its packet is smaller
				since the other queue event must be correct since handshak was done */
			if (	(!MetaUtlTestInvalidUI64(&pContext->handShakeTime))
				&&	(XI64GE(pLargestEventPkt, &pContext->handShakePacket))
				&&	(!XI64GE(pLargestEventTime, &pContext->handShakeTime)))
			{
				META_PRINT_WARN_8( "context 0x%lx, xcon 0x%lx, changing from pkt=%s, time=%s to pkt=%s, time=%s handshake pkt=%s, time=%s due to driver bug",
								pContext->masterConHandle,
								pContext->connectionHandle,
								MetaUtlXi64ToHex(*pLargestEventPkt, hex64Buffer1),
								MetaUtlXi64ToHex(*pLargestEventTime, hex64Buffer2),
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket, hex64Buffer3),
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime, hex64Buffer4),
								MetaUtlXi64ToHex(pContext->handShakePacket, hex64Buffer5),
								MetaUtlXi64ToHex(pContext->handShakeTime, hex64Buffer6));

				*pLargestEventPkt	= pContext->lastTpPayloadEventPacket;
				*pLargestEventTime	= pContext->lastTpPayloadEventTime;
			}
		}
		else
		{
			/* if both queues have valid events, and payload queue event packet number is larger, return payload queue values */
			*pLargestEventPkt 	= pContext->lastTpPayloadEventPacket;
			*pLargestEventTime 	= pContext->lastTpPayloadEventTime;

			META_PRINT_TRACE_4("both queues have valid events, and payload queue event packet number is larger, return payload queue values"
								"lastTpPayloadEventPacket= %s ,lastTpPayloadEventTime = %s , lastTpHeaderEventPacket = %s ,lastTpHeaderEventTime = %s" ,
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventPacket, hex64Buffer1),
								MetaUtlXi64ToHex(pContext->lastTpPayloadEventTime, hex64Buffer2),
								MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket,hex64Buffer3),
								MetaUtlXi64ToHex(pContext->lastTpHeaderEventTime,hex64Buffer4));
			/* due to a dirver bug, there is no synchronization between the queues time,
				So if the time is before the handshake time, use the other queue event, even its packet is smaller
				since the other queue event must be correct since handshak was done */
			if (	(!MetaUtlTestInvalidUI64(&pContext->handShakeTime))
				&&	(XI64GE(pLargestEventPkt, &pContext->handShakePacket))
				&&	(!XI64GE(pLargestEventTime, &pContext->handShakeTime)))
			{
				META_PRINT_WARN_8( "context 0x%lx, xcon 0x%lx, changing from pkt=%s, time=%s to pkt=%s, time=%s handshake pkt=%s, time=%s due to driver bug",
								pContext->masterConHandle,
								pContext->connectionHandle,
								MetaUtlXi64ToHex(*pLargestEventPkt, hex64Buffer1),
								MetaUtlXi64ToHex(*pLargestEventTime, hex64Buffer2),
								MetaUtlXi64ToHex(pContext->lastTpHeaderEventPacket, hex64Buffer3),
								MetaUtlXi64ToHex(pContext->lastTpHeaderEventTime, hex64Buffer4),
								MetaUtlXi64ToHex(pContext->handShakePacket, hex64Buffer5),
								MetaUtlXi64ToHex(pContext->handShakeTime, hex64Buffer6));

				*pLargestEventPkt	= pContext->lastTpHeaderEventPacket;
				*pLargestEventTime	= pContext->lastTpHeaderEventTime;
			}
		}
	}

	META_PRINT_TRACE_4( "context 0x%lx, xcon 0x%lx, pkt=%s, time=%s",
					pContext->masterConHandle,
					pContext->connectionHandle,
					MetaUtlXi64ToHex(*pLargestEventPkt, hex64Buffer1),
					MetaUtlXi64ToHex(*pLargestEventTime, hex64Buffer2));
}

/******************************************************************************
*
* getLargestPacketTimeFromBeginRecord
*
* This function gets the largest rasp event packet and time from beginning of recording (as opposed to beginning of working of rasp).
* In recording not shared with live to http, these values are the same as largest packet and time from beginning of working of rasp.
* In recording shared with live to http, if live to http started earlier, values are from beginning of recoring, and not live to http / rasp
*
*
* INPUTS
*		pContext				Rasp Context
*		bPrintDebug				print debug only if XTRUE, to avoid prints under critical section
*
* OUTPUTS
*		pLargestEventPkt		Largest Packet since beginning of recording
*		pLargestEventTime		Time of largest packet since beginning of recording
*
******************************************************************************/
static META_STATUS getLargestPacketTimeFromBeginRecord (RASP_CONTEXT  		*pContext,
														XBOOL				bPrintDebug,
														META_PACKET_NUM 	*pLargestEventPkt,
														META_TIME			*pLargestEventTime)
{
	META_DEBUG_DEFINE_FUNC("getLargestPacketTimeFromBeginRecord");

	META_STATUS			metaStatus;
	META_PACKET_NUM    	largestEventPktFromBeginRasp;
	META_TIME		   	largestEventTimeFromBeginRasp;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer1;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	META_HEX64			hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	metaStatus = META_SUCCESS;
	MetaUtlSetInvalidUI64(pLargestEventPkt);
	MetaUtlSetInvalidUI64(pLargestEventTime);

	getLargestPacketTimeFromBeginRasp(pContext, &largestEventPktFromBeginRasp, &largestEventTimeFromBeginRasp);

	if (	(bPrintDebug == XTRUE)
		&&	(	(MetaUtlTestInvalidUI64(&largestEventPktFromBeginRasp))
			||	(MetaUtlTestInvalidUI64(&largestEventTimeFromBeginRasp)))
		&&	(!MetaUtlTestInvalidUI64(&pContext->handShakeTime))
		&&	(!XI64Equal0(&pContext->handShakeTime)))
	{
		META_PRINT_WARN_6( "context 0x%lx, xcon 0x%lx, pkt=%s, time=%s hs pkt %s hs time %s",
					pContext->masterConHandle,
					pContext->connectionHandle,
					MetaUtlXi64ToHex(largestEventPktFromBeginRasp, hex64Buffer1),
					MetaUtlXi64ToHex(largestEventTimeFromBeginRasp, hex64Buffer2),
					MetaUtlXi64ToHex(pContext->handShakePacket, hex64Buffer3),
					MetaUtlXi64ToHex(pContext->handShakeTime, hex64Buffer4));
	}


	/* handShakeTime is updated when either no handshake (MetaRspCoordinateFirstAvailablePacket)
		for beginning of recording was necessary, or
		handshake was necessary, done and an event was received after handshake that was used to calculate the start time,
	    	handShakePacket can not be used since it's updated at handshake and not at event after handshake.
		See MetaRspCoordinateFirstAvailablePacket and commonRaspEventHandshakeHandling for more info.
	*/
	if(!MetaUtlTestInvalidUI64(&pContext->handShakeTime))
	{
		/* if recording has started or no rasp sharing expected */

		/* 	We don't need to check for bStopPacketNotifyWasCalled flag because
			the assumption is that if handShakeTime is NOT invalid then
			the MS stop notification was not yet called (i.e. bStopPacketNotifyWasCalled == XFALSE) */

		metaStatus = subtractPacketAndTime(&largestEventPktFromBeginRasp,
												&pContext->handShakePacket,
												pLargestEventPkt,
												&largestEventTimeFromBeginRasp,
												&pContext->handShakeTime,
												pLargestEventTime);
		if (	(metaStatus != META_SUCCESS)
			&&	(bPrintDebug == XTRUE))
		{
			META_PRINT_ERROR_6( "subtractPacketAndTime failed. context 0x%lx, xcon 0x%lx, pkt=%s, time=%s hs pkt %s hs time %s",
						pContext->masterConHandle,
						pContext->connectionHandle,
						MetaUtlXi64ToHex(largestEventPktFromBeginRasp, hex64Buffer1),
						MetaUtlXi64ToHex(largestEventTimeFromBeginRasp, hex64Buffer2),
						MetaUtlXi64ToHex(pContext->handShakePacket, hex64Buffer3),
						MetaUtlXi64ToHex(pContext->handShakeTime, hex64Buffer4));
		}
	}
	else
	{
		/*	We are in rasp sharing it is one of the following states:
			Either 	MS was notified about last offset which we treat as stop packet and
					real MDI stop was not called yet (--> isRunning is still XTRUE)
			Or 		no handshake packet/time was yet established.
			(in case it is not rasp sharing, handShakeTime will	always be zero..)  */
		if (pContext->bRecordingIsRunning == XTRUE)
		{
			if (pContext->bStopPacketNotifyWasCalled == XTRUE)
			{
				/*	MS was already notified on the last offset in the
					record (valid value). Once it was informed, we treat
					it as our last event	*/
				XI64Set(pLargestEventPkt, &pContext->synchStopPacket);
				XI64Set(pLargestEventTime, &pContext->synchStopTime);

				if (bPrintDebug == XTRUE)
				{
					META_PRINT_WARN_4(
						"(con=0x%lx, xCon=0x%lx), MS was already notified on stopPacket, returning: pLargestEventTime=%s, pLargestEventPkt=%s",
						pContext->masterConHandle,
						pContext->connectionHandle,
						MetaUtlXi64ToHex(*pLargestEventTime,hex64Buffer1),
						MetaUtlXi64ToHex(*pLargestEventPkt,hex64Buffer2));
				}
			}
			else
			{
				*pLargestEventPkt = Zero64;
				*pLargestEventTime = Zero64;

			    if (bPrintDebug == XTRUE)
			    {
				    META_PRINT_DEBUG_6( "context 0x%lx, xcon 0x%lx, pkt=%s, time=%s hs pkt %s hs time %s, returning 0,0",
					    pContext->masterConHandle,
					    pContext->connectionHandle,
					    MetaUtlXi64ToHex(largestEventPktFromBeginRasp, hex64Buffer1),
					    MetaUtlXi64ToHex(largestEventTimeFromBeginRasp, hex64Buffer2),
					    MetaUtlXi64ToHex(pContext->handShakePacket, hex64Buffer3),
					    MetaUtlXi64ToHex(pContext->handShakeTime, hex64Buffer4));
			    }
			}
		}
	}

	if (bPrintDebug == XTRUE)
	{
		META_PRINT_TRACE_4( "context 0x%lx, xcon 0x%lx, pkt=%s, time=%s",
			pContext->masterConHandle,
			pContext->connectionHandle,
			MetaUtlXi64ToHex(*pLargestEventPkt, hex64Buffer1),
			MetaUtlXi64ToHex(*pLargestEventTime, hex64Buffer2));
	}

	return metaStatus;
}

/******************************************************************************
*
* subtractPacketAndTime
*
* This function performs subtraction of packet and time with varification that the substraction is valid
* Allow subtraction of 0 from invalid, otherwise both values must be >= 0 and pPktToSubtractFrom >= pPktToSubtract
*
*
* INPUTS
*		pPktToSubtractFrom
*		pPktToSubtract
*		pTimeToSubtractFrom
*		pTimeToSubtract
*
* OUTPUTS
*		pPktResult
*		pTimeResult
*
*		Returns META_SUCCESS if subtraction was valid and done, META_FAILURE otherwise
*
******************************************************************************/

static META_STATUS subtractPacketAndTime (	 	META_PACKET_NUM 	*pPktToSubtractFrom,
										META_PACKET_NUM 	*pPktToSubtract,
										META_PACKET_NUM		*pPktResult,
										META_TIME			*pTimeToSubtractFrom,
										META_TIME			*pTimeToSubtract,
										META_TIME			*pTimeResult )
{
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer1;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	META_HEX64			hex64Buffer4;
#endif

	META_DEBUG_DEFINE_FUNC("subtractPacketAndTime");

	/* make sure that the following substraction is valid. Allow subtraction of 0 from invalid,
	otherwise both values must be >= 0 and pPktToSubtractFrom >= pPktToSubtract */
	if (	(	!XI64GE(pPktToSubtract, &Zero64))
		||
			(	!XI64GE(pTimeToSubtract, &Zero64))
		||
			(	(MetaUtlTestInvalidUI64(pPktToSubtractFrom))
				&&
				(!XI64Equal0(pPktToSubtract))
			)
		||
			(	(MetaUtlTestInvalidUI64(pTimeToSubtractFrom))
				&&
				(!XI64Equal0(pTimeToSubtract))
			)
		||
			(	(!MetaUtlTestInvalidUI64(pPktToSubtractFrom))
				&&
				(XI64GR(pPktToSubtract, pPktToSubtractFrom))
			)
		||
			(	(!MetaUtlTestInvalidUI64(pTimeToSubtractFrom))
				&&
				(XI64GR(pTimeToSubtract, pTimeToSubtractFrom))
			)
		)
	{
		META_PRINT_ERROR_4( "Invalid subtraction attempted"
							"pPktToSubtractFrom=%s, pPktToSubtract=%s, "
							"pTimeToSubtractFrom=%s, pTimeToSubtract=%s",
							MetaUtlXi64ToHex(*pPktToSubtractFrom, 	hex64Buffer1),
							MetaUtlXi64ToHex(*pPktToSubtract, 	hex64Buffer2),
							MetaUtlXi64ToHex(*pTimeToSubtractFrom, hex64Buffer3),
							MetaUtlXi64ToHex(*pTimeToSubtract, 		hex64Buffer4));

		return META_FAILURE;
	}

	/* if recording has started or no rasp sharing expected */
	XI64Sub(pPktResult,	pPktToSubtractFrom,	pPktToSubtract);
	XI64Sub(pTimeResult, pTimeToSubtractFrom, pTimeToSubtract);

	return META_SUCCESS;
}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaRaspStat	(META_CONTEXT		masterConHandle,
							 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaRaspStat");

	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	RASP_CONTEXT		   *pContext;
	RASP_HIGH_CONTEXT       raspHighConHandle;
	XI64					pcrDeviation64;
	XLONG					pcrDeviation;
	XLONG					tempHigh;
	MASTER_CONTEXT_INFO		masterConInfo;


	/*	get master context info -
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle,
										XTRUE,
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(metaStatus);
		}
	}
	else
	{
		return(metaStatus);
	}


	META_PRINT_DEBUG_1( "%s", helloString);

	META_PRINT_DEBUG_3( "(MDI con = %lu): %lu ticks/second; %u notification registrations.",
				  masterConHandle,
				  raspTicksPerSecond,
				  numEventNotifyFuncs);

	if (((metaStatus = getContextByMeta(masterConHandle, &pContext)) == META_SUCCESS) &&
		(pContext->masterConHandle == masterConHandle))
	{

		raspHighConHandle = pContext->raspHighConHandle;
		META_PRINT_DEBUG_5( "xCon = 0x%lx, Meta Con 0x%lx, Rasp Con %lu; max interval %lu ticks, %lu packets.",
					  pContext->connectionHandle,
					  pContext->masterConHandle,
					  pContext->raspHighConHandle,
					  pContext->maxIntervalTicks,
					  pContext->maxIntervalPackets);
		if (pContext->pcrEvents > 0)
		{
			XI64Mul(&pcrDeviation64, &pContext->pcrSinceFirst, &raspTicksPerSecond64);
			XI64Div(&pcrDeviation64, &pcrDeviation64, &pcr32PerSecond64);
			XI64Sub(&pcrDeviation64, &pContext->ticksSinceFirstPcr, &pcrDeviation64);
			XI64GetLong(&pcrDeviation64, &tempHigh, (XULONG * ) &pcrDeviation);
			META_PRINT_DEBUG_4( "%lu PCR events; ticks deviation %d:%d; total %lu.",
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
		  Playback.  Pass a dummy Rasp high context handle to RaspHighStat below.
		 */
		META_PRINT_DEBUG_1( "can't find Context %lu.",
					  masterConHandle);
		raspHighConHandle = RASP_NULL_HANDLE;
	}

	/*
	  Finally, tell the RASP High Level Component to print its status.
	 */
	if ((raspStatus = RaspHighStat(raspHighConHandle, fullStat)) != XSTATUS_OK)
	{
		META_PRINT_FATAL_1( "RaspHighStat returned status %u.",
					  raspStatus);
		return(META_FAIL_RASP_HIGH_LEVEL);
	}

	return(META_SUCCESS);
}
#endif

