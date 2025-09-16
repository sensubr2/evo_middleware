/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#ifndef META_NON_DEBUG
#define FILE_NAME			"rasp_low_stub.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include <string.h>
#include <stdio.h>
#include "porting.h"

#ifdef META_BUILD_IFRAME_DSS
#include "xtt367.h"
#else /* not DSS */
#include "raspldi.h"
#endif /* META_BUILD_IFRAME_DSS */

#include "meta_def.h"
#include "rasp_low_stub.h"
#include "metaCunit_testQueue.h"
#include "meta_utl.h"
#include "rasp_com.h"
#include "xtvfsapi.h"
#include "raspDbUtl.h"
#include "meta_stb.h"

#include "CUnit.h"
#include "Automated.h"

#define NUM_PAYLOAD_BUFFERS		50
#define MAX_PAYLOAD_LENGTH		188

/******************** TYPE DEFINITIONS ****************************************/

typedef struct
{
	XULONG					packetNumber;
	unsigned int			payloadLength;
	XUCHAR					payload[MAX_PAYLOAD_LENGTH];
} EVENT_PACKET;

typedef struct _RASP_STUB_MASTER_CONTEXT
{
	META_CONTEXT		masterConHandle;
	XCONNECTION			xconRecord;
	char				inputDbName[100];
	XBOOL				bDbOpen;
	xtvfsFile			dbFileHandle;
	unsigned int		eventsReceived;
} RASP_STUB_MASTER_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 RASP_STUB_MASTER_CONTEXT  **ppMasterContext);

static META_STATUS getMasterContextByXcon	(XCONNECTION				xconRecord,
											 RASP_STUB_MASTER_CONTEXT  **ppMasterContext);


/******************** MODULE-LEVEL DATA ***************************************/

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

static	RASP_STUB_MASTER_CONTEXT		aContextMasterDesc[META_MAX_CONTEXTS];

static RASP_EVENT_NOTIFY_FUNCTION			fnRaspEventNotify;
#ifdef META_BUILD_ES_PES_INDEXING
static RASP_PAYLOAD_EVENT_NOTIFY_FUNCTION	fnRaspPayloadEventNotify;
#endif
static RASP_OVERFLOW_NOTIFY_FUNCTION		fnRaspOverflowNotify;

static XULONG			lastEventTimer;
/*static XULONG			lastEventPktNum;*/

static EVENT_PACKET						aLastEventPacket[NUM_PAYLOAD_BUFFERS];
static EVENT_PACKET					   *pLastEventPacket;
static EVENT_PACKET					   *pEventPacketLimit;


static RASP_CAPS raspCapabilities =			/*   set by RaspLowStubInit */
{											/*                    -----	*/ 
	//0xFFFFFFFF,				/* supported_events							*/
#ifndef META_BUILD_ES_PES_INDEXING
	COMMON_INTERNAL_RASP_TICK | 
#endif
	COMMON_FIRST_RECORDED_PACKET | 
	COMMON_PAYLOAD_UNIT_START_INDICATOR | 
	COMMON_RANDOM_ACCESS_INDICATOR,
	0,						/* event_timer_rate							*/
	1,						/* num_rasps								*/
	10,						/* max_event_num_in_fifo					*/
	NUM_PAYLOAD_BUFFERS,	/* num_of_payload_buffers					*/
	16,						/* number_of_filters						*/
	1,						/* event_generation_every_slot_time			*/
	1,						/* PCR_stamp								*/
	1,						/* local_clock_stamp						*/
	1,						/* trigger_by_event							*/
	1,						/* trigger_by_time							*/
};

#ifdef META_BUILD_ES_PES_INDEXING
static COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS raspTpPayloadCapabilities =			/*   set by RaspLowStubInit */
{
	RASP_PAYLOAD_PES_EVENT_PTS	|
	COMMON_FIRST_RECORDED_PACKET,					/*	supported_pes_events - A bit mask showing which PES header events are supported by the RASP Driver  */
	0,												/*	supported_es_encoding_formats - A bit mask showing which ES encoding formats are supported */
	MPEG2_RASP_PAYLOAD_ES_EVENT_SEQUENCE_START	|
	MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_I_START	|
	MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_P_START	|
	MPEG2_RASP_PAYLOAD_ES_EVENT_PICTURE_B_START,	/*	supported_es_events - A bit mask showing which ES events are supported by the RASP Driver  */
	10,												/*	max_event_num_in_fifo - Maximum number of events allowed in the TP Payload Queue FIFO */
	16,												/*	number_of_filters - Number of software filters (minimum 16 - to support at least 16 different PIDs) */
	0,												/*	tp_payload_data_block_version - Payload data block structure supported by the device */
	1,												/*	local_clock_stamp - Support local clock stamp in event log */
	1,												/*	trigger_by_event - Support for triggering according to event */
	1,												/*	trigger_by_time - Support for triggering according to time */
	1,												/*	es_mpeg2_frame_field - Support for indicating whether mpeg2 events occurred on the frame or field */
};
#else
static COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS raspTpPayloadCapabilities =			/*   set by RaspLowStubInit */
{
	0,												/*	supported_pes_events - A bit mask showing which PES header events are supported by the RASP Driver  */
	0,												/*	supported_es_encoding_formats - A bit mask showing which ES encoding formats are supported */
	0,												/*	supported_es_events - A bit mask showing which ES events are supported by the RASP Driver  */
	10,												/*	max_event_num_in_fifo - Maximum number of events allowed in the TP Payload Queue FIFO */
	16,												/*	number_of_filters - Number of software filters (minimum 16 - to support at least 16 different PIDs) */
	0,												/*	tp_payload_data_block_version - Payload data block structure supported by the device */
	1,												/*	local_clock_stamp - Support local clock stamp in event log */
	1,												/*	trigger_by_event - Support for triggering according to event */
	1,												/*	trigger_by_time - Support for triggering according to time */
	1,												/*	es_mpeg2_frame_field - Support for indicating whether mpeg2 events occurred on the frame or field */
};
#endif

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * RaspLowStubInit -- initialize the stub
 *
 * This function is called, at system initialization time, to initialize the
 * stub.
 *
 * INPUTS
 *		event_timer_rate	ticks per second, to set in raspCapabilities
 *
 * OUTPUTS
 *		returns			XSTATUS_OK if initialization successful,
 *						failure status if not
 *
 ******************************************************************************/
XSTATUS RaspLowStubInit	(XULONG				event_timer_rate)
{
	int	i;

	raspCapabilities.event_timer_rate = event_timer_rate;

	fnRaspEventNotify			= NULL;
#ifdef META_BUILD_ES_PES_INDEXING
	fnRaspPayloadEventNotify	= NULL;
#endif
	fnRaspOverflowNotify		= NULL;

	lastEventTimer			= 0;
	for (pLastEventPacket = &aLastEventPacket[NUM_PAYLOAD_BUFFERS];
		 pLastEventPacket > &aLastEventPacket[0];)
	{
		(--pLastEventPacket)->packetNumber	= 0;
		pLastEventPacket->payloadLength		= 0;
	}

	for (i=0; i<META_MAX_CONTEXTS; i++)
	{
		aContextMasterDesc[i].masterConHandle	= META_NULL_HANDLE;
		aContextMasterDesc[i].xconRecord		= 0;
		strcpy(aContextMasterDesc[i].inputDbName, "");
		aContextMasterDesc[i].bDbOpen			= XFALSE;
		aContextMasterDesc[i].dbFileHandle		= NULL_XTVFS_FILE_HANDLE;
		aContextMasterDesc[i].eventsReceived	= 0;
	}
	
	/*
	  Initially, there's no limit to adding events to array.
	 */
	pEventPacketLimit = NULL;

	return(XSTATUS_OK);
}

#ifdef META_BUILD_ES_PES_INDEXING
/******************************************************************************
*
* RaspLowStubSetDbName -- Set the DB name to use in this recording
*
*
* INPUTS
*		masterConHandle		
*		xconRecord			record xconnection
*		pInputDbName		Input DB name
*
* OUTPUTS
*		returns			
*
******************************************************************************/
XSTATUS RaspLowStubSetDbName(META_CONTEXT		masterConHandle,
							 XCONNECTION		xconRecord,
							 char				*pInputDbName)
{
	META_STATUS					metaStatus;
	XSTATUS						xStatus;
	RASP_STUB_MASTER_CONTEXT	*pMasterContext;

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->masterConHandle	= masterConHandle;
		pMasterContext->xconRecord		= xconRecord;
		strcpy(pMasterContext->inputDbName, pInputDbName);
	}

	if (metaStatus == META_SUCCESS)
	{
		xStatus = XSTATUS_OK;
	}
	else
	{
		xStatus = XSTATUS_ERROR;
	}
	return (xStatus);
}

/******************************************************************************
*
* RaspLowStubRecStopped -- Closes the DB that was used in this recording
*						   and reset the context descriptor
*
* INPUTS
*		masterConHandle		
*		xconRecord			record xconnection
*
* OUTPUTS
*		returns			
*
******************************************************************************/
XSTATUS RaspLowStubRecStopped(XCONNECTION		xconRecord)
{
	META_STATUS					metaStatus;
	XSTATUS						xStatus;
	RASP_STUB_MASTER_CONTEXT	*pMasterContext;

	metaStatus = getMasterContextByXcon(xconRecord, &pMasterContext);

	if(metaStatus == META_SUCCESS)
	{
		if (	(pMasterContext->bDbOpen == XTRUE)
			&&	(pMasterContext->dbFileHandle != NULL_XTVFS_FILE_HANDLE)
			)
		{
			metaStatus  = closeRaspDb(
						(META_FILE_DIR)pMasterContext->inputDbName,
						&pMasterContext->dbFileHandle);
		}
		
		pMasterContext->masterConHandle		= META_NULL_HANDLE;
		pMasterContext->xconRecord			= 0;
		strcpy(pMasterContext->inputDbName, "");
		pMasterContext->bDbOpen				= XFALSE;
		pMasterContext->dbFileHandle		= NULL_XTVFS_FILE_HANDLE;
		pMasterContext->eventsReceived		= 0;
	}
	if (metaStatus == META_SUCCESS)
	{
		xStatus = XSTATUS_OK;
	}
	else
	{
		xStatus = XSTATUS_ERROR;
	}

	return (xStatus);
}

/******************************************************************************
*
* RASPLDI_SetPayloadEventNotifyFunction -- Set Payload Event Notify Function
*
*
* INPUTS
*		connectionHandle
*		RaspPayloadEventNotifyFunction
*
* OUTPUTS
*		returns			
*
******************************************************************************/
XSTATUS RaspLowStubSetPayloadEventNotifyFunction(
					XCONNECTION connectionHandle,
					RASP_PAYLOAD_EVENT_NOTIFY_FUNCTION RaspPayloadEventNotifyFunction)
{
	META_PRINT_1(moduleDebug,
		"RaspLowStubSetPayloadEventNotifyFunction(%d)",
		connectionHandle);

	fnRaspPayloadEventNotify = RaspPayloadEventNotifyFunction;

	return X_OK;
}


/******************************************************************************
*
* RaspLowStubGetTpPayloadCapabilities -- Get Payload Event Notify Function
*
*
* OUTPUTS
*		RaspTpPayloadCaps			
*
******************************************************************************/
XSTATUS RaspLowStubGetTpPayloadCapabilities(COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS *RaspTpPayloadCaps)
{
	META_PRINT_0(moduleDebug,"RaspLowStubGetTpPayloadCapabilities()");
	*RaspTpPayloadCaps = raspTpPayloadCapabilities;
	return(XSTATUS_OK);
}

#endif

/******************************************************************************
 *
 * RaspLowStubEventNotify -- call RASP High Event Notify function
 *
 * This function calls the Event Notify function passed in by the RASP High
 * Level, passing it the specified RASP Events.  The timer for the final Event,
 * and the packet number of the final NUM_PAYLOAD_BUFFERS events, are saved for
 * possible later use below.
 *
 * INPUTS
 *		as specified for RASP_EVENT_NOTIFY_FUNCTION, plus
 *		pEventPayloads		-> array of payloads, the first byte of each being
 *							   the length of the payload that follows, or
 *							NULL if no payloads are supplied
 *
 * OUTPUTS
 *		returns			as specified for RASP_EVENT_NOTIFY_FUNCTION,
 *						or failure status if no Event Notify function
 *
 ******************************************************************************/
XSTATUS RaspLowStubEventNotify	(XCONNECTION			connectionHandle,
								 XUSHORT				NumEvents,
								 RASP_EVENT				RaspEvents[],
								 XUCHAR				   *pEventPayloads[])
{
	XSTATUS						xStatus;
#ifdef META_BUILD_ES_PES_INDEXING
	COMMON_RASP_PAYLOAD_EVENT	*pRaspPayloadEvent;
	META_STATUS					metaStatus;
	COMMON_RASP_PAYLOAD_EVENT	RaspPayloadEvent;
	RASP_STUB_MASTER_CONTEXT	*pMasterContext;
	RASP_EVENT_FORMAT			raspEvent;
#else
	RASP_EVENT					*pRaspEvent;
	XUCHAR						*pEventPayload;
#endif

	xStatus = XSTATUS_OK;
	if ((fnRaspEventNotify == NULL) || (NumEvents == 0))
	{
		return(XSTATUS_ERROR);
	}

#ifndef META_BUILD_ES_PES_INDEXING
	for (pRaspEvent = &RaspEvents[0];
		 pRaspEvent < &RaspEvents[NumEvents];
		 pRaspEvent++)
	{
		if (pLastEventPacket++ >= &aLastEventPacket[NUM_PAYLOAD_BUFFERS-1])
		{
			pLastEventPacket = &aLastEventPacket[0];
		}
		/*
		  If there's a limit to adding events to array, check whether we've
		  reached it.  If so, wait in 100 msec increments for space to be freed.
		 */
		if (pEventPacketLimit)
		{
			while (pLastEventPacket == pEventPacketLimit)
			{
				Sleep(100);
			}
		}
		pLastEventPacket->packetNumber = pRaspEvent->packet_number;
		if (pEventPayloads)
		{
			/*
			  Copy the next payload, if any, into pLastEventPacket's buffer.
			 */
			pEventPayload = *(pEventPayloads++);
			pLastEventPacket->payloadLength = *(pEventPayload++);
			if (pLastEventPacket->payloadLength > 0)
			{
				if (pLastEventPacket->payloadLength > sizeof(pLastEventPacket->payload))
				{
					META_PRINT_2(moduleDebug,
								"RaspLowStubEventNotify: %u-byte payload too long; truncating to %u!",
								pLastEventPacket->payloadLength,
								sizeof(pLastEventPacket->payload));
					pLastEventPacket->payloadLength = sizeof(pLastEventPacket->payload);
				}
				memcpy(pLastEventPacket->payload, pEventPayload, pLastEventPacket->payloadLength);
			}
			/*
			  If there's not yet a limit to adding events to array, initialize
			  that limit to be here.  We won't add another event here until this
			  one's payload has been read.
			 */
			if (!pEventPacketLimit)
			{
				pEventPacketLimit = pLastEventPacket;
			}
		}
		else
		{
			/*
			  No payloads were supplied with the events.
			 */
			pLastEventPacket->payloadLength = 0;
		}
	}
	lastEventTimer = (--pRaspEvent)->timer;

	xStatus = (*fnRaspEventNotify) (connectionHandle, NumEvents, RaspEvents);

#else
	/*	META_BUILD_ES_PES_INDEXING is defined - 
		reading events from DB using the timer of event sent from 
		McRecUtlSendRaspEvent	*/
	NumEvents = 1;
	lastEventTimer = RaspEvents[0].timer;

	metaStatus = getMasterContextByXcon(connectionHandle, &pMasterContext);

	if (metaStatus == META_SUCCESS)
	{
		if (	(pMasterContext->bDbOpen == XFALSE)
			&&	(pMasterContext->dbFileHandle == NULL_XTVFS_FILE_HANDLE)
			)
		{
			metaStatus = openRaspDb((META_FILE_DIR)pMasterContext->inputDbName,
									&pMasterContext->dbFileHandle);
			if (metaStatus == META_SUCCESS)
			{
				pMasterContext->bDbOpen = XTRUE;
				pMasterContext->eventsReceived = 0;
			}
		}
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(pMasterContext->bDbOpen == XTRUE)
		&&	(pMasterContext->dbFileHandle != NULL_XTVFS_FILE_HANDLE)
		)
	{
		metaStatus = readEntryFromRaspDb(
							(META_FILE_DIR)pMasterContext->inputDbName,
							pMasterContext->dbFileHandle,
							&raspEvent);

		if(metaStatus == META_SUCCESS)
		{	
			pRaspPayloadEvent = NULL;

			pMasterContext->eventsReceived++;
			pLastEventPacket->packetNumber = raspEvent.packetNumLow;

			if(raspEvent.tpHeaderMask)
			{
				/*	This is MPEG4 stream	*/
				XI64SetLong(&RaspEvents[0].packet_number, raspEvent.packetNumHigh, raspEvent.packetNumLow);
				RaspEvents[0].event_descriptor	= raspEvent.tpHeaderMask;
				RaspEvents[0].pid				= raspEvent.pid ;
				RaspEvents[0].timer				= lastEventTimer;
				RaspEvents[0].PCR				= 0;

				xStatus = (*fnRaspEventNotify) (connectionHandle, NumEvents, RaspEvents);

				/* Check if PTS is on	*/
				if (raspEvent.pesMask & RASP_PAYLOAD_PES_EVENT_PTS)
				{
					RaspPayloadEvent.pesEventDescriptor	= RASP_PAYLOAD_PES_EVENT_PTS;

					RaspPayloadEvent.esEventDescriptor		= raspEvent.picType;

					RaspPayloadEvent.pid					= raspEvent.pid;
					XI64SetLong(&RaspPayloadEvent.packet_number, raspEvent.packetNumHigh, raspEvent.packetNumLow);
					RaspPayloadEvent.timer					= lastEventTimer;
					XI64SetLong(&RaspPayloadEvent.pts, raspEvent.ptsHigh, raspEvent.ptsLow);
					RaspPayloadEvent.picType				= 0 ;
					/*
					sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
									"picType=%#x, pid=%#x, pktNum=%#x_%#x, pts=%#x_%#x",
									raspEvent.picType,
									raspEvent.pid,
									raspEvent.packetNumHigh,
									raspEvent.packetNumLow,
									raspEvent.ptsHigh,
									raspEvent.ptsLow);
					*/
					xStatus = (*fnRaspPayloadEventNotify) (connectionHandle, NumEvents, &RaspPayloadEvent);
				}
			}
			else
			{
				/* Check if PTS is on	*/
				if (raspEvent.pesMask & RASP_PAYLOAD_PES_EVENT_PTS)
				{
					RaspPayloadEvent.pesEventDescriptor	= RASP_PAYLOAD_PES_EVENT_PTS;
				}
				else
				{
					RaspPayloadEvent.pesEventDescriptor	= 0;
				}
				RaspPayloadEvent.esEventDescriptor		= raspEvent.picType;

				RaspPayloadEvent.pid					= raspEvent.pid;
				XI64SetLong(&RaspPayloadEvent.packet_number, raspEvent.packetNumHigh, raspEvent.packetNumLow);
				RaspPayloadEvent.timer					= lastEventTimer;
				XI64SetLong(&RaspPayloadEvent.pts, raspEvent.ptsHigh, raspEvent.ptsLow);
				RaspPayloadEvent.picType				= 0 ;
				/*
					sendMsgHighLevel(RHI_EXTAFTER_MSG, pRaspDesc->raspHighConHandle,
								"picType=%#x, pid=%#x, pktNum=%#x_%#x, pts=%#x_%#x",
								raspEvent.picType,
								raspEvent.pid,
								raspEvent.packetNumHigh,
								raspEvent.packetNumLow,
								raspEvent.ptsHigh,
								raspEvent.ptsLow);
				*/

				/*	This is relevant for MPEG2 only. In MPEG4, FIRST_RECORDED_PACKET arrives on tpHeaderMask 	*/
				if (pMasterContext->eventsReceived == 1)
				{	
					if(raspEvent.pesMask & COMMON_FIRST_RECORDED_PACKET)
					{
						RaspPayloadEvent.pesEventDescriptor |= COMMON_FIRST_RECORDED_PACKET;
					}
				}

				xStatus = (*fnRaspPayloadEventNotify) (connectionHandle, NumEvents, &RaspPayloadEvent);
			}
		}
		else
		{
			metaStatus  = closeRaspDb(
							(META_FILE_DIR)pMasterContext->inputDbName,
							&pMasterContext->dbFileHandle);
			pMasterContext->bDbOpen = XFALSE;
			pMasterContext->dbFileHandle = NULL_XTVFS_FILE_HANDLE;
		}
	}
#endif

	return(xStatus);
}

/******************************************************************************
 *
 * RaspLowStubOverflowNotify -- call RASP High Overflow Notify function
 *
 * This function calls the Overflow Notify function passed in by the RASP High
 * Level, passing it the specified parameters.
 *
 * INPUTS
 *		as specified for RASP_OVERFLOW_NOTIFY_FUNCTION
 *
 * OUTPUTS
 *		returns			as specified for RASP_OVERFLOW_NOTIFY_FUNCTION,
 *						or failure status if no Overflow Notify function
 *
 ******************************************************************************/
XSTATUS RaspLowStubOverflowNotify	(XCONNECTION			connectionHandle)
{

	if (fnRaspOverflowNotify == NULL)
	{
		return(XSTATUS_ERROR);
	}

	return((*fnRaspOverflowNotify) (connectionHandle));
}

/******************** GLOBAL RASP LOW STUB FUNCTIONS **************************/

XSTATUS RASPLDI_Reset(XCONNECTION connectionHandle)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;
	XCONNECTION				receivedConHandle;

	META_PRINT_1(moduleDebug,
				 "RASPLDI_Reset(%d)",
				 connectionHandle);

	metaStatus = McQReadEventFromQueue(RASP_HIGH_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_RASPLDI_RESET)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "RASPLDI_Reset: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_RESET);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.raspldiResetEvent.connectionHandle;
			if (receivedConHandle != connectionHandle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_Reset: connectionHandle, unxpected value: "
							 "connectionHandle=%d, expected=%d",
							 connectionHandle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,connectionHandle);
			}
		}
	}

	metaStatus = McQAreAllQueuesEmpty(&bAllQueuesEmpty);
	if (	(metaStatus == META_SUCCESS)
		&&	(bAllQueuesEmpty == XTRUE)
		)
	{
		metaStatus = McQReleaseSynchTestSem();
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						 "RASPLDI_Reset: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	return(eventQueue.perEventData.raspldiResetEvent.retValue);
}

/*===========================================================================*/
XSTATUS RASPLDI_Configure(XCONNECTION		connectionHandle,
						  TRIGGER_EXECUTOR	TriggerExecutor,
						  XUSHORT			eventHighWatermark,
						  XUSHORT			timeHighWatermark,
						  F_RASP_EV_MASK	pidIndependentEvents)
{
	META_STATUS					metaStatus;
	QUEUE_EVENT					eventQueue;
	XBOOL						bAllQueuesEmpty;
	XCONNECTION					receivedConHandle;
	TRIGGER_EXECUTOR			receivedTriggerExecutor;
    XUSHORT						receivedEventHighWatermark;
    XUSHORT						receivedTimeHighWatermark;
	F_RASP_EV_MASK				receivedPidIndependentEvents;

	META_PRINT_3(moduleDebug,
				 "RASPLDI_Configure(connection %d, trigger 0x%x, events 0x%x)",
				 connectionHandle,
				 TriggerExecutor,
				 pidIndependentEvents);

	metaStatus = McQReadEventFromQueue(RASP_HIGH_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_RASPLDI_CONFIGURE)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "RASPLDI_Configure: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_CONFIGURE);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.raspldiConfigureEvent.connectionHandle;
			if (receivedConHandle != connectionHandle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_Configure: connectionHandle, unxpected value: "
							 "connectionHandle=%d, expected=%d",
							 connectionHandle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,connectionHandle);
			}

			receivedTriggerExecutor = eventQueue.perEventData.raspldiConfigureEvent.triggerExecuter;
			if (receivedTriggerExecutor != TriggerExecutor)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_Configure: TriggerExecutor, unxpected value: "
							 "TriggerExecutor=%d, expected=%d",
							 TriggerExecutor,
							 receivedTriggerExecutor);
				CU_ASSERT_EQUAL(receivedTriggerExecutor,TriggerExecutor);
			}

			receivedEventHighWatermark = eventQueue.perEventData.raspldiConfigureEvent.eventHighWatermark;
			if (receivedEventHighWatermark != eventHighWatermark)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_Configure: eventHighWatermark, unxpected value: "
							 "eventHighWatermark=%d, expected=%d",
							 eventHighWatermark,
							 receivedEventHighWatermark);
				CU_ASSERT_EQUAL(receivedEventHighWatermark,eventHighWatermark);
			}

			receivedTimeHighWatermark = eventQueue.perEventData.raspldiConfigureEvent.timeHighWatermark;
			if (receivedTimeHighWatermark != timeHighWatermark)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_Configure: timeHighWatermark, unxpected value: "
							 "timeHighWatermark=%d, expected=%d",
							 timeHighWatermark,
							 receivedTimeHighWatermark);
				CU_ASSERT_EQUAL(receivedTimeHighWatermark,timeHighWatermark);
			}

			receivedPidIndependentEvents = eventQueue.perEventData.raspldiConfigureEvent.pidIndependentEvents;
			if (receivedPidIndependentEvents != pidIndependentEvents)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_Configure: pidIndependentEvents, unxpected value: "
							 "pidIndependentEvents=%d, expected=%d",
							 pidIndependentEvents,
							 receivedPidIndependentEvents);
				CU_ASSERT_EQUAL(receivedPidIndependentEvents,pidIndependentEvents);
			}
		}
	}

	metaStatus = McQAreAllQueuesEmpty(&bAllQueuesEmpty);
	if (	(metaStatus == META_SUCCESS)
		&&	(bAllQueuesEmpty == XTRUE)
		)
	{
		metaStatus = McQReleaseSynchTestSem();
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						 "RASPLDI_Configure: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	return(eventQueue.perEventData.raspldiConfigureEvent.retValue);
}

/*===========================================================================*/
XSTATUS RASPLDI_SetEventMask(XCONNECTION connectionHandle,
						XUCHAR FilterNum,
						XUSHORT pid,
						F_RASP_EV_MASK EventMask,
						F_RASP_EV_MASK PayloadMask)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;
	XCONNECTION				receivedConHandle;
	XUSHORT					receivedPid;
    F_RASP_EV_MASK			receivedEventMask;
    F_RASP_EV_MASK			receivedPayloadMask;

	META_PRINT_3(moduleDebug,
				 "RASPLDI_SetEventMask(connection %d, pid 0x%x, mask 0x%x)",
				 connectionHandle,
				 pid,
				 EventMask);

	metaStatus = McQReadEventFromQueue(RASP_HIGH_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_RASPLDI_SET_EVENT_MASK)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "RASPLDI_SetEventMask: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_SET_EVENT_MASK);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.raspldiSetEventMask.connectionHandle;
			if (receivedConHandle != connectionHandle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_SetEventMask: connectionHandle, unxpected value: "
							 "connectionHandle=%d, expected=%d",
							 connectionHandle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,connectionHandle);
			}

			receivedPid = eventQueue.perEventData.raspldiSetEventMask.pid;
			if (receivedPid != pid)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_SetEventMask: pid, unxpected value: "
							 "pid=%d, expected=%d",
							 pid,
							 receivedPid);
				CU_ASSERT_EQUAL(receivedPid,pid);
			}

			receivedEventMask = eventQueue.perEventData.raspldiSetEventMask.EventMask;
			if (receivedEventMask != EventMask)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_SetEventMask: EventMask, unxpected value: "
							 "EventMask=%d, expected=%d",
							 EventMask,
							 receivedEventMask);
				CU_ASSERT_EQUAL(receivedEventMask,EventMask);
			}

			receivedPayloadMask = eventQueue.perEventData.raspldiSetEventMask.PayloadMask;
			if (receivedPayloadMask != PayloadMask)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_SetEventMask: PayloadMask, unxpected value: "
							 "PayloadMask=%d, expected=%d",
							 PayloadMask,
							 receivedPayloadMask);
				CU_ASSERT_EQUAL(receivedPayloadMask,PayloadMask);
			}
		}
	}

	metaStatus = McQAreAllQueuesEmpty(&bAllQueuesEmpty);
	if (	(metaStatus == META_SUCCESS)
		&&	(bAllQueuesEmpty == XTRUE)
		)
	{
		metaStatus = McQReleaseSynchTestSem();
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						 "RASPLDI_SetEventMask: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	return(eventQueue.perEventData.raspldiSetEventMask.retValue);
}

/*===========================================================================*/
XSTATUS RASPLDI_SetEventNotifyFunction(
							XCONNECTION					connectionHandle,
							RASP_EVENT_NOTIFY_FUNCTION	RaspEventNotifyFunction)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;
	XCONNECTION				receivedConHandle;

	META_PRINT_1(moduleDebug,
				 "RASPLDI_SetEventNotifyFunction(%d)",
				 connectionHandle);

	metaStatus = McQReadEventFromQueue(RASP_HIGH_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_RASPLDI_SET_EVENT_NOTIFY_FUNC)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "RASPLDI_SetEventNotifyFunction: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_SET_EVENT_NOTIFY_FUNC);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.raspldiSetEventNotifyFunc.connectionHandle;
			if (receivedConHandle != connectionHandle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_SetEventNotifyFunction: connectionHandle, unxpected value: "
							 "connectionHandle=%d, expected=%d",
							 connectionHandle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,connectionHandle);
			}
		}
	}

	metaStatus = McQAreAllQueuesEmpty(&bAllQueuesEmpty);
	if (	(metaStatus == META_SUCCESS)
		&&	(bAllQueuesEmpty == XTRUE)
		)
	{
		metaStatus = McQReleaseSynchTestSem();
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						 "RASPLDI_SetEventNotifyFunction: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	fnRaspEventNotify = RaspEventNotifyFunction;

	return(eventQueue.perEventData.raspldiSetEventNotifyFunc.retValue);
}

/*===========================================================================*/
XSTATUS RASPLDI_SetOverflowNotifyFunction(
					XCONNECTION connectionHandle,
					RASP_OVERFLOW_NOTIFY_FUNCTION RaspOverflowNotifyFunction)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;
	XCONNECTION				receivedConHandle;

	META_PRINT_1(moduleDebug,
				 "RASPLDI_SetOverflowNotifyFunction(%d)",
				 connectionHandle);

	metaStatus = McQReadEventFromQueue(RASP_HIGH_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_RASPLDI_SET_OVERFLOW_FUNC)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "RASPLDI_SetOverflowNotifyFunction: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_SET_OVERFLOW_FUNC);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.raspldiSetOverflowFuncEvent.connectionHandle;
			if (receivedConHandle != connectionHandle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_SetOverflowNotifyFunction: connectionHandle, unxpected value: "
							 "connectionHandle=%d, expected=%d",
							 connectionHandle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,connectionHandle);
			}
		}
	}

	metaStatus = McQAreAllQueuesEmpty(&bAllQueuesEmpty);
	if (	(metaStatus == META_SUCCESS)
		&&	(bAllQueuesEmpty == XTRUE)
		)
	{
		metaStatus = McQReleaseSynchTestSem();
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						 "RASPLDI_SetOverflowNotifyFunction: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}
	
	fnRaspOverflowNotify = RaspOverflowNotifyFunction;

	return(eventQueue.perEventData.raspldiSetOverflowFuncEvent.retValue);
}

/*===========================================================================*/
XSTATUS RASPLDI_GetCapabilities(RASP_CAPS *RaspCaps)
{
	META_PRINT_0(moduleDebug,"RASPLDI_GetCapabilities()");
	*RaspCaps = raspCapabilities;
	return(XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS RASPLDI_Start(XCONNECTION connectionHandle)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;
	XCONNECTION				receivedConHandle;

	META_PRINT_1(moduleDebug,
				 "RASPLDI_Start(%d)",
				 connectionHandle);

	metaStatus = McQReadEventFromQueue(RASP_HIGH_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_RASPLDI_START)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "RASPLDI_Start: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_START);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.raspldiStartEvent.connectionHandle;
			if (receivedConHandle != connectionHandle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_Start: connectionHandle, unxpected value: "
							 "connectionHandle=%d, expected=%d",
							 connectionHandle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,connectionHandle);
			}
		}
	}
	metaStatus = McQAreAllQueuesEmpty(&bAllQueuesEmpty);
	if (	(metaStatus == META_SUCCESS)
		&&	(bAllQueuesEmpty == XTRUE)
		)
	{
		metaStatus = McQReleaseSynchTestSem();
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						 "RASPLDI_Start: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	return(eventQueue.perEventData.raspldiStartEvent.retValue);
}

/*===========================================================================*/
XSTATUS RASPLDI_GetTimerAndPacketNumber(XCONNECTION connectionHandle,
			     XULONG *time,
				 XULONG *PacketNumber)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;
	XCONNECTION				receivedConHandle;

	META_PRINT_1(moduleDebug,
				 "RASPLDI_GetTimerAndPacketNumber(%d)",
				 connectionHandle);

	metaStatus = McQReadEventFromQueue(RASP_HIGH_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_RASPLDI_GET_TIMER_AND_PKT)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "RASPLDI_GetTimerAndPacketNumber: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_START);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.raspldiGetTimerAndPktEvent.connectionHandle;
			if (receivedConHandle != connectionHandle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "RASPLDI_GetTimerAndPacketNumber: connectionHandle, unxpected value: "
							 "connectionHandle=%d, expected=%d",
							 connectionHandle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,connectionHandle);
			}
		}
	}
	metaStatus = McQAreAllQueuesEmpty(&bAllQueuesEmpty);
	if (	(metaStatus == META_SUCCESS)
		&&	(bAllQueuesEmpty == XTRUE)
		)
	{
		metaStatus = McQReleaseSynchTestSem();
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_0(META_MESSAGE_ERROR,
						 "RASPLDI_GetTimerAndPacketNumber: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	/*	Return 1 tick and 1 packet after the last event.	*/
	*time			= lastEventTimer + 1;
	*PacketNumber	= pLastEventPacket->packetNumber + 1;

	META_PRINT_3(moduleDebug,
				 "RASPLDI_GetTimerAndPacketNumber(%d) returning time=%u, packet=%u.",
				 connectionHandle,
				 *time,
				 *PacketNumber);

	return(eventQueue.perEventData.raspldiGetTimerAndPktEvent.retValue);
}

/*===========================================================================*/
XSTATUS RASPLDI_GetTSPayload(XCONNECTION connectionHandle,
			    XULONG PacketNumber,
                XUCHAR *Buffer)
{
	XSTATUS					xStatus;
	EVENT_PACKET		   *pEventPacket;

	/*
	  Look for this packet number among those of the NUM_PAYLOAD_BUFFERS most
	  recent events.  If found, return the payload.
	 */
	for (pEventPacket = &aLastEventPacket[0];
		 pEventPacket < &aLastEventPacket[NUM_PAYLOAD_BUFFERS];
		 pEventPacket++)
	{
		if (pEventPacket->packetNumber == PacketNumber)
		{
			if (pEventPacket->payloadLength > 0)
			{
				memcpy(Buffer, pEventPacket->payload, pEventPacket->payloadLength);
				xStatus = XSTATUS_OK;
			}
			else
			{
				META_PRINT_1(moduleDebug,
							 "RASPLDI_GetTSPayload: No payload for event at packet %u!",
							 PacketNumber);
				xStatus = XSTATUS_ERROR;
			}
			/*
			  Allow events to be added up to this point, since we've read this
			  one's payload.
			 */
			pEventPacketLimit = pEventPacket;
			return(xStatus);
		}
	}

	/*
	  PacketNumber was not the packet number of any of the NUM_PAYLOAD_BUFFERS
	  most recent events.  Call that an error.
	 */
	META_PRINT_1(moduleDebug,
				 "RASPLDI_GetTSPayload: No event for packet %u!",
				 PacketNumber);
	return(XSTATUS_ERROR);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * RaspLowStubStat -- print information about a context
 *
 * This function shows the current status of a context.
 *
 * INPUTS
 *		context				Context number
 *
 * OUTPUTS
 *		returns			XSTATUS
 *
 ******************************************************************************/

XSTATUS RaspLowStubStat	(int				fullStat)
{

	return(0);
}

/******************** LOCAL FUNCTIONS *****************************************/


/******************************************************************************
*
* getMasterContext -- get pointer to a Master Context
*
* This function returns a pointer to a Master Context Descriptor, after checking that
* the Context Handle is valid.
*
* INPUTS
*		masterConHandle		Master Context number
*
* OUTPUTS
*		returns				META_SUCCESS if successful,
*							failure status if an error occurred
*		ppMasterContext				-> Context Descriptor if successful
*
******************************************************************************/
static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
									 RASP_STUB_MASTER_CONTEXT  **ppMasterContext)
{
	META_STATUS					metaStatus;
	META_CONTEXT_OFF			contextOff;

	/*
	Get the Context's Offset, returning failure if the Handle is not in the
	array.
	*/
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		*ppMasterContext = NULL;
		return(metaStatus);
	}

	*ppMasterContext = &aContextMasterDesc[contextOff];
	return(META_SUCCESS);
}

/******************************************************************************
*
* getMasterContextByXcon -- get pointer to a Master Context
*
* This function returns a pointer to a Master Context Descriptor, after checking that
* the Context Handle is valid.
*
* INPUTS
*		masterConHandle		Master Context number
*
* OUTPUTS
*		returns				META_SUCCESS if successful,
*							failure status if an error occurred
*		ppMasterContext				-> Context Descriptor if successful
*
******************************************************************************/
static META_STATUS getMasterContextByXcon	(XCONNECTION				xconRecord,
											 RASP_STUB_MASTER_CONTEXT  **ppMasterContext)
{		
	META_STATUS		metaStatus;
	int				i;
	XBOOL			bContextFound;

	metaStatus = META_SUCCESS;
	bContextFound = XFALSE;

	for(i=0; (i < META_MAX_CONTEXTS) && (bContextFound == XFALSE); i++)
	{
		if (aContextMasterDesc[i].xconRecord == xconRecord)
		{
			bContextFound = XTRUE;
			*ppMasterContext = &aContextMasterDesc[i];
		}
	}

	if (bContextFound == XFALSE)
	{
		metaStatus = META_FAILURE;
	}

	return(metaStatus);
}