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
#include "porting.h"
/* for XDEBUG API */
#include "xdebug_ng.h"
#include "rasp_hil.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_sup.h"
#include "meta_rsp.h"

XDEBUG_DEFINE_FILE("meta_rsp",MDI)

/*
  Define parameters for the RASP High Level task.  The stack size is based on a
  suggestion by Aharon Rozenhauz, and may be changed in the future as needed.
 */
#ifdef XTVSER_CONFIG_MIN_STACK_20K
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
  Define the maximum number of  rasp events in the reordering queue.  
  According to the spec there can be up to 100 ms difference between the queues
  so this is the maximum number of events that may arrive in 100 ms.
 */
#define MAX_EVENTS_IN_REORDERING_QUEUE	12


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

#define LARGEST_EVENT_PACKET										\
	(MetaUtlTestInvalidUI64(&pContext->lastTpHeaderEventPacket)?	\
		pContext->lastTpPayloadEventPacket:							\
					(MetaUtlTestInvalidUI64(&pContext->lastTpPayloadEventPacket)? 	\
						pContext->lastTpHeaderEventPacket:							\
						((XI64GR(&pContext->lastTpHeaderEventPacket,				\
				&pContext->lastTpPayloadEventPacket)?				\
				pContext->lastTpHeaderEventPacket:					\
								pContext->lastTpPayloadEventPacket))) )




#define LARGEST_EVENT_TIME											\
	(MetaUtlTestInvalidUI64(&pContext->lastTpHeaderEventTime)?		\
		pContext->lastTpPayloadEventTime:							\
				(MetaUtlTestInvalidUI64(&pContext->lastTpPayloadEventTime)?		\
					pContext->lastTpHeaderEventTime:							\
					((XI64GR(&pContext->lastTpHeaderEventTime,					\
				&pContext->lastTpPayloadEventTime)?					\
				pContext->lastTpHeaderEventTime:					\
							pContext->lastTpPayloadEventTime)))	)	

/******************** TYPE DEFINITIONS ****************************************/

typedef struct _RASP_CONTEXT
{
	META_CONTEXT			masterConHandle;
	XCONNECTION				connectionHandle;
	RASP_HIGH_CONTEXT       raspHighConHandle;
	XBOOL                   inUse;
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
	META_TIME				lastTpHeaderEventTime;
	META_TIME				lastTpPayloadEventTime;
	META_TIME				tpHeaderAccumulatedTime;
	META_TIME				tpPayloadAccumulatedTime;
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
	/* Periodical packet counter related data */ 
	META_TIME				aLastSavedPeriodicalTime[MAX_EVENT_NOTIFY_FUNCS];
	XBOOL					bFirstPeriodicalTimeSaved; /* 	Will be XTRUE when first event will arrive from rasp. 
															All periodical time notifications will be called	*/
} RASP_CONTEXT;

typedef struct _META_PERIODICAL_TIME_NOTIFY
{
	META_FN_PERIODICAL_TIME_NOTIFY		fnPeriodicalTimeNotify;
	XULONG								requestedTime;
}META_PERIODICAL_TIME_NOTIFY;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			src_url);

static void stopRecordNotify	(META_CONTEXT			masterConHandle);

static void commonRaspEventValidation	(RASP_CONTEXT			   *pContext,
												META_TIME					*pThisAccumulatedTime,
												META_TIME					*pOtherAccumulatedTime,
												META_PACKET_NUM 			currentEventPacket,
												XULONG						currentEventTicks,											
												META_PACKET_NUM 			*pThisLastEventPacket,
												META_TIME					*pThisLastEventTime,
												XULONG					   *pThisTicksAtAccumulated,
												XULONG						*pThisLastTicks,
												XBOOL						*pbIsFirstRecordedPkt);

static void commonRaspEventLastPacketValidation	(RASP_CONTEXT			   *pContext,
												META_PACKET_NUM				*pThisLastEventPacket,
												META_TIME					*pThisLastEventTime);

static void raspEventNotify	(RASP_HIGH_CONTEXT          raspHighConHandle,
							 const COMMON_RASP_EVENT   *pRaspEvent,
							 const XUCHAR		       *pPacketPayload,
							 unsigned int				payloadLength,
							 XBOOL						isLastEvent);

static void raspPayloadQueueEventNotify (
								RASP_HIGH_CONTEXT				raspHighConHandle,
								const COMMON_RASP_PAYLOAD_EVENT		*pRaspPayloadQueueEvent,
								XBOOL							isLastEvent);

static void raspOrderHeaderQueueEvent	(RASP_CONTEXT			   *pContext,
							 	META_RASP_EVENT	   			*pMetaRaspEvent);

static void raspOrderPayloadQueueEvent	(RASP_CONTEXT			   *pContext,
							 	META_RASP_PAYLOAD_QUEUE_EVENT	   			*pMetaRaspPayloadQueueEvent);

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
static void checkForPeriodicalTime	(RASP_CONTEXT				*pContext,
									 META_RASP_EVENT			*pEventToNotifyAbout
								     );

static void raspNotifyAboutEvent	(RASP_CONTEXT			   *pContext,
								META_RASP_EVENT			   *pEventToNotifyAbout
							 	);

static void raspNotifyAboutPayloadQueueEvent	(RASP_CONTEXT			   *pContext,
								META_RASP_PAYLOAD_QUEUE_EVENT			   *pEventToNotifyAbout
							 	);

static void raspOtherNotify	(RASP_HIGH_CONTEXT      raspHighConHandle,
							 RHI_NOTIFY_ID			notifyId,
							 const char			   *message,
							 void					*extraInfo);

static META_STATUS validateEvent	(RASP_CONTEXT	        	   *pContext,
									 const META_PACKET_NUM	   		*pCurrentEventPacket,
									  const XULONG					*pCurrentEventTicks,
									 const META_PACKET_NUM			*pLastEventPacket,
									 const XULONG					*pLastTicks);

#if 0
static META_STATUS processEventPcr	(RASP_CONTEXT       		   *pContext,
									 const COMMON_RASP_EVENT	   *pRaspEvent);
#endif

static META_STATUS resetContext	(RASP_CONTEXT		   *pContext);

static META_STATUS getContextByConMeta   (XCONNECTION		    connectionHandle,
										  META_CONTEXT			masterConHandle, 
										  RASP_CONTEXT		  **ppContext);

static META_STATUS getContextByRaspHigh  (RASP_HIGH_CONTEXT     raspHighConHandle, 
										  RASP_CONTEXT		  **ppContext);

static META_STATUS getContextByMeta	(META_CONTEXT			masterConHandle,
									 RASP_CONTEXT		  **ppContext);

static META_STATUS getRaspEncType(META_ENCODING_STREAM_TYPE		encType,
								  RASP_ENCODING_STREAM_TYPE		*pRaspEncType);

static META_STATUS raspHandleError(RASP_CONTEXT			   *pContext,
								   RHI_NOTIFY_ID			notifyId);

static void printRaspCaps(void);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		fullModuleDebug = META_MESSAGE_NONE;
#endif

static META_FN_RASP_EVENT_NOT		aEventNotifyFuncs[MAX_EVENT_NOTIFY_FUNCS];
static META_FN_RASP_PAYLOAD_QUEUE_EVENT_NOT		aPayloadQueueEventNotifyFuncs[MAX_EVENT_NOTIFY_FUNCS];
static META_FN_LAST_UNREPORTED_PTS_NOTIFY		aLastUnreportedPtsNotifyFunc[MAX_EVENT_NOTIFY_FUNCS];
static META_PERIODICAL_TIME_NOTIFY				aPeriodicalTimeNotifyFuncs[MAX_EVENT_NOTIFY_FUNCS];
static int							numEventNotifyFuncs = 0;
static int							numPayloadQueueEventNotifyFuncs = 0;
static int							numLastUnreportedPtsNotifyFuncs = 0;
static int							numPeriodicalTimeNotifyFuncs = 0;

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

RASP_HIGH_CONTEXT                   raspHighConHandleCount;

/* Capabilities of the Rasp */
static COMMON_RASP_CAPS						RaspCapabilities;
static COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS	RaspPayloadQueueCapabilities;
static XBOOL								bCapsIsValid;
static XBOOL								bMpeg2IframeIndexingEnabledInCfgFile;
static XBOOL								bPtsIndexingEnabledInCfgFile;

/*  Define a variable to use for setting RASP invalid value.
	According to rasp spec, when rasp is closed the packet value that
	should be returned is 0xffffffff_ffffffff */
static XI64			metaRaspInvalidPktNumVal;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaRaspInit	(unsigned int				maxBufferedEvents)
{
	META_STATUS				metaStatus;
	RASP_CONTEXT		   *pContext;
	XSTATUS					raspStatus;
	int						osStatus;
	XBOOL					bTickEventSupported;
	int						i;

	XDEBUG_DEFINE_FUNC(MetaRaspInit)
	
	metaStatus = META_SUCCESS;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*	Initialize the RASP invalid value variable according to RASP spec */
	XI64SetLong(&metaRaspInvalidPktNumVal, 0xffffffff, 0xffffffff);

	/*
	  First initialize the Context.
	 */
	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		pContext->masterConHandle = META_NULL_HANDLE;
		pContext->raspHighConHandle = RASP_NULL_HANDLE;
		pContext->inUse = XFALSE;
		pContext->attachRaspHighCon = 0;
		pContext->lastErrorReason						= META_ERROR_REASON_NO_ERROR;
		pContext->firstUsedEntryInTpHeaderQueue			= 0;
		pContext->firstUsedEntryInTpPayloadQueue		= 0;
		pContext->firstAvailableEntryInTpHeaderQueue 	= 0;
		pContext->firstAvailableEntryInTpPayloadQueue	= 0;
		pContext->bReorderingNeeded						= XFALSE; 
		MetaUtlSetInvalidUI64(&pContext->lastTpHeaderEventPacket);
		MetaUtlSetInvalidUI64(&pContext->lastTpPayloadEventPacket);
		MetaUtlSetInvalidUI64(&pContext->lastTpHeaderEventTime);
		MetaUtlSetInvalidUI64(&pContext->lastTpPayloadEventTime);
		MetaUtlSetInvalidUI64(&pContext->tpHeaderAccumulatedTime);
		MetaUtlSetInvalidUI64(&pContext->tpPayloadAccumulatedTime);
		pContext->tpHeaderTicksAtAccumulated			= 0;
		pContext->tpPayloadTicksAtAccumulated			= 0;
		pContext->maxIntervalPackets					= 0;
		pContext->maxIntervalTicks						= 0;
		pContext->lastTpHeaderTicks						= 0;
		pContext->lastTpPayloadTicks					= 0;

		for (i=0; i<MAX_EVENTS_IN_REORDERING_QUEUE; i++)
		{
			MetaUtlSetInvalidUI64(&pContext->tpHeaderReorderingQueue[i].time);
			MetaUtlSetInvalidUI64(&pContext->tpHeaderReorderingQueue[i].packetNumber);
			MetaUtlSetInvalidUI64(&pContext->tpPayloadReorderingQueue[i].time);
			MetaUtlSetInvalidUI64(&pContext->tpPayloadReorderingQueue[i].packetNumber);
		}

		pContext->bFirstPeriodicalTimeSaved = XFALSE;
		for (i=0; i<MAX_EVENT_NOTIFY_FUNCS; i++)
		{
			MetaUtlSetInvalidUI64(&pContext->aLastSavedPeriodicalTime[i]);
		}
	}

	/*Init of initStatus*/
	initStatus = XFALSE;

	/* Init of the counter of the Rasp High Context Handle.
	   This number will be always incremented.
	*/
	raspHighConHandleCount = 0;

	/*
	   Create a new semaphore for use only at init time in meta_rsp.
	   The semaphore is initially locked (0).
	*/
	XDEBUG_EXTBEFORE_0(0u, "NDS_OS_CreateSemaphore of semInit");

	osStatus = NDS_OS_CreateSemaphore(&semInit, 0);
	if (osStatus != NDS_OS_STATUS_OK)
	{
#ifndef XDEBUG_LEVEL_EAPI_ENABLED
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaRaspInit: NDS_OS_CreateSemaphore returned status %d!",
					  osStatus);
#endif
		XDEBUG_EXTAFTER_1(0u, "NDS_OS_CreateSemaphore "
					"of semInit returned status %d!",
					osStatus); 

		return(META_FAIL_RTOS);
	}

	XDEBUG_EXTAFTER_0(0u, "semInit was created succsesfully ");


	raspStatus = RaspHighInit(maxBufferedEvents,
							  TASK_STACK_SIZE,
							  raspEventNotify,
							  raspPayloadQueueEventNotify,
							  raspOtherNotify,
							  &RaspCapabilities,
							  &RaspPayloadQueueCapabilities);
	if (raspStatus != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "RaspHighInit returned status %u.",
					  raspStatus);

		osStatus = NDS_OS_ReleaseSemaphore(semInit);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_FATAL,
						  "RaspHighInit: NDS_OS_ReleaseSemaphore returned status %d!",
						   osStatus);
		}

		return(META_FAIL_RASP_HIGH_LEVEL);
	}

	osStatus = NDS_OS_RequestSemaphore(semInit);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL,
					  "RaspHighInit: NDS_OS_RequestSemaphore returned status %d!",
					   osStatus);
		return(META_FAIL_RTOS);
	}
	osStatus= NDS_OS_ReleaseSemaphore(semInit);
	if (osStatus != NDS_OS_STATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL,
					  "RaspHighInit: NDS_OS_ReleaseSemaphore returned status %d!",
					   osStatus);
		return(META_FAIL_RTOS);
	}
	if(initStatus != XTRUE)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "The rasp high init process failed !!");
		return(META_FAIL_RASP_HIGH_LEVEL);
	}

	bCapsIsValid = XTRUE;

	/*	Treat the define META_BUILD_ES_PES_INDEXING as "config file" settings	*/
#ifdef META_BUILD_ES_PES_INDEXING
	bMpeg2IframeIndexingEnabledInCfgFile = XTRUE;
	bPtsIndexingEnabledInCfgFile = XTRUE;
#else
	bMpeg2IframeIndexingEnabledInCfgFile = XFALSE;
	bPtsIndexingEnabledInCfgFile = XFALSE;
#endif

	META_PRINT_2(moduleDebug,
		"bMpeg2IframeIndexingEnabledInCfgFile = %s, bPtsIndexingEnabledInCfgFile = %s", 
		(bMpeg2IframeIndexingEnabledInCfgFile == XTRUE)? "TRUE":"FALSE",
		(bPtsIndexingEnabledInCfgFile == XTRUE)? "TRUE":"FALSE");

	if (RaspCapabilities.tp_payload_indexing == XFALSE) 
	{
		if (bPtsIndexingEnabledInCfgFile == XTRUE)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						"Conflict between rasp capablities and \"config file\". "
						"Rasp does not support TP Payload Indexing "
						"but \"config file\" says Pts indexing is enabled ");
			bPtsIndexingEnabledInCfgFile = XFALSE;
#ifndef FOSH_SET_INDEXING_MODE_API
			metaStatus = META_FAILURE;
#endif
		}
		if (bMpeg2IframeIndexingEnabledInCfgFile == XTRUE)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						"Conflict between rasp capablities and \"config file\". "
						"Rasp does not support TP Payload Indexing "
						"but \"config file\" says Mpeg2 iframe indexing is enabled ");
			bMpeg2IframeIndexingEnabledInCfgFile = XFALSE;
#ifndef FOSH_SET_INDEXING_MODE_API
			metaStatus = META_FAILURE;
#endif
		}
	}
	else
	{
		/* payload indexing is supported, check to see if the proper events are supported */
		if (	((RaspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START) != MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START)
			||	((RaspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START) != MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START)
			||	((RaspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START) != MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START)
			||	((RaspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START) != MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START)
			)
		{
			/* Mpeg2 iframe indexing relies on the above events*/
			if (bMpeg2IframeIndexingEnabledInCfgFile == XTRUE)
			{
				/*	Rasp does NOT support the ES events needed for Mpeg2 Iframe indexing
					but "config file" says Mpeg2 iframe indexing is enabled	*/
				META_PRINT_0(META_MESSAGE_ERROR,
							"Conflict between rasp capablities and \"config file\". "
							"Rasp does not support the ES events needed for Mpeg2 Iframe indexing "
							"but \"config file\" says Mpeg2 iframe indexing is enabled");
				bMpeg2IframeIndexingEnabledInCfgFile = XFALSE;
#ifndef FOSH_SET_INDEXING_MODE_API
				metaStatus = META_FAILURE;
#endif
			}
		}
		else
		{
			if (bMpeg2IframeIndexingEnabledInCfgFile == XFALSE)
			{
				/*	Rasp support the ES events needed for Mpeg2 Iframe indexing
					but "config file" says Mpeg2 iframe indexing is NOT enabled	*/
				META_PRINT_0(META_MESSAGE_WARN,
							"Rasp support the ES events needed for Mpeg2 Iframe indexing "
							"but \"config file\" says Mpeg2 iframe indexing is NOT enabled, "
							"checking if tick events are supported by the rasp");

				bTickEventSupported = XFALSE;
				metaStatus = MetaRspIsTickEventSupported(&bTickEventSupported);
				if (bTickEventSupported == XFALSE)
				{
					META_PRINT_0(META_MESSAGE_ERROR,
								"Tick events are not supported and Mpeg2 iframe "
								"indexing is not enabled in \"config file\". Since no indexing is "
								"available - returning META_FAILURE");
#ifndef FOSH_SET_INDEXING_MODE_API
					metaStatus = META_FAILURE;
#endif
				}
			}
		}
		if (metaStatus == META_SUCCESS)
		{
			if ((RaspPayloadQueueCapabilities.supported_pes_events & RASP_PAYLOAD_PES_EVENT_PTS) != RASP_PAYLOAD_PES_EVENT_PTS)
			{
				/* PTS indexing relies on the above event */
				if (bPtsIndexingEnabledInCfgFile == XTRUE)
				{
					/*	Rasp does NOT support the PTS event needed for PTS indexing
						but "config file" says PTS indexing is enabled	*/
					META_PRINT_0(META_MESSAGE_ERROR,
								"Conflict between rasp capablities and \"config file\". "
								"Rasp does not support the PTS event "
								"but \"config file\" says PTS indexing is enabled");
					bPtsIndexingEnabledInCfgFile = XFALSE;
#ifndef FOSH_SET_INDEXING_MODE_API
					metaStatus = META_FAILURE;
#endif
				}
			}
			else
			{
				if (bPtsIndexingEnabledInCfgFile == XFALSE)
				{
					/*	Rasp supports the PTS event needed for PTS indexing
						but "config file" says PTS indexing is NOT enabled	*/
					META_PRINT_0(META_MESSAGE_WARN,
								"Rasp supports the PTS event "
								"but \"config file\" says PTS indexing is NOT enabled");
				}
			}
		}
	}

	META_PRINT_2(moduleDebug,
		"After looking at config file and rasp caps: "
		"bMpeg2IframeIndexingEnabledInCfgFile = %s, bPtsIndexingEnabledInCfgFile = %s", 
		(bMpeg2IframeIndexingEnabledInCfgFile == XTRUE)? "TRUE":"FALSE",
		(bPtsIndexingEnabledInCfgFile == XTRUE)? "TRUE":"FALSE");
	
	/* print capabilities */
	printRaspCaps();

	if (metaStatus == META_SUCCESS)
	{
		raspTicksPerSecond = RaspCapabilities.event_timer_rate;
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
META_STATUS MetaRaspRegPeriodicalTimeNotify	(META_FN_PERIODICAL_TIME_NOTIFY		fnPeriodicalTimeNotify,
											 XULONG								requestedTime)
{
	if (numPeriodicalTimeNotifyFuncs >= MAX_EVENT_NOTIFY_FUNCS)
	{
		return(META_FAIL_TOOMANY_NOTIFY_REG);
	}
	aPeriodicalTimeNotifyFuncs[numPeriodicalTimeNotifyFuncs].fnPeriodicalTimeNotify = fnPeriodicalTimeNotify;
	aPeriodicalTimeNotifyFuncs[numPeriodicalTimeNotifyFuncs].requestedTime = requestedTime;

	numPeriodicalTimeNotifyFuncs++;

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaRaspGetRaspHighConHandle (XCONNECTION			connectionHandle,
										  META_CONTEXT			masterConHandle,
										  XBOOL                 needStartStopSem,
										  RASP_HIGH_CONTEXT    *pRaspHighConHandle)
{
	RASP_CONTEXT		   *pContext;
	META_STATUS				metaStatus;
	XSTATUS					raspStatus;
	META_STATUS             tempStatus;
	
	META_PRINT_3  (moduleDebug, "MetaRaspGetRaspHighConHandle xCon = %u , MDI con = %#x, needStartStopSem = %u.",
					  connectionHandle,
					  masterConHandle,
					  needStartStopSem);

	if (needStartStopSem == XTRUE)
	{
		if( (metaStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaRaspGetRaspHighConHandle: MetaUtlAcquireContextSem returned status %u.",
					  metaStatus);
			
			*pRaspHighConHandle = RASP_NULL_HANDLE;

			return(metaStatus);

		}
	}

	if ((metaStatus = getContextByConMeta(connectionHandle, masterConHandle, &pContext)) == META_SUCCESS)
	{
	
	
		META_PRINT_4  (moduleDebug, "MetaRaspGetRaspHighConHandle xCon = %u ,MDI con = %#x, Rasp Con = %#x, rasp attach count = %u",
						  pContext->connectionHandle,
						  pContext->masterConHandle,
						  pContext->raspHighConHandle,
						  pContext->attachRaspHighCon);


		if(pContext->raspHighConHandle == RASP_NULL_HANDLE)
		{
			raspHighConHandleCount++;
			pContext->raspHighConHandle = raspHighConHandleCount;

			raspStatus = RaspOpenDesc(connectionHandle,pContext->raspHighConHandle);
			if(raspStatus != XSTATUS_OK)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "RaspOpenDesc returned status %u.",
						  raspStatus);
			}
		}
		*pRaspHighConHandle = pContext->raspHighConHandle;

		pContext->attachRaspHighCon++;

		META_PRINT_4  (moduleDebug, "MetaRaspGetRaspHighConHandle xCon = %u , MDI con = %#x, Rasp Con = %#x, rasp attach count = %u.", 
				  pContext->connectionHandle,
				  pContext->masterConHandle,
				  pContext->raspHighConHandle,
				  pContext->attachRaspHighCon);
	}

	if (needStartStopSem == XTRUE)
	{
		if( (tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "MetaRaspGetRaspHighConHandle: MetaUtlReleaseContextSem returned status %u.",
					  tempStatus);
			
			return(tempStatus);
		}
	}

	return (metaStatus);

}

/*===========================================================================*/
META_STATUS MetaAttachRaspHighConHandle (RASP_HIGH_CONTEXT     raspHighConHandle,
										 XBOOL                 bNeedStartStopSem)
{
	META_STATUS				metaStatus;
	META_STATUS             tempStatus;
	RASP_CONTEXT		   *pContext;


	META_PRINT_2 (
				moduleDebug, 
				"MetaAttachRaspHighConHandle "
				"Rasp Con = %#x, bNeedStartStopSem = %u.",
				raspHighConHandle,
				bNeedStartStopSem);

	metaStatus = META_SUCCESS;
	tempStatus = META_SUCCESS;

	if (bNeedStartStopSem == XTRUE)
	{
		tempStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE);
		if(tempStatus != META_SUCCESS)
		{
			META_PRINT_1(
					META_MESSAGE_FATAL, 
					"MetaAttachRaspHighConHandle: "
					"MetaUtlAcquireContextSem returned status %u.",
					tempStatus);
			metaStatus = tempStatus;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getContextByRaspHigh(raspHighConHandle, &pContext);
		if (metaStatus == META_SUCCESS)
		{
			pContext->attachRaspHighCon++;

			META_PRINT_4(
						moduleDebug, 
						"MetaAttachRaspHighConHandle xCon = %u "
						", MDI con = %#x, Rasp Con = %#x, "
						"rasp attach count = %u.",
						pContext->connectionHandle,
						pContext->masterConHandle,
						pContext->raspHighConHandle,
						pContext->attachRaspHighCon);
		}
	}

	if (bNeedStartStopSem == XTRUE)
	{
		if (tempStatus == META_SUCCESS)
		{
			tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE);
			if (tempStatus != META_SUCCESS)
			{
				META_PRINT_1(
							META_MESSAGE_FATAL, 
							"MetaAttachRaspHighConHandle: "
							"MetaUtlReleaseContextSem returned status %u.",
							tempStatus);
				metaStatus = tempStatus;
			}
		}
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRaspRelRaspHighConHandle (RASP_HIGH_CONTEXT    raspHighConHandle)
{
	RASP_CONTEXT		   *pContext;
	META_STATUS             metaStatus;
	META_STATUS             tempStatus;
	XSTATUS                 raspStatus;

	META_PRINT_1  (moduleDebug, "MetaRaspRelRaspHighConHandle rasp con = %#x.",
					  raspHighConHandle);
	
	if( (tempStatus = MetaUtlAcquireContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaRaspRelRaspHighConHandle: MetaUtlAcquireContextSem returned status %u.",
				  tempStatus);
		
		return(tempStatus);

	}

	if ((metaStatus = getContextByRaspHigh(raspHighConHandle, &pContext)) == META_SUCCESS)
	{
		META_PRINT_4  (moduleDebug, "MetaRaspRelRaspHighConHandle xCon = %u, MDI con = %#x, rasp Con = %#x, rasp attach count = %u",
				pContext->connectionHandle,
			    pContext->masterConHandle,
			    pContext->raspHighConHandle,
			    pContext->attachRaspHighCon);
	
		if(pContext->attachRaspHighCon > 0)
		{
			pContext->attachRaspHighCon--;
		}
		else
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "The attach count of the Rasp high con handle is = %u",
						pContext->attachRaspHighCon);
			pContext->attachRaspHighCon = 0;
		}

		META_PRINT_4 (moduleDebug, "MetaRaspRelRaspHighConHandle xCon = %u, MDI con = %#x, rasp Con = %#x, rasp attach count = %u",
				pContext->connectionHandle,
				pContext->masterConHandle,
				pContext->raspHighConHandle,
				pContext->attachRaspHighCon);

		if (pContext->attachRaspHighCon == 0)
		{
			raspStatus = RaspCloseDesc(raspHighConHandle);
			if(raspStatus != XSTATUS_OK)
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "RaspCloseDesc returned status %u.",
						  raspStatus);
			}

			/*
				Finally, invalidate the Descriptor to make it available for re-use.
			*/
			pContext->masterConHandle = META_NULL_HANDLE;
			pContext->inUse = XFALSE;
			pContext->raspHighConHandle = RASP_NULL_HANDLE;
		}
	}


	if( (tempStatus = MetaUtlReleaseContextSem(META_NULL_HANDLE)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaRaspRelRaspHighConHandle: MetaUtlReleaseContextSem returned status %u.",
				  tempStatus);
		
		return(tempStatus);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRaspGetLastEventTimePkt(META_CONTEXT		masterConHandle,
										META_TIME		   *pLastRaspEventTime,
										META_PACKET_NUM	   *pLastRaspEventPkt)
{
	META_STATUS			metaStatus;
	RASP_CONTEXT	   *pContext;
	META_TIME		    lastRaspEventTime;
	META_PACKET_NUM	    lastRaspEventPkt;

	
	metaStatus = getContextByMeta (masterConHandle, &pContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, 
					   "meta_rsp MetaRaspGetLastEventTimePkt can't find Context %#x!",
       				  	masterConHandle);
		return (metaStatus);
	}

	/* We must use CS because of raspEventNotify */
	NDS_OS_Enter_Critical();
		lastRaspEventTime = LARGEST_EVENT_TIME;
		lastRaspEventPkt = LARGEST_EVENT_PACKET;
	NDS_OS_Exit_Critical();

	if (pLastRaspEventTime != NULL)
	{
		*pLastRaspEventTime = lastRaspEventTime;
	}
	if (pLastRaspEventPkt != NULL)
	{
		*pLastRaspEventPkt	= lastRaspEventPkt;
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRspIsIframeIndexingSupported(XBOOL *pBIframeIndexingSupported)
{
	META_STATUS			metaStatus;

	metaStatus = META_SUCCESS;
	
	if (bCapsIsValid == XFALSE)
	{
		META_PRINT_0(META_MESSAGE_WARN,  "Driver capabilities not yet queried");
		metaStatus = META_FAILURE;
	}
	else
	{
		/* print capabilities */
		printRaspCaps();

		/* 
			If bCapsIsValid is XTRUE it means RaspHighInit was called and
			RaspCapabilities and RaspPayloadQueueCapabilities are initialized.
			Also, if this API was called it means MetaRaspInit returned SUCCESS
			and we already checked for conflicts between rasp caps and config
			file and there are no conflicts - hence the value in "config file" is
			returned and no need to check for conflicts again.
		*/
		*pBIframeIndexingSupported = bMpeg2IframeIndexingEnabledInCfgFile;
		
		META_PRINT_1( META_MESSAGE_DEBUG, 
					"MetaRspIsIframeIndexingSupported: *pBIframeIndexingSupported = %s",
					((*pBIframeIndexingSupported == XTRUE)?("XTRUE"):("XFALSE"))); 	
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaRspIsPtsIndexingSupported(XBOOL *pbPtsIndexingSupportedInCfgFile)
{
	META_STATUS			metaStatus;

	metaStatus = META_SUCCESS;

	if (bCapsIsValid == XFALSE)
	{
		META_PRINT_0( META_MESSAGE_WARN, "Driver capabilities not yet queried");
		metaStatus = META_FAILURE;
	}
	else
	{
		/* print capabilities */
		printRaspCaps();

		/* 
			If bCapsIsValid is XTRUE it means RaspHighInit was called and
			RaspCapabilities and RaspPayloadQueueCapabilities are initialized.
			Also, if this API was called it means MetaRaspInit returned SUCCESS
			and we already checked for conflicts between rasp caps and config
			file and there are no conflicts - hence the value in "config file" is
			returned and no need to check for conflicts again.
		*/
		*pbPtsIndexingSupportedInCfgFile = bPtsIndexingEnabledInCfgFile;

		META_PRINT_1( META_MESSAGE_DEBUG, 
					"MetaRspIsPtsIndexingSupported: *pbPtsIndexingSupportedInCfgFile = %s",
					((*pbPtsIndexingSupportedInCfgFile == XTRUE)?("XTRUE"):("XFALSE"))); 	

	}

	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaRspIsTickEventSupported(XBOOL *pBTickEventSupported)
{
	META_STATUS			metaStatus;

	metaStatus = META_SUCCESS;
	
	if (bCapsIsValid == XFALSE)
	{
		META_PRINT_0( META_MESSAGE_WARN, "Driver capabilities not yet queried");
		metaStatus = META_FAILURE;
	}
	else
	{
		if ((RaspCapabilities.supported_events & COMMON_INTERNAL_RASP_TICK) == COMMON_INTERNAL_RASP_TICK)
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

/*===========================================================================*/
META_STATUS MetaRaspSetRaspInvalidPktNum (XI64 *varToSet)
{
	if (varToSet != NULL)
	{
		*varToSet = metaRaspInvalidPktNumVal;
		return(META_SUCCESS);
	}
	else
	{
		return(META_FAILURE);
	}
}

/*===========================================================================*/
XBOOL MetaRaspTestRaspInvalidPktNum	(XI64 *varToTest)
{
	if (XI64Equal(varToTest, &metaRaspInvalidPktNumVal))
    {
		return(XTRUE);
	}
	else
	{
		return(XFALSE);
	}
}

/*===========================================================================*/
META_STATUS MetaRaspSetEsPesIndexingMode  (XBOOL              bSetEsPesIndexingMode)
{

	META_STATUS metaStatus;

	if ( (RaspCapabilities.tp_payload_indexing == XFALSE) && (bSetEsPesIndexingMode == XTRUE))
	{
		META_PRINT_0(META_MESSAGE_ERROR,
						"Conflict between rasp capablities and bSetEsPesIndexingMode"
						"Rasp does not support TP Payload Indexing "
						"but bSetEsPesIndexingMode is set to XTRUE"); 
		metaStatus = META_FAILURE;
	}
	else
	{
		bMpeg2IframeIndexingEnabledInCfgFile = bSetEsPesIndexingMode;
		bPtsIndexingEnabledInCfgFile = bSetEsPesIndexingMode;
		META_PRINT_1(META_MESSAGE_DEBUG,
						"MetaRaspSetEsPesIndexingMode: "
						"PES_INDEXING mode has changed to %s",
						(bSetEsPesIndexingMode == XTRUE) ? "XTRUE" : "XFALSE"); 
		metaStatus = META_SUCCESS;
	}

	return (metaStatus);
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
	META_STATUS						metaStatus;
	XSTATUS							raspStatus;
	RASP_CONTEXT				   *pContext;
	RASP_HIGH_CONTEXT				raspHighConHandle;
	META_TRANSPORT_STREAM_TYPE		tsType;
	META_ENCODING_STREAM_TYPE		encType;
	RASP_ENCODING_STREAM_TYPE		raspEncType;
	META_STREAM_PROPERTIES          properties;
	XBOOL							needStartStopSem = XFALSE;
	RASP_TS_MODE				    rspTsMode;
	MASTER_CONTEXT_INFO				masterConInfo;
	int								i;
	XBOOL							bTickEventSupported;
	XULONG							eventMask;
	RASP_INDEXER_EVENT_TYPE			eventType;


	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(src_url);
	bTickEventSupported = XFALSE;
	eventMask = 0;
	/* relevant fot payload queue (mpeg2 clear)*/
	raspEncType = RASP_ENCODING_STREAM_UNDEF;

	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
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

	META_PRINT_2  (moduleDebug, "meta_rsp startRecordNotify (con=%#x, xcon=%u) ...",
				  masterConHandle,
				  connectionHandle);

	if( (metaStatus=MetaMwGetTransportStreamType (masterConHandle, &tsType)) != META_SUCCESS ||
					(tsType == META_TRANSPORT_STREAM_UNDEF))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_rsp startRecordNotify: Transport Stream unknown!");
		return;
	}

	if(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
	    if( (metaStatus=MetaMwGetEncodingStreamType (masterConHandle, &encType)) != META_SUCCESS ||
					    (encType == META_ENCODING_STREAM_UNDEF))
	    {
		    META_PRINT_0  (META_MESSAGE_FATAL, "meta_rsp startRecordNotify: Encoding Stream unknown!");
		    return;
	    }

	    if( (metaStatus=MetaMwGetStreamProperties (masterConHandle, &properties)) != META_SUCCESS)
	    {
		    META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp startRecordNotify : MetaMwGetStreamProperties returned status = %u.",
			    metaStatus);
		    return;
	    }

		if ((metaStatus = getRaspEncType(encType, &raspEncType)) != META_SUCCESS)
		{
			META_PRINT_0  (META_MESSAGE_FATAL, "meta_rsp startRecordNotify: getRaspEncType failed");
			return;
		}
	}

	/*
	  Get an available RASP Context Descriptor, returning error if none.
	 */				   
	if ((metaStatus = getContextByConMeta(connectionHandle, masterConHandle, &pContext)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp startRecordNotify can't allocate Context %#x!",
					  masterConHandle);
		return;
	}
	
	/*
	  Now set up the RASP Context for this Recording.
	*/
	pContext->firstUsedEntryInTpHeaderQueue 		= 0;
	pContext->firstUsedEntryInTpPayloadQueue		= 0;
	pContext->firstAvailableEntryInTpHeaderQueue	= 0;
	pContext->firstAvailableEntryInTpPayloadQueue	= 0;
	pContext->bReorderingNeeded					= XFALSE; 
	MetaUtlSetInvalidUI64(&pContext->lastTpHeaderEventPacket);
	MetaUtlSetInvalidUI64(&pContext->lastTpPayloadEventPacket);
	MetaUtlSetInvalidUI64(&pContext->lastTpHeaderEventTime);
	MetaUtlSetInvalidUI64(&pContext->lastTpPayloadEventTime);
	MetaUtlSetInvalidUI64(&pContext->tpHeaderAccumulatedTime);
	MetaUtlSetInvalidUI64(&pContext->tpPayloadAccumulatedTime);
	pContext->tpHeaderTicksAtAccumulated			= 0;
	pContext->tpPayloadTicksAtAccumulated			= 0;
	pContext->maxIntervalPackets					= 0;
	pContext->maxIntervalTicks						= 0;
	pContext->lastTpHeaderTicks 					= 0;
	pContext->lastTpPayloadTicks					= 0;

	for (i=0; i<MAX_EVENTS_IN_REORDERING_QUEUE; i++)
	{
		MetaUtlSetInvalidUI64(&pContext->tpHeaderReorderingQueue[i].time);
		MetaUtlSetInvalidUI64(&pContext->tpHeaderReorderingQueue[i].packetNumber);
		MetaUtlSetInvalidUI64(&pContext->tpPayloadReorderingQueue[i].time);
		MetaUtlSetInvalidUI64(&pContext->tpPayloadReorderingQueue[i].packetNumber);
	}

	META_PRINT_2  (moduleDebug, "meta_rsp startRecordNotify: call to get a rasp handle xCon = %u, mdi con = %#x.",
					  connectionHandle,
					  masterConHandle);

	if ((metaStatus = MetaRaspGetRaspHighConHandle (connectionHandle, masterConHandle, needStartStopSem,&raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp startRecordNotify can't get the rasp high context handle %#x!",
					  masterConHandle);
		return;
	}
	
	META_PRINT_1  (moduleDebug, "meta_rsp startRecordNotify: got a rasp handle - rasp con = %#x.",
					  raspHighConHandle);

	/*
	  Set filter for PCRs, if we want to test this.
	 */
#ifdef PCR_EVENT_TEST
	if (((metaStatus = MetaMwGetPid(masterConHandle, META_PCR_PID, &pContext->pcrPid)) == META_SUCCESS) &&
		(pContext->pcrPid != META_INVALID_PID))
	{
		META_PRINT_1  (moduleDebug, "meta_rsp startRecordNotify: PCR PID %u.",
					  pContext->pcrPid);
		raspStatus = RaspAddPidFilter(raspHighConHandle, 
									  pContext->pcrPid, 
									  COMMON_PCR_FLAG, 
									  RASP_EVENT_TYPE);
		if (raspStatus != XSTATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp startRecordNotify: RaspAddPidFilter for PCR PID returned status = %u!",
						  raspStatus);
			return;
		}
	}
#else
	pContext->pcrPid = META_INVALID_PID;
#endif
	pContext->pcrEvents = 0;

	/*
	  Start RASP processing
	 */

	if(tsType == META_TRANSPORT_STREAM_MPEG2)
	{
		rspTsMode = RASP_TS_MODE_MPEG2;
	}
	else
	{
		rspTsMode = RASP_TS_MODE_DSS;
	}

	/*	Define the events that we want to receive	*/
	eventMask = COMMON_FIRST_RECORDED_PACKET;

	/*	we don't want to overload the system with tick events as well in case
		we have es_pes indexing. 
		We'll add tick events to mask only in case there is no es_pes indexing and 
		rasp supports internal tick.
	*/

	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType)) /* if Broadcast download - no need to receive Rasp ticks, only the first recorded packet */
	{
		metaStatus = MetaRspIsTickEventSupported(&bTickEventSupported);
		if (bTickEventSupported)
		{
			eventMask |= COMMON_INTERNAL_RASP_TICK;
		}
	}	
	
    if(		(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		&&	(tsType == META_TRANSPORT_STREAM_MPEG2)
		&&	(encType == META_ENCODING_STREAM_MPEG2)
		&&	(properties == META_STREAM_PROPERTIES_ALWAYS_CLEAR)) 
    {
	    eventType = INDEXER_EVENT_TYPE;
    }
    else
    {
	    eventType = RASP_EVENT_TYPE;
    }

	raspStatus = RaspStart(raspHighConHandle, 
						   eventMask, 
						   eventType, 
						   rspTsMode,
						   raspEncType);
	
	if (raspStatus != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "RaspStart returned status %u", raspStatus);
		return;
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
	XSTATUS					raspStatus;
	RASP_CONTEXT		   *pContext;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_STATUS				metaStatus;
	META_TIME				invalid64;

	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
										XTRUE, 
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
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

	META_PRINT_1  (moduleDebug, "meta_rsp stopRecordNotify (con=%#x) ...",
				  masterConHandle);

	/*
	  Get the RASP Descriptor for the Context.
	 */
	if (	(getContextByMeta(masterConHandle, &pContext) != META_SUCCESS) 
		||	(pContext->masterConHandle != masterConHandle))
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp stopRecordNotify can't find Context %#x!",
					  masterConHandle);
		return;
	}

#ifdef PCR_EVENT_TEST
	if (pContext->pcrPid != META_INVALID_PID)
	{
		raspStatus = RaspRemovePidFilter(pContext->raspHighConHandle, 
										 pContext->pcrPid, 
										 COMMON_PCR_FLAG, 
										 RASP_EVENT_TYPE);
		if (raspStatus != XSTATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp stopRecordNotify: RaspRemovePidFilter for PCR PID returned status = %u!",
						  raspStatus);
			return;
		}
	}
#endif

	/*
	  Stop RASP processing for the Connection, after acquiring the Start/Stop
	  semaphore (which will be released by resetContext below).
	 */
	if (MetaUtlAcquireContextSem(META_NULL_HANDLE) != META_SUCCESS)
	{
		return;
	}
	raspStatus = RaspStop(pContext->raspHighConHandle);
	if (raspStatus != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "RaspStop returned status %u.",
					  raspStatus);
		MetaUtlReleaseContextSem(META_NULL_HANDLE);
		return;
	}

	/*
		Release all events from the reordering queue
	*/
	/*
		Sending a time of Invalid will ensure that everything is
		released from the queue since the times of everything will
		be much smaller than the invalid.
	*/
	MetaUtlSetInvalidUI64(&invalid64);
	
	raspReleaseOrderedEventsByTime(pContext, invalid64);	


	/*
	  Detach from the Context.  If resetContext hasn't yet released the
	  Start/Stop semaphore, this will block on it.
	 */
	MetaRecordDetach(pContext->masterConHandle);

	META_PRINT_3  (moduleDebug, "meta_rsp stopRecordNotify call to release the rasp handle - rasp con=%#x, xCon = %u, mdi con = %#x ...",
				  pContext->raspHighConHandle,
				  pContext->connectionHandle,
				  pContext->masterConHandle);

	if (MetaRaspRelRaspHighConHandle (pContext->raspHighConHandle) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp stopRecordNotify failed to release the rasp high context of MDI con = %#x!",
					  masterConHandle);
		return;
	}

	return;
}

/******************************************************************************
 *
 * commonRaspEventValidation -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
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
static void commonRaspEventValidation	(RASP_CONTEXT			   *pContext,
												META_TIME					*pThisAccumulatedTime,
												META_TIME					*pOtherAccumulatedTime,
												META_PACKET_NUM 			currentEventPacket,
												XULONG						currentEventTicks,											
												META_PACKET_NUM 			*pThisLastEventPacket,
												META_TIME					*pThisLastEventTime,
												XULONG					   *pThisTicksAtAccumulated,
												XULONG						*pThisLastTicks,
												XBOOL						*pbIsFirstRecordedPkt
												)

{
	META_TIME					lastEventTime;
	XULONG						ticksSinceAccumulated;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	*pbIsFirstRecordedPkt	= XFALSE;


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
		XI64SetLong(pThisLastEventPacket, 0, 0);
		XI64SetLong(pThisLastEventTime, 0, 0);
		NDS_OS_Exit_Critical();
		XI64SetLong(pThisAccumulatedTime, 0, 0);
		*pThisTicksAtAccumulated		= currentEventTicks;
		pContext->maxIntervalPackets	= 0;
		pContext->maxIntervalTicks		= 0;
		/*
			The following is used to determine when to notify about RecordRunning.
			This should be done only when the first rasp packet is received, regardless
			of which queue it came from.
		*/
		if (MetaUtlTestInvalidUI64(pOtherAccumulatedTime))
		{
			*pbIsFirstRecordedPkt	= XTRUE;
		}
	}

	/*
	  If this isn't the first event in the recording, update fields.
	 */
	else
	{
		/*
		  If either the packet number or the time is out of order, aborting.
		 */
		if (validateEvent(pContext, &currentEventPacket, &currentEventTicks, pThisLastEventPacket, pThisLastTicks) == META_FAILURE)
		{
			return;
		}

		/*
		  Compute the number of ticks since the last whole second.  If it's more
		  than a second, we'll adjust the counters accordingly.
		 */
		ticksSinceAccumulated = currentEventTicks - *pThisTicksAtAccumulated;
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
			XI64Add(pThisAccumulatedTime, pThisAccumulatedTime, &msecPerSecond64);
			ticksSinceAccumulated = ticksSinceAccumulated % raspTicksPerSecond;
			/*
			  Now set ticksAtAccumulated to be consistent with the RASP timer
			  and ticksSinceAccumulated.
			 */
			*pThisTicksAtAccumulated = currentEventTicks - ticksSinceAccumulated;
		}
		/*
		  Now use the accumulated whole seconds, plus the time since then, to
		  compute the time of the event.
		 */
		XI64SetLong(&lastEventTime, 0, ticksSinceAccumulated);
		XI64Mul(&lastEventTime, &lastEventTime, &msecPerSecond64);
		XI64Div(&lastEventTime, &lastEventTime, &raspTicksPerSecond64);
		XI64Add(&lastEventTime, &lastEventTime, pThisAccumulatedTime);
		
	}

	NDS_OS_Enter_Critical();
	*pThisLastEventTime 	= lastEventTime;
	*pThisLastEventPacket 	= currentEventPacket;
	NDS_OS_Exit_Critical();
	*pThisLastTicks			= currentEventTicks;

	META_PRINT_5(fullModuleDebug, 
				"(con=%#x, xCon=%#x), current event : time(ms) = %s, pkt = %s ticks = %#x",
				pContext->masterConHandle,
				pContext->connectionHandle,
				MetaUtlXi64ToHex(*pThisLastEventTime,hex64Buffer),
				MetaUtlXi64ToHex(*pThisLastEventPacket,hex64Buffer2),
				currentEventTicks);

}

/******************************************************************************
 *
 * commonRaspEventLastPacketValidation -- 
 *
 * INPUTS
 *		pContext
 *		pThisLastEventPacket
 *		pThisLastEventTime
 *		
 *		
 *		
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void commonRaspEventLastPacketValidation	(RASP_CONTEXT			   *pContext,
												META_PACKET_NUM				*pThisLastEventPacket,
												META_TIME					*pThisLastEventTime)
{
	META_FN_LAST_UNREPORTED_PTS_NOTIFY	   *pfnNotifyFunction;
	int							ptsValueWasReturned;
	META_PTS					lastUnreportedPts;
	META_ENTRY_TYPE				entryType;
#ifndef META_NON_DEBUG
	XLONG						high64;
	XULONG						low64;
	META_HEX64					hex64Buffer;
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

	META_PRINT_2(
		META_MESSAGE_WARN,
		"Milestone : (con=%#x, xCon=%u)last event before stop",
				  pContext->masterConHandle,
		pContext->connectionHandle);
#ifndef META_NON_DEBUG		
	XI64GetLong(pThisLastEventTime, &high64, &low64); 
#endif
	META_PRINT_2(
		META_MESSAGE_WARN,
		"Milestone : last event before stop: time(ms) = %08x_%08x",
		high64,
		low64);
#ifndef META_NON_DEBUG
	XI64GetLong(pThisLastEventPacket, &high64, &low64); 
#endif
	META_PRINT_2(
		META_MESSAGE_WARN,
		"Milestone : last event before stop: packet = %08x_%08x",
		high64,
		low64);
	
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
		META_PRINT_2  (	META_MESSAGE_ERROR, 
				"commonRaspEventLastPacketValidation(con=%#x, xCon=%u): "
				"got more than one last unreported PTS",
				pContext->masterConHandle,
				pContext->connectionHandle);
		MetaUtlSetInvalidUI64(&lastUnreportedPts);

	}
	else if (ptsValueWasReturned == 0)
	{
		META_PRINT_2  (	META_MESSAGE_WARN, 
				"commonRaspEventLastPacketValidation(con=%#x, xCon=%u): "
				"No last unreported PTS",
				pContext->masterConHandle,
				pContext->connectionHandle);
		MetaUtlSetInvalidUI64(&lastUnreportedPts);

	}
	else if (	(ptsValueWasReturned == 1)
		&&	(!MetaUtlTestInvalidUI64(&lastUnreportedPts))
		)
	{
		META_PRINT_3( moduleDebug, 
				"commonRaspEventLastPacketValidation(con=%#x, xCon=%u): "
				"last unreported PTS value = %s",
				pContext->masterConHandle,
				pContext->connectionHandle,
				MetaUtlXi64ToHex(lastUnreportedPts,hex64Buffer));
		entryType |= META_ENTRY_TYPE_PTS;
	}

	if (MetaIndexRecordEntry (pContext->masterConHandle,
							  *pThisLastEventTime,
							  *pThisLastEventPacket,
							  entryType,
							  0,
							  lastUnreportedPts) != META_SUCCESS)
	{
		META_PRINT_2  (
			META_MESSAGE_ERROR, 
			"commonRaspEventLastPacketValidation(con=%#x, xCon=%u): failed to record the last event.",
			pContext->masterConHandle,
			pContext->connectionHandle);
	}

}




/******************************************************************************
 *
 * raspEventNotify -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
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
static void raspEventNotify	(RASP_HIGH_CONTEXT			    raspHighConHandle,
							 const COMMON_RASP_EVENT	   *pRaspEvent,
							 const XUCHAR		           *pPacketPayload,
							 unsigned int			        payloadLength,
							 XBOOL							isLastEvent)
{
	RASP_CONTEXT				*pContext;
	META_RASP_EVENT				metaRaspEvent;
	MASTER_CONTEXT_INFO     	masterConInfo;
	XULONG					   	*pThisTicksAtAccumulated;
	META_TIME					*pThisAccumulatedTime;
	META_TIME					*pOtherAccumulatedTime;
	META_TIME					*pThisLastEventTime;
	META_PACKET_NUM				*pThisLastEventPacket;
	XULONG						*pThisLastTicks;
	XBOOL						bIsFirstRecordedPkt;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
#endif

	META_PRINT_1( fullModuleDebug, "rasp con=%#x ...",
				  raspHighConHandle);

	if (getContextByRaspHigh(raspHighConHandle, &pContext) != META_SUCCESS)
	{
		return;
	}
	
	META_PRINT_3( fullModuleDebug, "rasp con=%#x, xCon = %u, mdi con = %u.",
				  pContext->raspHighConHandle,
				  pContext->connectionHandle,
				  pContext->masterConHandle);

	META_PRINT_4( fullModuleDebug, "Header Queue Event: event_descriptor=%#x, pid=%#x, pkt=%s, timer=%#x",
				pRaspEvent->event_descriptor,
				pRaspEvent->pid,
				MetaUtlXi64ToHex(pRaspEvent->packet_number, hex64Buffer),
				pRaspEvent->timer);

	pThisAccumulatedTime = &(pContext->tpHeaderAccumulatedTime);
	pOtherAccumulatedTime = &(pContext->tpPayloadAccumulatedTime);

	pThisLastEventTime = &(pContext->lastTpHeaderEventTime);
	pThisLastEventPacket = &(pContext->lastTpHeaderEventPacket);

	pThisLastTicks = &(pContext->lastTpHeaderTicks);
	pThisTicksAtAccumulated = &(pContext->tpHeaderTicksAtAccumulated);

	commonRaspEventValidation(pContext,
							pThisAccumulatedTime,
							pOtherAccumulatedTime,
							pRaspEvent->packet_number,
							pRaspEvent->timer,
							pThisLastEventPacket,
							pThisLastEventTime,
							pThisTicksAtAccumulated,
							pThisLastTicks,
							&bIsFirstRecordedPkt
							);

	if (isLastEvent == XFALSE)
	{
		/*
			Build event 
		 */

		metaRaspEvent.packetNumber		= pRaspEvent->packet_number;
		metaRaspEvent.time				= *pThisLastEventTime;
		metaRaspEvent.eventDescriptor	= pRaspEvent->event_descriptor;
		metaRaspEvent.pid				= pRaspEvent->pid;
		metaRaspEvent.pcr32				= pRaspEvent->PCR;
		metaRaspEvent.pPacketPayload	= pPacketPayload;
		metaRaspEvent.payloadLength		= payloadLength;
		metaRaspEvent.event_type    = pRaspEvent->event_type;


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
	else
	{
		/*
		Get Master Context Info, returning failure on error.
		*/
		if (MetaUtlGetMasterContextInfo(pContext->masterConHandle, XTRUE, &masterConInfo) != META_SUCCESS)
		{
			return;
		}

		if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		{
			commonRaspEventLastPacketValidation(pContext,
												pThisLastEventPacket,
												pThisLastEventTime);
		}
	}
}




/******************************************************************************
 *
 * raspPayloadQueueEventNotify -- RASP Low Level Event notification function
 *
 * This function is called, by the RASP High Level component, with an event that
 * the RASP Low Level Driver has reported in a stream being recorded.
 *
 * INPUTS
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
static void raspPayloadQueueEventNotify (
								RASP_HIGH_CONTEXT				raspHighConHandle,
								const COMMON_RASP_PAYLOAD_EVENT		*pRaspPayloadQueueEvent,
								XBOOL							isLastEvent)
{
	RASP_CONTEXT			   		*pContext;
	META_RASP_PAYLOAD_QUEUE_EVENT	metaRaspPayloadQueueEvent;
	XULONG					   		*pThisTicksAtAccumulated;
	META_TIME						*pThisAccumulatedTime;
	META_TIME						*pOtherAccumulatedTime;
	META_TIME						*pThisLastEventTime;
	META_PACKET_NUM 				*pThisLastEventPacket;
	XULONG							*pThisLastTicks;
	XBOOL							bIsFirstRecordedPkt;
#ifndef META_NON_DEBUG
	META_HEX64						hex64Buffer;
	META_HEX64						hex64Buffer2;
#endif
		


	META_PRINT_1( fullModuleDebug, "rasp con=%u ...",
				  raspHighConHandle);

	if (getContextByRaspHigh(raspHighConHandle, &pContext) != META_SUCCESS)
	{
		return;
	}
	
	META_PRINT_3( fullModuleDebug, "rasp con=%#x, xCon = %u, mdi con = %u.",
				  pContext->raspHighConHandle,
				  pContext->connectionHandle,
				  pContext->masterConHandle);

	META_PRINT_6( fullModuleDebug, "Payload Queue Event: pesEventDescriptor=%#x, esEventDescriptor=%#x, pid=%#x, pkt=%s, pts=%s, timer=%#x",
					pRaspPayloadQueueEvent->pesEventDescriptor,
					pRaspPayloadQueueEvent->esEventDescriptor,
				  	pRaspPayloadQueueEvent->pid,
					MetaUtlXi64ToHex(pRaspPayloadQueueEvent->packet_number, hex64Buffer),
					MetaUtlXi64ToHex(pRaspPayloadQueueEvent->pts, hex64Buffer2),
					pRaspPayloadQueueEvent->timer);

	pThisAccumulatedTime = &(pContext->tpPayloadAccumulatedTime);
	pOtherAccumulatedTime = &(pContext->tpHeaderAccumulatedTime);

	pThisLastEventTime = &(pContext->lastTpPayloadEventTime);
	pThisLastEventPacket = &(pContext->lastTpPayloadEventPacket);

	pThisLastTicks = &(pContext->lastTpPayloadTicks);
	pThisTicksAtAccumulated = &(pContext->tpPayloadTicksAtAccumulated);

	commonRaspEventValidation(pContext,
							pThisAccumulatedTime,
							pOtherAccumulatedTime,
							pRaspPayloadQueueEvent->packet_number,
							pRaspPayloadQueueEvent->timer,
							pThisLastEventPacket,
							pThisLastEventTime,
							pThisTicksAtAccumulated,
							pThisLastTicks,
							&bIsFirstRecordedPkt
							);
	
	if (isLastEvent == XFALSE)
	{
		/* 
			Build event 
		*/
		metaRaspPayloadQueueEvent.packetNumber			= pRaspPayloadQueueEvent->packet_number;
		metaRaspPayloadQueueEvent.time					= *pThisLastEventTime;
		metaRaspPayloadQueueEvent.pesEventDescriptor	= pRaspPayloadQueueEvent->pesEventDescriptor;
		metaRaspPayloadQueueEvent.esEventDescriptor		= pRaspPayloadQueueEvent->esEventDescriptor;
		metaRaspPayloadQueueEvent.pid					= (XUSHORT)pRaspPayloadQueueEvent->pid;
		/*	pts is only valid in case RASP_PAYLOAD_PES_EVENT_PTS bit is set 
			in the pesEventDescriptor field	*/ 
		if(!(pRaspPayloadQueueEvent->pesEventDescriptor & RASP_PAYLOAD_PES_EVENT_PTS))
		{
			MetaUtlSetInvalidUI64(&metaRaspPayloadQueueEvent.pts );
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
	else
	{
		commonRaspEventLastPacketValidation(pContext,
											pThisLastEventPacket,
											pThisLastEventTime);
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
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_1( fullModuleDebug, "rasp con=%u ...",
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
		META_PRINT_5( META_MESSAGE_WARN, "(con=%#x, xCon=%#x), Header Queue is full "
					"Discarding current event : time(ms) = %s, pkt = %s desc=%#x).",
					  pContext->masterConHandle,
					  pContext->connectionHandle,
					  MetaUtlXi64ToHex(pMetaRaspEvent->time,hex64Buffer),
					  MetaUtlXi64ToHex(pMetaRaspEvent->packetNumber,hex64Buffer2),
					  pMetaRaspEvent->eventDescriptor);
		return;
	}


	META_PRINT_4( fullModuleDebug, "Ordering event (con=%#x, xCon=%#x), current event : Header queue, time(ms) = %s, pkt = %s).",
				  pContext->masterConHandle,
				  pContext->connectionHandle,
				  MetaUtlXi64ToHex(pMetaRaspEvent->time,hex64Buffer),
				  MetaUtlXi64ToHex(pMetaRaspEvent->packetNumber,hex64Buffer2));


	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].packetNumber	= pMetaRaspEvent->packetNumber;
	pContext->tpHeaderReorderingQueue[pContext->firstAvailableEntryInTpHeaderQueue].time			= pMetaRaspEvent->time;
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
									pMetaRaspEvent->time,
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
static void raspOrderPayloadQueueEvent	(RASP_CONTEXT			   *pContext,
							 	META_RASP_PAYLOAD_QUEUE_EVENT	   			*pMetaRaspPayloadQueueEvent)
{
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_1( fullModuleDebug, "rasp con=%u ...",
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
		META_PRINT_6( META_MESSAGE_WARN, "(con=%#x, xCon=%#x), Payload Queue is full "
					"Discarding current event : time(ms) = %s, pkt = %s pes desc=%#x es desc = %#x).",
					  pContext->masterConHandle,
					  pContext->connectionHandle,
					  MetaUtlXi64ToHex(pMetaRaspPayloadQueueEvent->time,hex64Buffer),
					  MetaUtlXi64ToHex(pMetaRaspPayloadQueueEvent->packetNumber,hex64Buffer2),
					  pMetaRaspPayloadQueueEvent->pesEventDescriptor,
					  pMetaRaspPayloadQueueEvent->esEventDescriptor);
		return;
	}


	META_PRINT_4( fullModuleDebug, "Ordering event (con=%#x, xCon=%#x), current event : Payload queue, time(ms) = %s, pkt = %s).",
				  pContext->masterConHandle,
				  pContext->connectionHandle,
				  MetaUtlXi64ToHex(pMetaRaspPayloadQueueEvent->time,hex64Buffer),
				  MetaUtlXi64ToHex(pMetaRaspPayloadQueueEvent->packetNumber,hex64Buffer2));


	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].packetNumber			= pMetaRaspPayloadQueueEvent->packetNumber;
	pContext->tpPayloadReorderingQueue[pContext->firstAvailableEntryInTpPayloadQueue].time					= pMetaRaspPayloadQueueEvent->time;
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
									pMetaRaspPayloadQueueEvent->time,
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
	META_RASP_EVENT			   			*pHeaderQueueFirstUsedEntry;
	META_RASP_PAYLOAD_QUEUE_EVENT		*pPayloadQueueFirstUsedEntry;
	META_TIME					eventTimeMinus100Milli;
	XI64						oneHundred64;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
#endif

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(eventPkt);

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
	

	META_PRINT_4( fullModuleDebug, "Header queue time(ms) = %s, pkt = %s; Payload queue time(ms) = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->time,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->time,hex64Buffer3),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));	


	META_PRINT_3(fullModuleDebug, "eventTimeMinus100Milli = %s, this eventTime(ms)=%s, eventPkt=%s",
		MetaUtlXi64ToHex(eventTimeMinus100Milli, hex64Buffer),
			MetaUtlXi64ToHex(eventTime,hex64Buffer2),
			MetaUtlXi64ToHex(eventPkt,hex64Buffer3));


	while( 		XI64GR(&eventTimeMinus100Milli, &(pHeaderQueueFirstUsedEntry->time))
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

		META_PRINT_4( fullModuleDebug, "Header queue time(ms) = %s, pkt = %s; Payload queue time(ms) = %s, pkt = %s).",
				MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->time,hex64Buffer),
				MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
				MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->time,hex64Buffer3),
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
		MetaUtlSetInvalidUI64(&(pHeaderQueueFirstUsedEntry->time));
		MetaUtlSetInvalidUI64(&(pHeaderQueueFirstUsedEntry->packetNumber));

		/* increment First Used Entry, wrapping around if necessary */
		pContext->firstUsedEntryInTpHeaderQueue = (pContext->firstUsedEntryInTpHeaderQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE; 
		pHeaderQueueFirstUsedEntry = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
	}

	META_PRINT_4( fullModuleDebug, "No More Events to release from queue: Header queue time(ms) = %s, pkt = %s; Payload queue time(ms) = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->time,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->time,hex64Buffer3),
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
	META_RASP_EVENT			   			*pHeaderQueueFirstUsedEntry;
	META_RASP_PAYLOAD_QUEUE_EVENT		*pPayloadQueueFirstUsedEntry;
	META_TIME					eventTimeMinus100Milli;
	XI64						oneHundred64;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
#endif

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(eventPkt);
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


	META_PRINT_4( fullModuleDebug, "Header queue time(ms) = %s, pkt = %s; Payload queue time(ms) = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->time,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->time,hex64Buffer3),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->packetNumber,hex64Buffer4));	


	META_PRINT_3(fullModuleDebug, "eventTimeMinus100Milli = %s, this eventTime(ms)=%s, eventPkt=%s",
		MetaUtlXi64ToHex(eventTimeMinus100Milli, hex64Buffer),
			MetaUtlXi64ToHex(eventTime,hex64Buffer2),
			MetaUtlXi64ToHex(eventPkt,hex64Buffer3));

	
	while( 		XI64GR(&eventTimeMinus100Milli, &(pPayloadQueueFirstUsedEntry->time))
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

		META_PRINT_4( fullModuleDebug, "Header queue time(ms) = %s, pkt = %s; Payload queue time(ms) = %s, pkt = %s ).",
				MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->time,hex64Buffer),
				MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
				MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->time,hex64Buffer3),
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
		MetaUtlSetInvalidUI64(&(pPayloadQueueFirstUsedEntry->time));
		MetaUtlSetInvalidUI64(&(pPayloadQueueFirstUsedEntry->packetNumber));

		/* increment First Used Entry, wrapping around if necessary */
		pContext->firstUsedEntryInTpPayloadQueue = (pContext->firstUsedEntryInTpPayloadQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE; 
		pPayloadQueueFirstUsedEntry = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);
	}

	META_PRINT_4( fullModuleDebug, "No More Events to release from queue: Header queue time(ms) = %s, pkt = %s; Payload queue time(ms) = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->time,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->time,hex64Buffer3),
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
	META_RASP_EVENT			   			*pMetaRaspEventToRelease;
	META_RASP_PAYLOAD_QUEUE_EVENT		*pMetaRaspPayloadQueueEventToRelease;
	META_RASP_EVENT			   			*pHeaderQueueFirstUsedEntry;
	META_RASP_PAYLOAD_QUEUE_EVENT		*pPayloadQueueFirstUsedEntry;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_HEX64					hex64Buffer3;
	META_HEX64					hex64Buffer4;
#endif
	XBOOL						bEventToReleaseIsHeaderEvent;
	XBOOL						bEventToReleaseIsPayloadEvent;

	pMetaRaspEventToRelease = NULL;
	pMetaRaspPayloadQueueEventToRelease = NULL;

	bEventToReleaseIsPayloadEvent = XFALSE;
	bEventToReleaseIsPayloadEvent = XFALSE;

	pHeaderQueueFirstUsedEntry = &(pContext->tpHeaderReorderingQueue[pContext->firstUsedEntryInTpHeaderQueue]);
	pPayloadQueueFirstUsedEntry = &(pContext->tpPayloadReorderingQueue[pContext->firstUsedEntryInTpPayloadQueue]);
	
	META_PRINT_4( fullModuleDebug, "More Events to release from queue: Header queue time(ms) = %s, pkt = %s; Payload queue time(ms) = %s, pkt = %s ).",
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->time,hex64Buffer),
			MetaUtlXi64ToHex(pHeaderQueueFirstUsedEntry->packetNumber,hex64Buffer2),
			MetaUtlXi64ToHex(pPayloadQueueFirstUsedEntry->time,hex64Buffer3),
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
			and then the event in the payload queue. Event if the time of the event in
			payload queue is smaller then the time in the header queue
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
		MetaUtlSetInvalidUI64(&(pMetaRaspEventToRelease->time));
		MetaUtlSetInvalidUI64(&(pMetaRaspEventToRelease->packetNumber));
	}

	if (bEventToReleaseIsPayloadEvent == XTRUE)
	{	
		pMetaRaspPayloadQueueEventToRelease = pPayloadQueueFirstUsedEntry;
		/* increment First Used Entry, wrapping around if necessary */
		pContext->firstUsedEntryInTpPayloadQueue = (pContext->firstUsedEntryInTpPayloadQueue+1)%MAX_EVENTS_IN_REORDERING_QUEUE;

		raspNotifyAboutPayloadQueueEvent(pContext, pMetaRaspPayloadQueueEventToRelease);
		/* Invalidate the entry in the queue so it can be reused */
		MetaUtlSetInvalidUI64(&(pMetaRaspPayloadQueueEventToRelease->time));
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
	META_RASP_EVENT			   		*pMetaRaspEventToRelease;
	META_RASP_PAYLOAD_QUEUE_EVENT	*pMetaRaspPayloadQueueEventToRelease;
	META_RASP_EVENT					*pEventIteratorHeaderQueue;
	META_RASP_PAYLOAD_QUEUE_EVENT	*pEventIteratorPayloadQueue;
	META_TIME						eventTimeMinus100Milli;
	XI64							oneHundred64;
	XBOOL							bEventToReleaseIsHeaderEvent;
	

	pMetaRaspEventToRelease = NULL;
	pMetaRaspPayloadQueueEventToRelease = NULL;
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
	while( 		XI64GR(&eventTimeMinus100Milli, &(pEventIteratorHeaderQueue->time))
			||	XI64GR(&eventTimeMinus100Milli, &(pEventIteratorPayloadQueue->time))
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
			MetaUtlSetInvalidUI64(&(pMetaRaspEventToRelease->time));
			MetaUtlSetInvalidUI64(&(pMetaRaspEventToRelease->packetNumber));
		}
		else
		{	
			raspNotifyAboutPayloadQueueEvent(pContext, pMetaRaspPayloadQueueEventToRelease);
			/* Invalidate the entry in the queue so it can be reused */
			MetaUtlSetInvalidUI64(&(pMetaRaspPayloadQueueEventToRelease->time));
			MetaUtlSetInvalidUI64(&(pMetaRaspPayloadQueueEventToRelease->packetNumber));
		}
	
	}
}

/******************************************************************************
*
* checkForPeriodicalTime -- Check if there are notification that needs to be called
* in case their requested time has passed and call relevant notifications
*
*
* INPUTS
*		pContext				rasp connection for the recording
*		pEventToNotifyAbout		-> event received from the RASP Low Level
*
* OUTPUTS
*		none
*
******************************************************************************/
static void checkForPeriodicalTime	(RASP_CONTEXT				*pContext,
									 META_RASP_EVENT			*pEventToNotifyAbout)
{
	META_TIME							reqPeriodicalTime;
	META_TIME							DeltaFromLastSavedTime;
	int									i;
	META_FN_PERIODICAL_TIME_NOTIFY	   *pfnNotifyFunction;
	META_PERIODICAL_TIME				periodicalData;
#ifndef META_NON_DEBUG
	META_HEX64							hex64Buffer;
	META_HEX64							hex64Buffer2;
#endif

	periodicalData.packetNumber = pEventToNotifyAbout->packetNumber;
	periodicalData.time = pEventToNotifyAbout->time;

	if (pContext->bFirstPeriodicalTimeSaved == XFALSE)
	{
		/*	First event arrived - call all notifications which registered to get periodical
			time updates for this specific recording */
		for (i=0; i<numPeriodicalTimeNotifyFuncs; i++)
		{
			XI64Set(&pContext->aLastSavedPeriodicalTime[i],&pEventToNotifyAbout->time);

			pfnNotifyFunction = &aPeriodicalTimeNotifyFuncs[i].fnPeriodicalTimeNotify;
			(**pfnNotifyFunction) (pContext->masterConHandle, &periodicalData);
		}

		pContext->bFirstPeriodicalTimeSaved = XTRUE;

		META_PRINT_3  (	moduleDebug, 
						"checkForPeriodicalTime(con=%#x), saved first periodical time: time(ms)=%s, pkt=%s)",
						pContext->masterConHandle,
						MetaUtlXi64ToHex(pEventToNotifyAbout->time, hex64Buffer),
						MetaUtlXi64ToHex(pEventToNotifyAbout->packetNumber, hex64Buffer2));
	}
	else
	{
		for (i=0; i<numPeriodicalTimeNotifyFuncs; i++)
		{
			if (XI64GR(&pEventToNotifyAbout->time, &pContext->aLastSavedPeriodicalTime[i]))
			{
				XI64SetLong(&reqPeriodicalTime, 0, aPeriodicalTimeNotifyFuncs[i].requestedTime);
				XI64Sub(&DeltaFromLastSavedTime, &pEventToNotifyAbout->time, &pContext->aLastSavedPeriodicalTime[i]);

				/*	Save the new event time if the time passed since the last saved event 
					is bigger than the requested periodical time.	*/
				if (XI64GE(&DeltaFromLastSavedTime, &reqPeriodicalTime))
				{
					XI64Set(&pContext->aLastSavedPeriodicalTime[i],&pEventToNotifyAbout->time);

					pfnNotifyFunction = &aPeriodicalTimeNotifyFuncs[i].fnPeriodicalTimeNotify;
					(**pfnNotifyFunction) (pContext->masterConHandle, &periodicalData);

					META_PRINT_3  (	fullModuleDebug, 
									"checkForPeriodicalTime(con=%#x), notified on periodical time: time(ms)=%s, pkt=%s)",
									pContext->masterConHandle,
									MetaUtlXi64ToHex(pEventToNotifyAbout->time, hex64Buffer),
									MetaUtlXi64ToHex(pEventToNotifyAbout->packetNumber, hex64Buffer2));
				}
			}
			else
			{
				if (XI64Equal(&pEventToNotifyAbout->time, &pContext->aLastSavedPeriodicalTime[i]))
				{
					META_PRINT_2  (	META_MESSAGE_WARN, 
									"savePeriodicalTime (con=%#x): new time equals lastSavedTime: time(ms)=%s",
									pContext->masterConHandle,
									MetaUtlXi64ToHex(pContext->aLastSavedPeriodicalTime[i], hex64Buffer));
				}
				else
				{
					/*	This should not Happen. But since currently we handle an event even 
						if it invalid (commonRaspEventValidation doesn't return a value we handle
						the event - meaning	the event notification will be called).	*/
					META_PRINT_3  (	META_MESSAGE_ERROR, 
									"savePeriodicalTime (con=%#x): new time is SMALLER than lastSavedTime. "
									"lastSavedTime(ms)=%s, currentTime(ms)=%s",
									pContext->masterConHandle,
									MetaUtlXi64ToHex(pContext->aLastSavedPeriodicalTime[i], hex64Buffer),
									MetaUtlXi64ToHex(pEventToNotifyAbout->time, hex64Buffer2));
				}
			}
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
 *		pContext				rasp context
 *		pEventToNotifyAbout		-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspNotifyAboutEvent	(RASP_CONTEXT			   *pContext,
								META_RASP_EVENT			   *pEventToNotifyAbout
							 	)
{
	META_FN_RASP_EVENT_NOT	   *pfnNotifyFunction;
	int							suppressIndexGen;
	META_PTS					invalidPts;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_2( fullModuleDebug, "Notifying about event: time(ms) = %s, pkt = %s; ",
			MetaUtlXi64ToHex(pEventToNotifyAbout->time,hex64Buffer),
			MetaUtlXi64ToHex(pEventToNotifyAbout->packetNumber,hex64Buffer2));

	/*	If there there was at least one registration for getting periodical 
		time notification, call checkForPeriodicalTime */
	if (numPeriodicalTimeNotifyFuncs > 0)
	{
		checkForPeriodicalTime(pContext, pEventToNotifyAbout);
	}
	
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
		MetaUtlSetInvalidUI64(&invalidPts);
		MetaIndexRaspEvent(	pContext->masterConHandle, 
							pEventToNotifyAbout->time, 
							pEventToNotifyAbout->packetNumber,
							invalidPts);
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
 *		raspHighConHandle	rasp connection for the recording
 *		pRaspEvent			-> event received from the RASP Low Level
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspNotifyAboutPayloadQueueEvent	(RASP_CONTEXT			   *pContext,
								META_RASP_PAYLOAD_QUEUE_EVENT			   *pEventToNotifyAbout
							 	)
	{
	META_FN_RASP_PAYLOAD_QUEUE_EVENT_NOT	   *pfnNotifyFunction;
	int							suppressIndexGen;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif

	META_PRINT_2( fullModuleDebug, "Notifying about event: time(ms) = %s, pkt = %s; ",
			MetaUtlXi64ToHex(pEventToNotifyAbout->time,hex64Buffer),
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
							pEventToNotifyAbout->time, 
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
 *		message				a message to be printed
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void raspOtherNotify	(RASP_HIGH_CONTEXT		raspHighConHandle,
							 RHI_NOTIFY_ID			notifyId,
							 const char			   *message,
							 void					*extraInfo)
{
	META_STATUS					metaStatus;
	RASP_CONTEXT			   *pContext;
	int  					    osStatus;
	XI64						zero;

	XDEBUG_DEFINE_FUNC(-)

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(message);
#endif	
	
	metaStatus = META_SUCCESS;
	XI64SetLong(&zero, 0, 0);
	
	META_PRINT_2  (fullModuleDebug, "meta_rsp raspOtherNotify rasp con=%u, notifyID = %u ...",
		raspHighConHandle,
		notifyId);

	switch (notifyId)
	{
	case RHI_STARTED_ID:
		META_PRINT_1  (moduleDebug, "meta_rsp raspOtherNotify rasp con=%#x, Rasp high has started ...",
		raspHighConHandle);

		if ((metaStatus = getContextByRaspHigh(raspHighConHandle, &pContext)) == META_SUCCESS)
		{
			/* The extraInfo parameter contains info if reordering is needed */
			pContext->bReorderingNeeded = ((RASP_ADDITIONAL_INFO_FOR_CALLBACK *)extraInfo)->bIsReorderingNeeded;

			metaStatus = MetaReportRecordStarted(pContext->masterConHandle);
		}
		break;
	case RHI_CANNOT_STOP:
		META_PRINT_0  (META_MESSAGE_FATAL, "raspOtherNotify : RHI_CANNOT_STOP arrived, treat as stopped.");
	case RHI_STOPPED_ID:
		META_PRINT_1  (moduleDebug, "meta_rsp raspOtherNotify rasp con=%#x, Rasp high has stopped ...",
		raspHighConHandle);

		if ((metaStatus = getContextByRaspHigh(raspHighConHandle, &pContext)) == META_SUCCESS)
		{
			metaStatus = resetContext(pContext);
		}
		break;
	case RHI_INIT_FAILED:
		initStatus = XFALSE;

		osStatus = NDS_OS_ReleaseSemaphore(semInit);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_FATAL,
						  "raspOtherNotify (RHI_INIT_FAILED): NDS_OS_ReleaseSemaphore returned status %d!",
						   osStatus);
			metaStatus = META_FAIL_RTOS;
		}


		break;
	case RHI_INIT_SUCCEED:
		initStatus = XTRUE;

		osStatus = NDS_OS_ReleaseSemaphore(semInit);
		if (osStatus != NDS_OS_STATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_FATAL,
						  "raspOtherNotify (RHI_INIT_SUCCEED): NDS_OS_ReleaseSemaphore returned status %d!",
						   osStatus);
			metaStatus = META_FAIL_RTOS;
		}

		break;
	case RHI_WHAT_MSG:
		META_RASP_PRINT_1 (META_MESSAGE_REQUIRED, "%s", message);
		break;
	case RHI_FATAL_MSG:
		META_RASP_PRINT_1 (META_MESSAGE_FATAL, "%s", message);
		break;
	case RHI_ERROR_MSG:
		META_RASP_PRINT_1 (META_MESSAGE_ERROR, "%s", message);
		break;
	case RHI_WARN_MSG:
		META_RASP_PRINT_1 (META_MESSAGE_WARN, "%s", message);
		break;
	case RHI_DEBUG_MSG:
		META_RASP_PRINT_1 (moduleDebug, "%s", message);
		break;
	case RHI_DEBUG_ALL_MSG:
		META_RASP_PRINT_1 (fullModuleDebug, "%s", message);
		break;
 	case RHI_EAPIENTER_MSG:
		XDEBUG_EAPIENTER_1(0u, "%s", message);
		break;
	case RHI_EAPIEXIT_MSG:
		XDEBUG_EAPIEXIT_1(0u, "%s", message);
		break;
	case RHI_EXTBEFORE_MSG:
		XDEBUG_EXTBEFORE_1(0u, "%s", message);
		break;
	case RHI_EXTAFTER_MSG:
		XDEBUG_EXTAFTER_1(0u, "%s", message);
		break;
	case RHI_ABORT_CONNECTION:
	case RHI_ABORT_DEVICE_FATAL_ERROR:
	case RHI_ABORT_DEVICE_ERROR:
	case RHI_ABORT_INTERNAL_FATAL_ERROR:
	case RHI_ABORT_INTERNAL_ERROR:
	case RHI_ABORT_CANNOT_OPEN:			/* will be translated to META_FAIL_FATAL_CANNOT_OPEN_DEVICE status of the MetaAbortRecord call */
	case RHI_ABORT_CANNOT_CLOSE:			/* will be translated to META_FAIL_FATAL_CANNOT_CLOSE_DEVICE status of the MetaAbortRecord call */
	case RHI_ABORT_CANNOT_CONFIGURE:		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot configure the control device */
	case RHI_ABORT_CANNOT_CHANGE:		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot change TPID filters or other device settings */
	case RHI_ABORT_CANNOT_ATTACH:		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot attach RASP to the remux */
	case RHI_ABORT_CANNOT_OWN:			/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that the MW couldn't grant ownership of the device to the RASP task*/
	case RHI_ABORT_IO_ERROR:				/* will be translated to META_FAIL_FATAL_DEVICE_IO_ERROR status of the MetaAbortRecord call */
	case RHI_OVERFLOW:				/* will be translated to META_RASP_OVERFLOW status of the MetaAbortRecord call */
		META_RASP_PRINT_1(META_MESSAGE_ERROR, "%s", message);
		if ((metaStatus = getContextByRaspHigh(raspHighConHandle, &pContext)) == META_SUCCESS)
		{
			raspHandleError(pContext, notifyId);
		}
		
		break;
	default:
		metaStatus = META_FAIL_INVALID_RASP_NOTIFY;
		break;
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "raspOtherNotify(%#x, %u): status %u!",
					  raspHighConHandle,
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
									 const META_PACKET_NUM	   		*pCurrentEventPacket,
									  const XULONG					*pCurrentEventTicks,
									 const META_PACKET_NUM			*pLastEventPacket,
									 const XULONG					*pLastTicks)
{
	META_STATUS					metaStatus;
	META_PACKET_NUM             packetSinceLast; 
	XULONG                      tickSinceLast;
	META_TIME					tickSinceLast64;
	XLONG						tempHigh;
	META_PACKET_NUM             maxIntervalPackets64;
	META_PACKET_NUM				maxPacketsBetweenEvents64;
	XI64                        outOfOrderThreshold64;
	long						empty;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer1;
	XLONG						high64;
	XULONG						low64;
#endif
	META_PACKET_NUM             raspEvPacketNum;

	XULONG						outOfOrderThreshold;
	MASTER_CONTEXT_INFO     	masterConInfo;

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
		META_PRINT_3  (META_MESSAGE_WARN, "valEvent(c=%#x) out of order packet: current %s last %s",
					  pContext->masterConHandle,
					  MetaUtlXi64ToHex(*pCurrentEventPacket,hex64Buffer),
					  MetaUtlXi64ToHex(LARGEST_EVENT_PACKET, hex64Buffer1));
		return(META_FAILURE);
	}
	
	tickSinceLast = *pCurrentEventTicks - *pLastTicks;
	/*
	  In case of out of order ticks, aborting.
    */
	if (tickSinceLast > outOfOrderThreshold)
	{
		META_PRINT_3  (META_MESSAGE_WARN, "valEvent(c=%#x) out of order timer (ticks): current 0x%08x last 0x%08x",
					  pContext->masterConHandle,
					  *pCurrentEventTicks,
					  *pLastTicks);
		return(META_FAILURE);
	}

	
	XI64SetLong(&maxIntervalPackets64, 0, pContext->maxIntervalPackets);

	/*if (packetSinceLast > pContext->maxIntervalPackets)*/
	if(XI64GR(&packetSinceLast, &maxIntervalPackets64))
	{
		XI64GetLong(&packetSinceLast, &empty, &pContext->maxIntervalPackets);
		/*pContext->maxIntervalPackets = packetSinceLast;*/
	}

	XI64SetLong(&maxPacketsBetweenEvents64, 0, maxPacketsBetweenEvents);

	if (MetaUtlGetMasterContextInfo(pContext->masterConHandle, XTRUE, &masterConInfo) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* 
		At BDL there are only few events and the gap is big so no point in checking
		the gap between events.
	*/
	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
	    /*if ((packetSinceLast == 0) || (packetSinceLast > maxPacketsBetweenEvents))*/
	    if ((XI64Equal0(&packetSinceLast)) || (XI64GR(&packetSinceLast, &maxPacketsBetweenEvents64)))
	    {
			META_PRINT_1( META_MESSAGE_WARN, "valEvent(c=%#x):", pContext->masterConHandle);
#ifndef META_NON_DEBUG
			XI64GetLong(pCurrentEventPacket, &high64, &low64); 
#endif
			META_PRINT_2(META_MESSAGE_WARN, " Pkt %08x_%08x = ..",
							high64,
							low64);
#ifndef META_NON_DEBUG
			XI64GetLong(pLastEventPacket, &high64, &low64); 
#endif
			META_PRINT_2( META_MESSAGE_WARN, " lastEventPkt %08x_%08x +..",
			                high64,
			                low64);

#ifndef META_NON_DEBUG
			XI64GetLong(&(packetSinceLast), &high64, &low64); 
#endif
			META_PRINT_2( META_MESSAGE_WARN, ".. packetSinceLast %08x_%08x!!",
						  high64,
						  low64);
		}
	}

	/*
	  Compare the Event's timer with that of the previous Event.
	  Save the interval if it's the biggest yet, and return error if too big.
	 */
	
	if (tickSinceLast > pContext->maxIntervalTicks)
	{
		pContext->maxIntervalTicks = tickSinceLast;
	}

	/* 
	At BDL there are only few events and the gap is big so no point in checking
	the gap between events.
	*/
	if (META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
	{
		if (tickSinceLast > maxTicksBetweenEvents)
		{
			XI64SetLong(&tickSinceLast64, 0, tickSinceLast);
			XI64Mul(&tickSinceLast64, &tickSinceLast64, &msecPerSecond64);
			XI64Div(&tickSinceLast64, &tickSinceLast64, &raspTicksPerSecond64);
			XI64GetLong(&tickSinceLast64, &tempHigh, &tickSinceLast);
			META_PRINT_1( META_MESSAGE_WARN, "valEvent(c=%#x):",
						  pContext->masterConHandle);
			META_PRINT_3( META_MESSAGE_WARN, " Tim 0x%08x = 0x%08x + %u ms!",
						  *pCurrentEventTicks,
						  *pLastTicks,
						  tickSinceLast);
		}
	}

	return(metaStatus);
}

#if 0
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
#endif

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

#ifdef META_NON_DEBUG
	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(pContext);
#endif

	META_PRINT_2  (moduleDebug, "resetContext(con=%#x, xcon=%u) ...",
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
	RASP_CONTEXT		   *pContext;
	int						i;

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[META_MAX_CONTEXTS];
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
		 pContext < &RaspContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		if (pContext->inUse == XFALSE)
		{
			pContext->connectionHandle = connectionHandle;
			pContext->masterConHandle = masterConHandle;
			pContext->inUse = XTRUE;
			pContext->bFirstPeriodicalTimeSaved = XFALSE;
			/*	Reset the periodical time array. */
			for (i = 0; i < MAX_EVENT_NOTIFY_FUNCS; i++)
			{
				MetaUtlSetInvalidUI64(&pContext->aLastSavedPeriodicalTime[i]);
			}
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	/*
	  Context not found, return error status.
	 */
	META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp getContextByConMeta: Can't find Context for XConnection %u!",
				  connectionHandle);
	*ppContext = NULL;
	return(META_FAIL_INVALID_CONTEXT);
}

/******************************************************************************
 *
 * getContextByRaspHigh -- Return the context descriptor for the specified 
 *						Rasp High context handle.
 *
 *
 * INPUTS               raspHighConHandle   the specified Rasp High context handle.
 *		
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status otherwise.
 *		ppContext			-> Context Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getContextByRaspHigh  (RASP_HIGH_CONTEXT     raspHighConHandle, 
										  RASP_CONTEXT		  **ppContext)
{
	RASP_CONTEXT		   *pContext;

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		if(pContext->raspHighConHandle == raspHighConHandle)
		{
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	/*
	  Context not found, return error status.
	 */
	META_PRINT_1  (META_MESSAGE_FATAL, "meta_rsp getContextByRaspHigh: Can't find Context for Rasp High con %#x!",
				  raspHighConHandle);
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
	RASP_CONTEXT		   *pContext;

	for (pContext = &RaspContext[0];
		 pContext < &RaspContext[META_MAX_CONTEXTS];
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
	*ppContext = NULL;
	return(META_FAIL_INVALID_CONTEXT);
}

/******************************************************************************
*
* getRaspEncType -- translate META_ENCODING_STREAM_TYPE to RASP_ENCODING_STREAM_TYPE
*
* INPUTS
*		encType			Metadata encoding type
*
* OUTPUTS
*		pRaspEncType	rasp encoding type
*		returns			META_SUCCESS 	if successful
*						META_FAILURE 	in case of Audio encoding type 
*										(doesn't exist in rasp encoding types)
*
******************************************************************************/
static META_STATUS getRaspEncType(META_ENCODING_STREAM_TYPE		encType,
								  RASP_ENCODING_STREAM_TYPE		*pRaspEncType)
{
	META_STATUS				status;
	
	status = META_SUCCESS;
	switch (encType)
	{
		case META_ENCODING_STREAM_UNDEF:
			*pRaspEncType = RASP_ENCODING_STREAM_UNDEF;
			break;
		case META_ENCODING_STREAM_MPEG2:
			*pRaspEncType = RASP_ENCODING_STREAM_MPEG2;
			break;
		case META_ENCODING_STREAM_AVC:
			*pRaspEncType = RASP_ENCODING_STREAM_AVC;
			break;
		case META_ENCODING_STREAM_HEVC:
			*pRaspEncType = RASP_ENCODING_STREAM_HEVC;
			break;
		case META_ENCODING_STREAM_AUDIO:
			*pRaspEncType = RASP_ENCODING_STREAM_AUDIO;
			break;
		default:
			status = META_FAILURE;
			break;
	}

	return (status);
}

/******************************************************************************
*
* raspHandleError -- Handle RASP HIGH error messages
*
* This function handles the rasp high error callback notifications, calls the MW
* to stop the recording, and sets the latest error value in the context structure
* to the reported error.
*
* INPUTS
*		masterConHandle		the Metadata Context Handle
*		notifyId			the RASP HIGH error notification code
*		message				the RASP HIGH error message text
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*
******************************************************************************/
static META_STATUS raspHandleError(RASP_CONTEXT			   *pContext,
								   RHI_NOTIFY_ID			notifyId)
{
	META_STATUS metaStatus;
	META_STATUS returnStat = META_FAIL_RASP_HIGH_LEVEL;

	
	switch(notifyId)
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
	META_PRINT_2  (
		META_MESSAGE_FATAL, 
		"raspOtherNotify calling fnRecordErrorNotify for context %#x, xcon %u!",
		pContext->masterConHandle,
		pContext->connectionHandle);

	metaStatus = MetaAbortRecord(pContext->masterConHandle,
								 META_ERROR_CONTEXT_FAILURE,
								 returnStat,
								LARGEST_EVENT_TIME,
								LARGEST_EVENT_PACKET,
								pContext->lastErrorReason);
	
	return(metaStatus);
}

/******************************************************************************
*
* printRaspCaps -- print RASP capabilities
*
*******************************************************************************/
static void printRaspCaps(void)
{
	META_PRINT_8(moduleDebug, "Supported capabilities: events=%#x: %s%s%s%s%s%s%s",
		RaspCapabilities.supported_events,
		((RaspCapabilities.supported_events & COMMON_FIRST_RECORDED_PACKET) == COMMON_FIRST_RECORDED_PACKET)?"FIRST_PACKET  ":"",
		((RaspCapabilities.supported_events & COMMON_INTERNAL_RASP_TICK) == COMMON_INTERNAL_RASP_TICK)?"TICK  ":"",
		((RaspCapabilities.supported_events & COMMON_PAYLOAD_UNIT_START_INDICATOR) == COMMON_PAYLOAD_UNIT_START_INDICATOR)?"PUSI  ":"",
		((RaspCapabilities.supported_events & COMMON_CHANGES_ES_TO_NOT_SCRAMBLED) == COMMON_CHANGES_ES_TO_NOT_SCRAMBLED)?"CHANGE_ES_TO_NOT_SCRAMBLED  ":"",
		((RaspCapabilities.supported_events & COMMON_CHANGES_ES_TO_EVEN_SCRAMBLED) == COMMON_CHANGES_ES_TO_EVEN_SCRAMBLED)?"CHANGE_ES_TO_EVEN_SCRAMBLED  ":"",
		((RaspCapabilities.supported_events & COMMON_CHANGES_ES_TO_ODD_SCRAMBLED) == COMMON_CHANGES_ES_TO_ODD_SCRAMBLED)?"CHANGE_ES_TO_ODD_SCRAMBLED  ":"",
		((RaspCapabilities.supported_events & COMMON_RANDOM_ACCESS_INDICATOR) == COMMON_RANDOM_ACCESS_INDICATOR)?"COMMON_RANDOM_ACCESS_INDICATOR  ":"");
	META_PRINT_7(moduleDebug, "%s%s%s%s%s%s%s",
		((RaspCapabilities.supported_events & COMMON_DISCONTINUITY_INDICATOR)== COMMON_DISCONTINUITY_INDICATOR)?"DISCONTINUITY_INDICATOR  ":"",
		((RaspCapabilities.supported_events & COMMON_ES_PRIORITY_INDICATOR) == COMMON_ES_PRIORITY_INDICATOR)?"ES_PRIORITY_INDICATOR  ":"",
		((RaspCapabilities.supported_events & COMMON_PCR_FLAG) == COMMON_PCR_FLAG)?"PCR  ":"",
		((RaspCapabilities.supported_events & COMMON_OPCR_FLAG) == COMMON_OPCR_FLAG)?"OPCR  ":"",
		((RaspCapabilities.supported_events & COMMON_SPLICING_POINT_FLAG) == COMMON_SPLICING_POINT_FLAG)?"SPLICING_POINT  ":"",
		((RaspCapabilities.supported_events & COMMON_TRANSPORT_PRIVATE_DATA_FLAG) == COMMON_TRANSPORT_PRIVATE_DATA_FLAG  )?"PRIVATE_DATA  ":"",
		((RaspCapabilities.supported_events & COMMON_ADAPTATION_FIELD_EXTENSION_FLAG) == COMMON_ADAPTATION_FIELD_EXTENSION_FLAG)?"ADAPTATION_FIELD_EXTENSION  ":"");

	META_PRINT_5(moduleDebug,"ticksPerSecond=%d, numRasps=%d, maxEventsInFifo=%d, "
		"numPayloadBuffers = %d, numFilters=%d",
		RaspCapabilities.event_timer_rate,
		RaspCapabilities.num_rasps,
		RaspCapabilities.max_event_num_in_fifo,
		RaspCapabilities.num_of_payload_buffers,
		RaspCapabilities.number_of_filters);
	META_PRINT_7(moduleDebug,"Features: event_generation_every_slot_time=%s, PCR_stamp=%s, local_clock_stamp=%s, "
		"trigger_by_event=%s, trigger_by_time=%s, get_timer_in_ticks=%s, tp_payload_indexing=%s ",
		(RaspCapabilities.event_generation_every_slot_time == XTRUE)? "TRUE":"FALSE",
		(RaspCapabilities.PCR_stamp == XTRUE)? "TRUE":"FALSE",
		(RaspCapabilities.local_clock_stamp == XTRUE)? "TRUE":"FALSE",
		(RaspCapabilities.trigger_by_event == XTRUE)? "TRUE":"FALSE",
		(RaspCapabilities.trigger_by_time == XTRUE)? "TRUE":"FALSE",
		(RaspCapabilities.get_timer_in_ticks == XTRUE)? "TRUE":"FALSE",
		(RaspCapabilities.tp_payload_indexing == XTRUE)? "TRUE":"FALSE");

	/* if payload indexing is supported, print its capabilities */
	if (RaspCapabilities.tp_payload_indexing == XTRUE)
	{
		META_PRINT_4(moduleDebug,"Supported Payload Queue capabilities: pesEvents=%#x, %s%s%s ",
			RaspPayloadQueueCapabilities.supported_pes_events,
			((RaspPayloadQueueCapabilities.supported_pes_events & COMMON_FIRST_RECORDED_PACKET) == COMMON_FIRST_RECORDED_PACKET)?"FIRST_PACKET  ":"",
			((RaspPayloadQueueCapabilities.supported_pes_events & COMMON_INTERNAL_RASP_TICK) == COMMON_INTERNAL_RASP_TICK)?"TICK	":"",
			((RaspPayloadQueueCapabilities.supported_pes_events & RASP_PAYLOAD_PES_EVENT_PTS) == RASP_PAYLOAD_PES_EVENT_PTS)?"PTS	":"");
		META_PRINT_4(moduleDebug,"esEncodingFormats=%#x, maxEventsInFifo=%d, numFilters=%d, tp_payload_data_block_version=%#x",
			RaspPayloadQueueCapabilities.supported_es_encoding_formats,
			RaspPayloadQueueCapabilities.max_event_num_in_fifo,
			RaspPayloadQueueCapabilities.number_of_filters,
			RaspPayloadQueueCapabilities.tp_payload_data_block_version);
		META_PRINT_5(moduleDebug,"esEvents=%#x, %s%s%s%s",
			RaspPayloadQueueCapabilities.supported_es_events,
			((RaspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START) == MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START)?"SEQUENCE_START  ":"",
			((RaspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START) == MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START)?"I_PIC_START  ":"",
			((RaspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START) == MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START)?"B_PIC_START  ":"",
			((RaspPayloadQueueCapabilities.supported_es_events & MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START) == MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START)?"P_PIC_START  ":"");
		META_PRINT_4(moduleDebug,"Features: local_clock_stamp=%s, trigger_by_event=%s, trigger_by_time=%s, es_mpeg2_frame_field=%s",
			(RaspPayloadQueueCapabilities.local_clock_stamp == XTRUE)? "TRUE":"FALSE",
			(RaspPayloadQueueCapabilities.trigger_by_event == XTRUE)? "TRUE":"FALSE",
			(RaspPayloadQueueCapabilities.trigger_by_time == XTRUE)? "TRUE":"FALSE",
			(RaspPayloadQueueCapabilities.es_mpeg2_frame_field == XTRUE)? "TRUE":"FALSE");
	}
}

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
META_STATUS MetaRaspStat	(META_CONTEXT		masterConHandle,
							 int				fullStat)
{
	XSTATUS					raspStatus;
	RASP_CONTEXT		   *pContext;
	RASP_HIGH_CONTEXT       raspHighConHandle;
	XI64					pcrDeviation64;
	XLONG					pcrDeviation;
	XLONG					tempHigh;
	META_STATUS	            status;
	MASTER_CONTEXT_INFO		masterConInfo;


	
	/*	get master context info - 
		to extract the action type for this context */
	status = MetaUtlGetMasterContextInfo(
										masterConHandle, 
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

	META_PRINT_1  (moduleDebug, "%s", helloString);

	META_PRINT_3  (moduleDebug, "MetaRaspStat (MDI con = %u): %u ticks/second; %u notification registrations.",
				  masterConHandle,
				  raspTicksPerSecond,
				  numEventNotifyFuncs);

	if ((getContextByMeta(masterConHandle, &pContext) == META_SUCCESS) &&
		(pContext->masterConHandle == masterConHandle))
	{

		raspHighConHandle = pContext->raspHighConHandle;
		META_PRINT_5  (moduleDebug, "MetaRaspStat: xCon = %u, Meta Con %u, Rasp Con %#x; max interval %u ticks, %u packets.",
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
			META_PRINT_4  (moduleDebug, "MetaRaspStat: %u PCR events; ticks deviation %d:%d; total %d.",
						  pContext->pcrEvents,
						  pContext->pcrDeviationMin,
						  pContext->pcrDeviationMax,
						  pcrDeviation);
		}
		
		/*
		  Finally, tell the RASP High Level Component to print its status.
		 */
		raspStatus = RaspHighStat(raspHighConHandle, fullStat);
		if (raspStatus != XSTATUS_OK)
		{
			META_PRINT_1  (META_MESSAGE_FATAL, "RaspHighStat returned status %u.",
						  raspStatus);
			return(META_FAIL_RASP_HIGH_LEVEL);
		}
	}

	return(META_SUCCESS);
}

