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
#define FILE_NAME			"metaCunit_writeToQueue.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "CUnit.h"
#include "Automated.h"

#include "ndstypes.h"
#include "ca_meta.h"
#include "raspldi.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "metaCunit_testQueue.h"
#include "metaCunit_recordings.h"
#include "rasp_low_stub.h"
#include "metaCunit_writeToQueue.h"

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

/*===========================================================================*/
META_STATUS	McWTQMetacaRecGetFixedDataEvent(
									XCONNECTION		xconRecord,
									NDS_BYTE		*pFixedData,
									int				fixedDataLength,
									int				retValGetFixedData)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	METACA_REC_GET_FIXED_DATA_EVENT			*pMetacaRecGetFixedDataEvent;

	queueEvent.eventId = EVENT_METACA_REC_GET_FIXED_DATA;
	pMetacaRecGetFixedDataEvent = &(queueEvent.perEventData.metacaRecGetFixedDataEvent);
	pMetacaRecGetFixedDataEvent->x_connection = xconRecord;
	pMetacaRecGetFixedDataEvent->data = pFixedData;
	pMetacaRecGetFixedDataEvent->data_length = fixedDataLength;
	pMetacaRecGetFixedDataEvent->retValue = retValGetFixedData;

	metaStatus = McQWriteEventToQueue(XMD_VER_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQMetacaPlayGiveFixedDataEvent(
									XCONNECTION		xconPlay,
									NDS_BYTE		*pFixedData,
									int				fixedDataLength,
									int				retValGiveFixedData)
{
	META_STATUS			metaStatus;	
	QUEUE_EVENT			queueEvent;
	METACA_PLAY_GIVE_FIXED_DATA_EVENT	*pMetacaPlayGiveFixedDataEvent;

	queueEvent.eventId = EVENT_METACA_PLAY_GIVE_FIXED_DATA;
	pMetacaPlayGiveFixedDataEvent = &(queueEvent.perEventData.metacaPlayGiveFixedDataEvent);
	pMetacaPlayGiveFixedDataEvent->x_connection = xconPlay;
	pMetacaPlayGiveFixedDataEvent->data = pFixedData;
	pMetacaPlayGiveFixedDataEvent->data_length = fixedDataLength;
	pMetacaPlayGiveFixedDataEvent->retValue = retValGiveFixedData;

	metaStatus = McQWriteEventToQueue(XMD_VER_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQRaspldiResetEvent(
							XCONNECTION		xconRecord,
							XSTATUS			retValRaspReset)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	RASPLDI_RESET_EVENT				*pRaspldiResetEvent;

	queueEvent.eventId = EVENT_RASPLDI_RESET;
	pRaspldiResetEvent = &(queueEvent.perEventData.raspldiResetEvent);
	pRaspldiResetEvent->connectionHandle = xconRecord;
	pRaspldiResetEvent->retValue = retValRaspReset;

	metaStatus = McQWriteEventToQueue(RASP_HIGH_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQRaspldiConfigureEvent(
									XCONNECTION				xconRecord,
									TRIGGER_EXECUTOR		triggerExecuter,
									XUSHORT					eventHighWatermark,
									XUSHORT					timeHighWatermark,
									F_RASP_EV_MASK			pidIndependentEvents,
									XSTATUS					retValRaspCofigure)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	RASPLDI_CONFIGURE_EVENT			*pRaspldiConfigureEvent;

	queueEvent.eventId = EVENT_RASPLDI_CONFIGURE;
	pRaspldiConfigureEvent = &(queueEvent.perEventData.raspldiConfigureEvent);
	pRaspldiConfigureEvent->connectionHandle = xconRecord;
	pRaspldiConfigureEvent->triggerExecuter = triggerExecuter;
	pRaspldiConfigureEvent->eventHighWatermark = eventHighWatermark;
	pRaspldiConfigureEvent->timeHighWatermark = timeHighWatermark;
	pRaspldiConfigureEvent->pidIndependentEvents = pidIndependentEvents;
	pRaspldiConfigureEvent->retValue = retValRaspCofigure;

	metaStatus = McQWriteEventToQueue(RASP_HIGH_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McWTQRaspldiSetEventMask(	
								XCONNECTION			xconRecord,
								XUSHORT				pid,
								F_RASP_EV_MASK		eventMask,
								F_RASP_EV_MASK		payloadMask,
								XSTATUS				retValRaspSetEventMask)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	RASPLDI_SET_EVENT_MASK_EVENT		*pRaspldiSetEventMask;

	queueEvent.eventId = EVENT_RASPLDI_SET_EVENT_MASK;
	pRaspldiSetEventMask = &(queueEvent.perEventData.raspldiSetEventMask);
	pRaspldiSetEventMask->connectionHandle = xconRecord;
	pRaspldiSetEventMask->pid = pid;
	pRaspldiSetEventMask->EventMask = eventMask;
	pRaspldiSetEventMask->PayloadMask = payloadMask;
	pRaspldiSetEventMask->retValue = retValRaspSetEventMask;

	metaStatus = McQWriteEventToQueue(RASP_HIGH_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQRaspldiSetEventNotifyFunc(
									XCONNECTION		xconRecord,
									XSTATUS			retValRaspEventNotifyFunc)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	RASPLDI_SET_EVENT_NOTIFY_FUNC_EVENT		*pRaspldiSetEventNotifyFunc;

	queueEvent.eventId = EVENT_RASPLDI_SET_EVENT_NOTIFY_FUNC;
	pRaspldiSetEventNotifyFunc = &(queueEvent.perEventData.raspldiSetEventNotifyFunc);
	pRaspldiSetEventNotifyFunc->connectionHandle = xconRecord;
	pRaspldiSetEventNotifyFunc->retValue = retValRaspEventNotifyFunc;

	metaStatus = McQWriteEventToQueue(RASP_HIGH_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQRaspldiSetOverflowFuncEvent(
									XCONNECTION		xconRecord,
									XSTATUS			retValRaspOverflowFunc)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	RASPLDI_SET_OVERFLOW_FUNC_EVENT			*pRaspldiSetOverflowFuncEvent;

	queueEvent.eventId = EVENT_RASPLDI_SET_OVERFLOW_FUNC;
	pRaspldiSetOverflowFuncEvent = &(queueEvent.perEventData.raspldiSetOverflowFuncEvent);
	pRaspldiSetOverflowFuncEvent->connectionHandle = xconRecord;
	pRaspldiSetOverflowFuncEvent->retValue = retValRaspOverflowFunc;

	metaStatus = McQWriteEventToQueue(RASP_HIGH_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQRaspldiStartEvent(
							XCONNECTION		xconRecord,
							XSTATUS			retValRaspStart)
{
	META_STATUS				metaStatus;	
	QUEUE_EVENT				queueEvent;
	RASPLDI_START_EVENT		*pRaspldiStartEvent;

	queueEvent.eventId = EVENT_RASPLDI_START;
	pRaspldiStartEvent = &(queueEvent.perEventData.raspldiStartEvent);
	pRaspldiStartEvent->connectionHandle = xconRecord;
	pRaspldiStartEvent->retValue = retValRaspStart;

	metaStatus = McQWriteEventToQueue(RASP_HIGH_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQRaspldiGetTimerAndPacketNumber(
										XCONNECTION		xconRecord,
										XSTATUS			retValRaspGetTimerAndPkt)
{
	META_STATUS				metaStatus;	
	QUEUE_EVENT				queueEvent;
	RASPLDI_GET_TIMER_AND_PKT_EVENT			*pRaspldiGetTimerAndPktEvent;

	queueEvent.eventId = EVENT_RASPLDI_GET_TIMER_AND_PKT;
	pRaspldiGetTimerAndPktEvent = &(queueEvent.perEventData.raspldiGetTimerAndPktEvent);
	pRaspldiGetTimerAndPktEvent->connectionHandle = xconRecord;
	pRaspldiGetTimerAndPktEvent->retValue = retValRaspGetTimerAndPkt;

	metaStatus = McQWriteEventToQueue(RASP_HIGH_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQXmwConnGetFromTagEvent(
									XCONNECTION		xconnection,
									XSTATUS			retValXmwGetFromTag)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	META_QUEUE_HANDLE				queueHandle;
	XMW_CONN_GET_FROM_TAG_EVENT		*pXmwConnGetFromTagEvent;

	metaStatus = McQGetPassiveCallQueueToReadFrom(
							GET_FROM_TAG_QUEUE_TO_READ_FROM,
							&queueHandle);

	queueEvent.eventId = EVENT_XMW_CONN_GET_FROM_TAG;
	pXmwConnGetFromTagEvent = &(queueEvent.perEventData.xmwConnGetFromTagEvent);
	pXmwConnGetFromTagEvent->connectionHandle = xconnection;
	pXmwConnGetFromTagEvent->retValue = retValXmwGetFromTag;

	metaStatus = McQWriteEventToQueue(queueHandle,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQXmwConnGetStreamCompInfoEvent(
									XCONNECTION				xconnection,
									XSTREAM_TRANSPORT_TYPE	transportType,
									XSTREAM_SYSTEM_TYPE		systemType,
									XSTREAM_ENCODING_TYPE	encodingType,
									XSTREAM_DEFINITION_TYPE	definitionType,
									XUSHORT					esPid,
									MW_XSTREAM_TYPE			streamType,
									XBOOL        			bIsRunning,
									XSTATUS					retValXmwGetStreamComp)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	META_QUEUE_HANDLE				queueHandle;
	XMW_CONN_GET_STREAM_COMP_INFO_EVENT		*pXmwConnGetStreamCompInfoEvent;

	metaStatus = McQGetPassiveCallQueueToReadFrom(
						GET_STREAM_COMP_INFO_QUEUE_TO_READ_FROM,
						&queueHandle);

	queueEvent.eventId = EVENT_XMW_CONN_GET_STREAM_COMP_INFO;
	pXmwConnGetStreamCompInfoEvent = &(queueEvent.perEventData.xmwConnGetStreamCompInfoEvent);
	pXmwConnGetStreamCompInfoEvent->connectionHandle = xconnection;
	pXmwConnGetStreamCompInfoEvent->componentRef.stream_type = streamType;		
	pXmwConnGetStreamCompInfoEvent->bIsRunning = bIsRunning;							
	pXmwConnGetStreamCompInfoEvent->componentInfo.stream_info.transport_type = transportType;
	pXmwConnGetStreamCompInfoEvent->componentInfo.stream_info.system_type = systemType;
	pXmwConnGetStreamCompInfoEvent->componentInfo.encoding_type = encodingType;
	pXmwConnGetStreamCompInfoEvent->componentInfo.definition_type = definitionType;
	pXmwConnGetStreamCompInfoEvent->componentInfo.pid = esPid;
	pXmwConnGetStreamCompInfoEvent->componentInfo.component_data.stream_type = streamType;
	pXmwConnGetStreamCompInfoEvent->retValue = retValXmwGetStreamComp;

	metaStatus = McQWriteEventToQueue(queueHandle,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQXmwTimeGetCurrentEvent(
									XTIME			currentTime,
									XSTATUS			retValXmwGetCurrent)
{
	META_STATUS						metaStatus;	
	QUEUE_EVENT						queueEvent;
	XMW_TIME_GET_CURRENT_EVENT		*pXmwTimeGetCurrentEvent;

	queueEvent.eventId = EVENT_XMW_TIME_GET_CURRENT;
	pXmwTimeGetCurrentEvent = &(queueEvent.perEventData.xmwTimeGetCurrentEvent);
	pXmwTimeGetCurrentEvent->currentTime = currentTime;
	pXmwTimeGetCurrentEvent->retValue = retValXmwGetCurrent;

	metaStatus = McQWriteEventToQueue(TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQRecStartNotify()
{
	META_STATUS			metaStatus;	
	QUEUE_EVENT			queueEvent;

	queueEvent.eventId = EVENT_REC_START_NOTIFY;

	metaStatus = McQWriteEventToQueue(TEST_QUEUE,&queueEvent);

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS McWTQRecStopNotify(META_CONTEXT		contextHandle)
{
	META_STATUS					metaStatus;	
	QUEUE_EVENT					queueEvent;
	META_QUEUE_HANDLE			queueHandle;
	REC_STOP_NOTIFY_EVENT		*pRecStopNotifyEvent;

	metaStatus = McQGetPassiveCallQueueToReadFrom(
							FN_REC_STOP_NOTIFY_QUEUE_TO_READ_FROM,
							&queueHandle);
	
	if (metaStatus == META_SUCCESS)
	{
		queueEvent.eventId = EVENT_REC_STOP_NOTIFY;
		pRecStopNotifyEvent = &(queueEvent.perEventData.recStopNotifyEvent);
		pRecStopNotifyEvent->contextHandle = contextHandle;

		metaStatus = McQWriteEventToQueue(queueHandle,&queueEvent);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQPlayPmtNotifyEvent(
								META_CONTEXT		contextHandle,
								char				*pPmtData,
								int					pmtDataLength)
{
	META_STATUS			metaStatus;	
	QUEUE_EVENT			queueEvent;
	PLAY_PMT_NOTIFY_EVENT		*pPlayPmtNotifyEvent;

	queueEvent.eventId = EVENT_PLAY_PMT_NOTIFY;
	pPlayPmtNotifyEvent = &(queueEvent.perEventData.playPmtNotifyEvent);
	pPlayPmtNotifyEvent->contextHandle = contextHandle;
	pPlayPmtNotifyEvent->pPmtData = pPmtData;
	pPlayPmtNotifyEvent->pmtDataLength = pmtDataLength;

	metaStatus = McQWriteEventToQueue(PLAY_POSITION_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQPlayRangeNotifyEvent(
								META_CONTEXT		contextHandle,
								META_PACKET_NUM		rangeStartPktNum,
								META_PACKET_NUM		rangeEndPktNum)
{
	META_STATUS			metaStatus;	
	QUEUE_EVENT			queueEvent;
	META_QUEUE_HANDLE	queueHandle;
	PLAY_RANGE_NOTIFY_EVENT			*pPlayRangeNotifyEvent;

	metaStatus = McQGetPassiveCallQueueToReadFrom(
							FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
							&queueHandle);

	if (metaStatus == META_SUCCESS)
	{
		queueEvent.eventId = EVENT_PLAY_RANGE_NOTIFY;
		pPlayRangeNotifyEvent = &(queueEvent.perEventData.playRangeNotifyEvent);
		pPlayRangeNotifyEvent->contextHandle = contextHandle;
		pPlayRangeNotifyEvent->rangeStartPktNum = rangeStartPktNum;
		pPlayRangeNotifyEvent->rangeEndPktNum = rangeEndPktNum;

		metaStatus = McQWriteEventToQueue(queueHandle,&queueEvent);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQPrepareCw(
					XULONG				playVerContextHandle,
					XUSHORT				ecmPid,
					int					pecmPolarity,
					META_PACKET_NUM		pecmPacketNum,
					NDS_BYTE			indexInfo,
					int					retValuePrepareCw)
{
	META_STATUS			metaStatus;	
	QUEUE_EVENT			queueEvent;
	METACA_PREPARE_CW_EVENT			*pMetacaPrepareCwEvent;

	queueEvent.eventId = EVENT_METACA_PREPARE_CW;
	pMetacaPrepareCwEvent = &(queueEvent.perEventData.metacaPrepareCwEvent);
	pMetacaPrepareCwEvent->playVerContextHandle = playVerContextHandle;
	pMetacaPrepareCwEvent->ecmPid = ecmPid;
	pMetacaPrepareCwEvent->pecmPolarity = pecmPolarity;
	pMetacaPrepareCwEvent->pecmPacketNum = pecmPacketNum;
	pMetacaPrepareCwEvent->indexInfo = indexInfo;
	pMetacaPrepareCwEvent->retValue = retValuePrepareCw;

	metaStatus = McQWriteEventToQueue(XMD_VER_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McWTQApplyCw(
					XULONG				playVerContextHandle,
					XUSHORT				ecmPid,
					int					pecmPolarity,
					META_PACKET_NUM		pecmPacketNum,
					NDS_BYTE			indexInfo)
{
	META_STATUS			metaStatus;	
	QUEUE_EVENT			queueEvent;
	METACA_APPLY_CW_EVENT			*pMetacaApplyCwEvent;

	queueEvent.eventId = EVENT_METACA_APPLY_CW;
	pMetacaApplyCwEvent = &(queueEvent.perEventData.metacaApplyCwEvent);
	pMetacaApplyCwEvent->playVerContextHandle = playVerContextHandle;
	pMetacaApplyCwEvent->ecmPid = ecmPid;
	pMetacaApplyCwEvent->pecmPolarity = pecmPolarity;
	pMetacaApplyCwEvent->pecmPacketNum = pecmPacketNum;
	pMetacaApplyCwEvent->indexInfo = indexInfo;

	metaStatus = McQWriteEventToQueue(XMD_VER_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McWTQGetRaspEvent(	
								META_EXT_RASP_HANDLE		raspHandle,
								META_EXT_RASP_USER_COOKIE	cookie)
{
	META_STATUS				metaStatus;	
	QUEUE_EVENT				queueEvent;
	GET_RASP_EVENT_EVENT	*pGetRaspEvent;

	queueEvent.eventId = EVENT_GET_RASP_EVENT;
	pGetRaspEvent = &(queueEvent.perEventData.getRaspEventEvent);
	pGetRaspEvent->raspHandle = raspHandle;
	pGetRaspEvent->cookie = cookie;

	metaStatus = McQWriteEventToQueue(RASP_HIGH_TASK_TEST_QUEUE,&queueEvent);

	return (metaStatus);
}

