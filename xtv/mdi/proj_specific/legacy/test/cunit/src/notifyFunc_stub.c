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
#define FILE_NAME			"notifyFunc_stub.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "CUnit.h"
#include "Automated.h"

#include "ndstypes.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "metaCunit_testQueue.h"
#include "meta_rsp.h"
#include "meta_sup.h"
#include "meta_var.h"
#include "meta_sri.h"
#include "notifyFunc_stub.h"
#include "metaCunit_recordings.h"

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

/******************** LOCAL FUNCTION PROTOTYPES *******************************/
void fnRecordStartNotify(META_CONTEXT			contextHandle,
						 XCONNECTION			connectionHandle,
						 META_FILE_DIR			directoryHandle);

void fnRecordErrorNotify(
					META_CONTEXT		contextHandle,
					META_ERROR_TYPE		errorType,
					META_STATUS			errorStatus,
					META_PACKET_NUM		packetNumber,
					META_TIME			time);

void fnRecordStopNotify(META_CONTEXT		contextHandle);

void fnPlayPmtNotify (
				META_CONTEXT			contextHandle,
				const void				*pPmtData,
				int						pmtDataLength,
				META_PACKET_NUM			startPacketNumber);

void fnPlayErrorNotify (META_CONTEXT			contextHandle,
						META_ERROR_TYPE			errorType,
						META_STATUS				errorStatus,
						META_PACKET_NUM			packetNumber,
						META_TIME				time);

void fnPlayRangeNotify (
					META_CONTEXT			contextHandle,
					META_PACKET_NUM			rangeStartPktNum,
					META_PACKET_NUM			rangeEndPktNum,
					META_PACKET_NUM			currentPacketNumber,
					META_TIME				currentTime);

void fnPlayCutNotify(
				META_CONTEXT			contextHandle,
				META_PACKET_NUM			cutPacketNumber,
				META_TIME				cutTime);

META_STATUS xconTypeListener(
				XCONNECTION				xconHandle,
				XCON_TYPE				*pXconType);

#ifdef META_BDL
void raspEventListener(	META_EXT_RASP_HANDLE	raspHandle,
						META_EXT_RASP_EVENT_TYPE	raspEventType,
						META_EXT_RASP_EVENT_INFO	raspEventInfo,
						META_EXT_RASP_USER_COOKIE	cookie);
#endif

#ifdef META_BDL
void raspFreeListener(	META_EXT_RASP_HANDLE		raspHandle,
						META_EXT_RASP_USER_COOKIE	cookie);

#endif
/******************** GLOBAL FUNCTIONS ****************************************/

int NotifyStubInit()
{
	META_STATUS			metaStatus;

	if ((metaStatus = MetaRegAppRecordNotify(fnRecordStartNotify, fnRecordStopNotify)) != META_SUCCESS)
	{
		META_PRINT_1(META_MESSAGE_ERROR,
					 "NotifyStubInit: MetaRegAppRecordNotify status = %d!", 
					 metaStatus);
	}

/*	Do we want to add this to the test?	It is called by meta_ver...*/
/*
	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaRegAppPlayNotify(fnPlayOpenNotify, fnCloseNotify)) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "NotifyStubInit: MetaRegAppRecordNotify status = %d!", 
						 metaStatus);
		}
	}
*/

	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaRegRecordErrorNotify(fnRecordErrorNotify)) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "NotifyStubInit: MetaRegRecordErrorNotify status = %d!", 
						 metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaRegPlayPmtNotify(fnPlayPmtNotify)) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "NotifyStubInit: MetaRegPlayPmtNotify status = %d!", 
						 metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaRegPlayErrorNotify(fnPlayErrorNotify)) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "NotifyStubInit MetaRegPlayErrorNotify status = %d!", 
						 metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaRegPlayRangeNotify(fnPlayRangeNotify)) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "NotifyStubInit: MetaRegPlayRangeNotify status = %d!", 
						 metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaRegPlayCutNotify(fnPlayCutNotify)) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "NotifyStubInit: MetaRegPlayCutNotify status = %d!", 
						 metaStatus);
		}
	}

#ifdef META_BDL
	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = MetaSrvRegXConnTypeNotify(xconTypeListener)) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "NotifyStubInit: MetaSrvRegXConnTypeNotify status = %d!", 
						 metaStatus);
		}
	}	
#endif
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	RegisterRaspListeners(	XCONNECTION 				xconHandle,
									META_EXT_RASP_USER_COOKIE	cookie,
									META_EXT_RASP_HANDLE		*pRaspHandle)
{
	
#ifdef META_BDL
	return META_EXT_RASP_RegisterRaspListeners(
										xconHandle, 
										raspEventListener,
										raspFreeListener,
										cookie,
										pRaspHandle);
#else
	return META_SUCCESS;
#endif
}
/*===========================================================================*/
void fnRecordStartNotify(META_CONTEXT			contextHandle,
						 XCONNECTION			connectionHandle,
						 META_FILE_DIR			directoryHandle)
{

	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_PRINT_2  (moduleDebug, "fnRecordStartNotify (con=%#x, xcon=%u)",
				  contextHandle,
				  connectionHandle);


	/*	get master context info - to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										contextHandle, 
										XTRUE, 
										&masterConInfo);

	if (	(metaStatus == META_SUCCESS)
		&&	(	(masterConInfo.actionType == META_ACTION_TYPE_PDL)
			||	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING)))
	{
		return;
	}

	metaStatus = McQReadEventFromQueue(TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_REC_START_NOTIFY)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "fnRecordStartNotify: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_REC_START_NOTIFY);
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
						 "fnRecordStartNotify: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}
}

/*===========================================================================*/
void fnRecordErrorNotify	(META_CONTEXT			contextHandle,
							 META_ERROR_TYPE		errorType,
							 META_STATUS			errorStatus,
							 META_PACKET_NUM		packetNumber,
							 META_TIME				time)
{
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	META_PRINT_5(moduleDebug,
				"fnRecordErrorNotify(context=%#x, type=%u, status=%u, packet=%s, time=%s)",
				contextHandle,
				errorType,
				errorStatus,
				MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				MetaUtlXi64ToHex(time, hex64Buffer2));
}

/*===========================================================================*/
void fnRecordStopNotify(META_CONTEXT		contextHandle)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	META_QUEUE_HANDLE		queueHandle;
	XBOOL					bAllQueuesEmpty;
	MASTER_CONTEXT_INFO		masterConInfo;

	META_PRINT_1(moduleDebug,
				"fnRecordStopNotify(context=%#x)",
				contextHandle);

	/*	get master context info - to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										contextHandle, 
										XTRUE, 
										&masterConInfo);

	if (	(metaStatus == META_SUCCESS)
		&&	(	(masterConInfo.actionType == META_ACTION_TYPE_PDL)
			||	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING)))
	{
		return;
	}

	metaStatus = McQGetPassiveCallQueueToReadFrom(
								FN_REC_STOP_NOTIFY_QUEUE_TO_READ_FROM,
								&queueHandle);

	metaStatus = McQReadEventFromQueue(queueHandle,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_REC_STOP_NOTIFY)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "fnRecordStopNotify: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_REC_START_NOTIFY);
		}
		else if (contextHandle != eventQueue.perEventData.recStopNotifyEvent.contextHandle)
		{
			META_PRINT_2(META_MESSAGE_ERROR,
						 "fnRecordStopNotify: contextHandle, unxpected value: "
						 "contextHandle=%#x, expected=%#x",
						 contextHandle,
						 eventQueue.perEventData.recStopNotifyEvent.contextHandle);
			CU_ASSERT_EQUAL(eventQueue.perEventData.recStopNotifyEvent.contextHandle,contextHandle);
		}
		
		metaStatus = McQSetPassiveCallQueueToReadFrom(
								FN_REC_STOP_NOTIFY_QUEUE_TO_READ_FROM,
								INVALID_QUEUE);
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
						 "fnRecordStopNotify: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}
}

/*===========================================================================*/
void fnPlayPmtNotify (
				META_CONTEXT			contextHandle,
				const void				*pPmtData,
				int						pmtDataLength,
				META_PACKET_NUM			startPacketNumber)
{
	
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	char					*pReceivedPmtData;
	int						receivedPmtDataLength;
	XBOOL					bAllQueuesEmpty;
	META_HEX64				hex64Buffer;
	
	META_PRINT_3(moduleDebug,
				"fnPlayPmtNotify(context=%#x, startPacket=%s, length=%d)",
				contextHandle,
				MetaUtlXi64ToHex(startPacketNumber, hex64Buffer),
				pmtDataLength);

	metaStatus = McQReadEventFromQueue(PLAY_POSITION_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_PLAY_PMT_NOTIFY)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "fnPlayPmtNotify: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_PLAY_PMT_NOTIFY);
		}
		else
		{
			receivedPmtDataLength = eventQueue.perEventData.playPmtNotifyEvent.pmtDataLength;
			if (receivedPmtDataLength != pmtDataLength)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "fnPlayPmtNotify: pmtDataLength, unxpected value: "
							 "pmtDataLength=%d, expected=%d",
							 pmtDataLength,
							 receivedPmtDataLength);
				CU_ASSERT_EQUAL(receivedPmtDataLength,pmtDataLength);
			}

			pReceivedPmtData = eventQueue.perEventData.playPmtNotifyEvent.pPmtData;
			if (strcmp(pReceivedPmtData,pPmtData))
			{
				META_PRINT_2(META_MESSAGE_ERROR,
						 "fnPlayPmtNotify: pPmtData, unxpected value: "
						 "pPmtData=%s, expected=%s",
						 pPmtData,
						 pReceivedPmtData);
				CU_ASSERT_STRING_EQUAL(pReceivedPmtData,pPmtData);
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
						 "fnPlayPmtNotify: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}
}

/*===========================================================================*/
void fnPlayErrorNotify	(META_CONTEXT			contextHandle,
						 META_ERROR_TYPE		errorType,
						 META_STATUS			errorStatus,
						 META_PACKET_NUM		packetNumber,
						 META_TIME				time)
{
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	META_PRINT_5(moduleDebug,
				"fnPlayErrorNotify(context=%#x, type=%u, status=%, packet=%s, time=%s)",
				contextHandle,
				errorType,
				errorStatus,
				MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				MetaUtlXi64ToHex(time, hex64Buffer2));
}

/*===========================================================================*/
void fnPlayRangeNotify (
					META_CONTEXT			contextHandle,
					META_PACKET_NUM			rangeStartPktNum,
					META_PACKET_NUM			rangeEndPktNum,
					META_PACKET_NUM			currentPacketNumber,
					META_TIME				currentTime)
{
	
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	META_QUEUE_HANDLE		queueHandle;
	META_PACKET_NUM			receivedRangeStartPktNum;
	META_PACKET_NUM			receivedRangeEndPktNum;
	XBOOL					bAllQueuesEmpty;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;

	META_PRINT_5(moduleDebug,
				"fnPlayRangeNotify(contxt=%#x,pkt=%s,time=%s,(range=%s:%s))",
				contextHandle,
				MetaUtlXi64ToHex(currentPacketNumber, hex64Buffer),
				MetaUtlXi64ToHex(currentTime, hex64Buffer2),
				MetaUtlXi64ToHex(rangeStartPktNum, hex64Buffer3),
				MetaUtlXi64ToHex(rangeEndPktNum, hex64Buffer4));

	metaStatus = McQGetPassiveCallQueueToReadFrom(
								FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
								&queueHandle);

	metaStatus = McQReadEventFromQueue(queueHandle,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_PLAY_RANGE_NOTIFY)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "fnPlayRangeNotify: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_PLAY_RANGE_NOTIFY);
		}
		else
		{
			XI64Set(&receivedRangeStartPktNum, &eventQueue.perEventData.playRangeNotifyEvent.rangeStartPktNum);
			if (!XI64Equal(&receivedRangeStartPktNum, &rangeStartPktNum))
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "fnPlayRangeNotify: rangeStartPktNum, unxpected value: "
							 "rangeStartPktNum=%s, expected=%s",
							 MetaUtlXi64ToHex(rangeStartPktNum, hex64Buffer),
							 MetaUtlXi64ToHex(receivedRangeStartPktNum, hex64Buffer2));
				CU_FAIL("fnPlayRangeNotify()receivedRangeStartPktNum and rangeStartPktNum are NOT equel.");
			}

			XI64Set(&receivedRangeEndPktNum, &eventQueue.perEventData.playRangeNotifyEvent.rangeEndPktNum);
			if (!XI64Equal(&receivedRangeEndPktNum, &rangeEndPktNum))
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "fnPlayRangeNotify: rangeEndPktNum, unxpected value: "
							 "rangeEndPktNum=%s, expected=%s",
							 MetaUtlXi64ToHex(rangeEndPktNum, hex64Buffer),
							 MetaUtlXi64ToHex(receivedRangeEndPktNum, hex64Buffer2));
				CU_FAIL("fnPlayRangeNotify()receivedRangeEndPktNum and rangeEndPktNum are NOT equel.");
			}
		}

		/*metaStatus = McQSetPassiveCallQueueToReadFrom(
								FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
								INVALID_QUEUE);*/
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
						 "fnPlayRangeNotify: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}
}

/*===========================================================================*/
void fnPlayCutNotify(
				META_CONTEXT			contextHandle,
				META_PACKET_NUM			cutPacketNumber,
				META_TIME				cutTime)
{

	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	META_PRINT_3(moduleDebug,
				"fnPlayCutNotify(context=%#x, packet=%s, time=%s)",
				contextHandle,
				MetaUtlXi64ToHex(cutPacketNumber, hex64Buffer),
				MetaUtlXi64ToHex(cutTime, hex64Buffer2));

}

/*===========================================================================*/
#ifdef META_BDL
META_STATUS xconTypeListener(
				XCONNECTION				xconHandle,
				XCON_TYPE				*pXconType)
{
	if (xconHandle == BDL_XCON)
	{
		META_PRINT_1(moduleDebug,
				"xconTypeListener(xconHandle=%u) - BDL",xconHandle);
		*pXconType = XCON_TYPE_LOCAL_BDL_RECORD;
	}
	else
	{
		META_PRINT_1(moduleDebug,
				"xconTypeListener(xconHandle=%u) - regular recording",xconHandle);
		*pXconType = XCON_TYPE_LOCAL_RECORD;
	}

	return META_SUCCESS;
}
#endif

/*===========================================================================*/
#ifdef META_BDL
void raspEventListener(	META_EXT_RASP_HANDLE	raspHandle,
						META_EXT_RASP_EVENT_TYPE	raspEventType,
						META_EXT_RASP_EVENT_INFO	raspEventInfo,
						META_EXT_RASP_USER_COOKIE	cookie)
{
	META_HEX64				hex64Buffer;
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;
	
	META_PRINT_3(moduleDebug,
				"raspEventListener(raspHandle=%#x, packet=%s, cookie=%d)",
				raspHandle,
				MetaUtlXi64ToHex(raspEventInfo.packetNumber, hex64Buffer),
				cookie);

	metaStatus = McQReadEventFromQueue(RASP_HIGH_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_GET_RASP_EVENT)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "raspEventListener: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_REC_START_NOTIFY);
		}
		else
		{
			if (raspHandle != eventQueue.perEventData.getRaspEventEvent.raspHandle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "raspEventListener: raspHandle, unxpected value: "
							 "raspHandle=%d, expected=%d",
							 raspHandle,
							 eventQueue.perEventData.getRaspEventEvent.raspHandle);
				CU_FAIL("raspEventListener raspHandle diffrent form expected");
			}
			if (cookie != eventQueue.perEventData.getRaspEventEvent.cookie)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "raspEventListener: cookie, unxpected value: "
							 "cookie=%d, expected=%d",
							 cookie,
							 eventQueue.perEventData.getRaspEventEvent.cookie);
				CU_FAIL("raspEventListener cookie diffrent form expected");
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
						 "raspEventListener: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}
}
#endif

/*===========================================================================*/
#ifdef META_BDL
void raspFreeListener(	META_EXT_RASP_HANDLE		raspHandle,
						META_EXT_RASP_USER_COOKIE	cookie)
{

	META_PRINT_2(moduleDebug,
				"raspFreeListener(raspHandle=%#x, cookie=%d)",
				raspHandle,
				cookie);
}
#endif

