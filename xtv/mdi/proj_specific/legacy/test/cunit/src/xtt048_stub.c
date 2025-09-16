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
#define FILE_NAME			"xtt048_stub.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "CUnit.h"
#include "Automated.h"

#include "xtt048_stub.h"
#include "ndstypes.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "metaCunit_testQueue.h"


#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif


/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamComponentInfo (XCONNECTION		        connection,
                                         MW_STREAM_COMPONENT_REF 	*pComponent_ref,
                                         XBOOL        				*pIs_running,
                                         XSTREAM_COMPONENT_INFO		*pComponent_info)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	META_QUEUE_HANDLE		queueHandle;
	XBOOL					bAllQueuesEmpty;
	XCONNECTION				receivedConHandle;

	META_PRINT_0(moduleDebug,
				 "XMW_CONN_GetStreamComponentInfo");

	metaStatus = McQGetPassiveCallQueueToReadFrom(
						GET_STREAM_COMP_INFO_QUEUE_TO_READ_FROM,
						&queueHandle);

	metaStatus = McQReadEventFromQueue(queueHandle,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_XMW_CONN_GET_STREAM_COMP_INFO)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "XMW_CONN_GetStreamComponentInfo: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_RESET);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.xmwConnGetStreamCompInfoEvent.connectionHandle;
			if (receivedConHandle != connection)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "XMW_CONN_GetStreamComponentInfo: connectionHandle, unxpected value: "
							 "connectionHandle=%d, expected=%d",
							 connection,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,connection);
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
						 "XMW_CONN_GetStreamComponentInfo: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	*pComponent_ref = eventQueue.perEventData.xmwConnGetStreamCompInfoEvent.componentRef;
    *pIs_running = eventQueue.perEventData.xmwConnGetStreamCompInfoEvent.bIsRunning;
    *pComponent_info = eventQueue.perEventData.xmwConnGetStreamCompInfoEvent.componentInfo;

	return(eventQueue.perEventData.xmwConnGetStreamCompInfoEvent.retValue);
}


/*===========================================================================*/
/* "tag" is not set or used by the test... */
XSTATUS XMW_CONN_GetFromTag (XCONNECTION	tag,
							 XCONNECTION	*pConnection)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	META_QUEUE_HANDLE		queueHandle;
	XBOOL					bAllQueuesEmpty;

	META_PRINT_0(moduleDebug,
				 "XMW_CONN_GetFromTag");

	metaStatus = McQGetPassiveCallQueueToReadFrom(
						GET_FROM_TAG_QUEUE_TO_READ_FROM,
						&queueHandle);

	metaStatus = McQReadEventFromQueue(queueHandle,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_XMW_CONN_GET_FROM_TAG)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "XMW_CONN_GetFromTag: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_RESET);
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
						 "XMW_CONN_GetFromTag: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	*pConnection = eventQueue.perEventData.xmwConnGetFromTagEvent.connectionHandle;

	return(eventQueue.perEventData.xmwConnGetFromTagEvent.retValue);
}

/*===========================================================================*/
XSTATUS XMW_TIME_GetCurrent(XTIME *pTime)
{
	META_STATUS				metaStatus;
	QUEUE_EVENT				eventQueue;
	XBOOL					bAllQueuesEmpty;

	META_PRINT_0(moduleDebug,
				 "XMW_TIME_GetCurrent");

	metaStatus = McQReadEventFromQueue(TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_XMW_TIME_GET_CURRENT)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "XMW_TIME_GetCurrent: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_RASPLDI_RESET);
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
						 "XMW_TIME_GetCurrent: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	*pTime = eventQueue.perEventData.xmwTimeGetCurrentEvent.currentTime;

	return(eventQueue.perEventData.xmwTimeGetCurrentEvent.retValue);
}

/*
meta_rsp startRecordNotify:

	metaStatus=MetaMwGetTransportStreamType (masterConHandle, &tsType):
		MetaTvCoreGetTransportStreamType:
			XMW_CONN_GetFromTag
			XMW_CONN_GetStreamComponentInfo
	metaStatus=MetaMwGetEncodingStreamType (masterConHandle, &encType):
		MetaTvCoreGetEncodingStreamType:
			XMW_CONN_GetFromTag
			XMW_CONN_GetStreamComponentInfo
	metaStatus=MetaMwGetStreamProperties (masterConHandle, &properties):
		MetaTvCoreGetStreamProperties:
			XMW_CONN_GetFromTag
			XMW_CONN_GetStreamComponentInfo	
*/
