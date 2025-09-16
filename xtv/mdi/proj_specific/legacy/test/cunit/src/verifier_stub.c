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
#define FILE_NAME			"verifier_stub.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "ndstypes.h"
#include "ca_meta.h"
#include "verifier_stub.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "metaCunit_testQueue.h"

#include "CUnit.h"
#include "Automated.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

#ifdef META_BUILD_PACKET_ACQUISITION
PACKET_COUNTER_ACQUISITION_TYPE		*fnAcquirePktNumFromMDI;
#endif

/******************** MODULE-LEVEL DATA ***************************************/
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

#ifdef META_BUILD_PACKET_ACQUISITION
/*===========================================================================*/
NDS_STATUS PKT_COUNTER_ACQ_RegPacketCounterAcquisition (
									PACKET_COUNTER_ACQUISITION_TYPE		fnPacketCounterAcquisition,
									NDS_BYTE							*additional_data,
									NDS_ULONG							additional_data_len)
{
	META_PRINT_0(moduleDebug, "METACA_RegPacketCounterAcquisition was called\n");

	*fnAcquirePktNumFromMDI = fnPacketCounterAcquisition;

	return(STATUS_OK);
}

/*===========================================================================*/
PKT_COUNTER_ACQUISITION_STATUS getPacketNumForPECM(NDS_ULONG x_connection,
										   NDS_BYTE  *pack_counter_buf,
										   NDS_ULONG buf_size)
{
	PKT_COUNTER_ACQUISITION_STATUS	pktAcqStatus;

	pktAcqStatus = (*fnAcquirePktNumFromMDI)(x_connection, pack_counter_buf, buf_size, NULL, 0);
	
	return(pktAcqStatus);
}
#endif

/*===========================================================================*/
int METACA_ControlFunction (NDS_ULONG context_handle,
                            NDS_ULONG request_type,
                            const CAMETA_REQUEST_PARAMS *request_params)
{
	int					caStatus;

	switch(request_type)
	{
	case METACA_CONVERT_CP:
		printf("METACA_ControlFunction(con=%u): Converting Control Packet.\n",
			   context_handle);
		if ((caStatus = CAMETA_ControlFunction(context_handle,
											   CAMETA_RET_CONVERTED_CP,
											   request_params)) != CAMETA_OK)
		{
			printf("CAMETA_ControlFunction returned status %d!\n",
				   caStatus);
			return(CAMETA_BAD_PACKET);
		}
		return(CAMETA_IN_PROGRESS);
	default:
		printf("METACA_ControlFunction(con=%u): request_type %u not supported!\n",
			   context_handle,
			   request_type);
		return(CAMETA_UNRECOG_REQ_TYPE);
	}
}

/*===========================================================================*/
int METACA_ControlPacketReady (NDS_ULONG context_handle, NDS_ULONG request_id,
                               NDS_ULONG request_status,
                               NDS_BYTE *control_packet, int control_packet_length,
                               NDS_USHORT ecm_pid,
                               NDS_BYTE ecm_polarity,
                               NDS_BYTE *tag, int tag_length,
                               NDS_BYTE *index_info, int index_info_length)
{
	printf("METACA_ControlPacketReady(context %d, request %d, status %d)\n",
		   context_handle,
		   request_id,
		   request_status);
	return(CAMETA_OK);
}

/*===========================================================================*/
int METACA_PrepareCW (NDS_ULONG context_handle,
                      NDS_BYTE *control_packet, int control_packet_length,
                      NDS_USHORT ecm_pid,
                      NDS_BYTE ecm_polarity,
                      NDS_BYTE *tag, int tag_length,
                      NDS_BYTE *index_info, int index_info_length)
{
	META_STATUS			metaStatus;
	int					caStatus;
	QUEUE_EVENT			eventQueue;
	XBOOL				bAllQueuesEmpty;
	XULONG				receivedConHandle;
	XUSHORT				receivedEcmPid;
	int					receivedPecmPolarity;
	META_PACKET_NUM		receivedPecmPacketNum;
	NDS_BYTE			receivedIndexInfo;
	META_PACKET_NUM		packetNumber;
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;

	XI64SetLong(&packetNumber, 0, 0);
	memcpy(&packetNumber, tag, tag_length);
	META_PRINT_4(moduleDebug,
				 "METACA_PrepareCW (con = %#x, ecmPid  = %d, "
				 "polarity = %d, packet = %s)",
				 context_handle,
				 ecm_pid,
				 ecm_polarity,
				 MetaUtlXi64ToHex(packetNumber, hex64Buffer));

	metaStatus = McQReadEventFromQueue(XMD_VER_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_METACA_PREPARE_CW)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "METACA_PrepareCW: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_METACA_PREPARE_CW);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.metacaPrepareCwEvent.playVerContextHandle;
			if (receivedConHandle != context_handle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_PrepareCW: conHandle, unxpected value: "
							 "conHandle=%#x, expected=%#x",
							 context_handle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,context_handle);
			}

			receivedEcmPid = eventQueue.perEventData.metacaPrepareCwEvent.ecmPid;
			if (receivedEcmPid != ecm_pid)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_PrepareCW: ecmPid, unxpected value: "
							 "ecmPid=%d, expected=%d",
							 ecm_pid,
							 receivedEcmPid);
				CU_ASSERT_EQUAL(receivedEcmPid,ecm_pid);
			}

			receivedPecmPolarity = eventQueue.perEventData.metacaPrepareCwEvent.pecmPolarity;
			if (receivedPecmPolarity != ecm_polarity)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_PrepareCW: pecmPolarity, unxpected value: "
							 "pecmPolarity=%d, expected=%d",
							 ecm_polarity,
							 receivedPecmPolarity);
				CU_ASSERT_EQUAL(receivedPecmPolarity,ecm_polarity);
			}

			XI64Set(&receivedPecmPacketNum, &eventQueue.perEventData.metacaPrepareCwEvent.pecmPacketNum);
			if (!XI64Equal(&receivedPecmPacketNum, &packetNumber))
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_PrepareCW: pecmPacketNum, unxpected value: "
							 "pecmPacketNum=%s, expected=%s",
							 MetaUtlXi64ToHex(packetNumber, hex64Buffer),
							 MetaUtlXi64ToHex(receivedPecmPacketNum, hex64Buffer2));
				CU_ASSERT(0);
			}

			receivedIndexInfo = eventQueue.perEventData.metacaPrepareCwEvent.indexInfo;
			if (receivedIndexInfo != (*index_info))
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_PrepareCW: indexInfo, unxpected value: "
							 "indexInfo=%d, expected=%d",
							 *index_info,
							 receivedIndexInfo);
				CU_ASSERT_EQUAL(receivedIndexInfo,*index_info);
			}

			if (eventQueue.perEventData.metacaPrepareCwEvent.retValue == CAMETA_OK)
			{
				caStatus = CAMETA_ControlPacketProcessed(
													context_handle,
													ecm_pid,
													ecm_polarity,
													tag,
													tag_length,
													index_info,
													index_info_length,
													0xFF);
				if (caStatus != CAMETA_OK)
				{
					META_PRINT_1(META_MESSAGE_ERROR,
								 "METACA_PrepareCW: CAMETA_ControlPacketProcessed "
								 "returned status %d!",
								 caStatus);
				}
				CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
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
						 "METACA_PrepareCW: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	return(eventQueue.perEventData.metacaPrepareCwEvent.retValue);
}

/*===========================================================================*/
int METACA_ApplyCW (NDS_ULONG context_handle, NDS_BYTE *control_packet,
                    int control_packet_length, NDS_USHORT ecm_pid,
                    NDS_BYTE ecm_polarity,
                    NDS_BYTE *tag, int tag_length,
                    NDS_BYTE *index_info, int index_info_length,
                    int process_if_not_ready)
{
	META_STATUS			metaStatus;
	int					caStatus;
	QUEUE_EVENT			eventQueue;
	XBOOL				bAllQueuesEmpty;
	XULONG				receivedConHandle;
	XUSHORT				receivedEcmPid;
	int					receivedPecmPolarity;
	META_PACKET_NUM		receivedPecmPacketNum;
	NDS_BYTE			receivedIndexInfo;
	META_PACKET_NUM		packetNumber;
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	
	XI64SetLong(&packetNumber, 0, 0);
	memcpy(&packetNumber, tag, tag_length);
	META_PRINT_5(moduleDebug,
				 "METACA_ApplyCW (con = %#x, ecmPid  = %d, polarity = %d, "
				 "packet = %s, process = %d)",
				 context_handle,
				 ecm_pid,
				 ecm_polarity,
				 MetaUtlXi64ToHex(packetNumber, hex64Buffer),
				 process_if_not_ready);

	metaStatus = McQReadEventFromQueue(XMD_VER_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_METACA_APPLY_CW)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "METACA_ApplyCW: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_METACA_PREPARE_CW);
		}
		else
		{
			receivedConHandle = eventQueue.perEventData.metacaApplyCwEvent.playVerContextHandle;
			if (receivedConHandle != context_handle)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_ApplyCW: conHandle, unxpected value: "
							 "conHandle=%#x, expected=%#x",
							 context_handle,
							 receivedConHandle);
				CU_ASSERT_EQUAL(receivedConHandle,context_handle);
			}

			receivedEcmPid = eventQueue.perEventData.metacaApplyCwEvent.ecmPid;
			if (receivedEcmPid != ecm_pid)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_ApplyCW: ecmPid, unxpected value: "
							 "ecmPid=%d, expected=%d",
							 ecm_pid,
							 receivedEcmPid);
				CU_ASSERT_EQUAL(receivedEcmPid,ecm_pid);
			}

			receivedPecmPolarity = eventQueue.perEventData.metacaApplyCwEvent.pecmPolarity;
			if (receivedPecmPolarity != ecm_polarity)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_ApplyCW: pecmPolarity, unxpected value: "
							 "pecmPolarity=%d, expected=%d",
							 ecm_polarity,
							 receivedPecmPolarity);
				CU_ASSERT_EQUAL(receivedPecmPolarity,ecm_polarity);
			}

			XI64Set(&receivedPecmPacketNum, &eventQueue.perEventData.metacaApplyCwEvent.pecmPacketNum);
			if (!XI64Equal(&receivedPecmPacketNum, &packetNumber))
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_ApplyCW: pecmPacketNum, unxpected value: "
							 "pecmPacketNum=%s, expected=%s",
							 MetaUtlXi64ToHex(packetNumber, hex64Buffer),
							 MetaUtlXi64ToHex(receivedPecmPacketNum, hex64Buffer2));
				CU_ASSERT(0);
			}

			receivedIndexInfo = eventQueue.perEventData.metacaApplyCwEvent.indexInfo;
			if (receivedIndexInfo != (*index_info))
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_ApplyCW: indexInfo, unxpected value: "
							 "indexInfo=%d, expected=%d",
							 *index_info,
							 receivedIndexInfo);
				CU_ASSERT_EQUAL(receivedIndexInfo,*index_info);
			}
			/*	NEED TO DECIDE WHAT TO DO - 
				If there is a need to call METACA_PrepareCW:
				currently need to call McWTQPrepareCw and not
				direct call - since need to insert an event to queue
				Q: can it cause an infinite loop - apply/prepare/...
			*/
			/*
			if (process_if_not_ready)
			{
				METACA_PrepareCW(context_handle,
								 control_packet,
								 control_packet_length,
								 ecm_pid,
								 ecm_polarity,
								 tag,
								 tag_length,
								 index_info,
								 index_info_length);
				return(CAMETA_IN_PROGRESS);
			}
			*/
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
						 "METACA_ApplyCW: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}
	return(CAMETA_OK);
}

/*===========================================================================*/
int METACA_RecordGetFixedData (NDS_ULONG	x_connection,
                               NDS_ULONG	context_handle,
							   NDS_BYTE		*data, 
							   int			*data_length)
{
	
	META_STATUS					metaStatus;
	QUEUE_EVENT					eventQueue;
	XBOOL						bAllQueuesEmpty;
	XCONNECTION					receivedXconn;

	META_PRINT_2(moduleDebug,
				 "METACA_RecordGetFixedData(xcon = %d, con = %#x)",
			     x_connection,
				 context_handle);

	metaStatus = McQReadEventFromQueue(XMD_VER_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_METACA_REC_GET_FIXED_DATA)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "METACA_RecordGetFixedData: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_METACA_REC_GET_FIXED_DATA);
		}
		else
		{
			receivedXconn = eventQueue.perEventData.metacaRecGetFixedDataEvent.x_connection;
			if (receivedXconn != x_connection)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_RecordGetFixedData: xConnection, unxpected value: "
							 "xConnection=%d, expected=%d",
							 x_connection,
							 receivedXconn);
				CU_ASSERT_EQUAL(receivedXconn,x_connection);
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
						 "METACA_RecordGetFixedData: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	*data_length = eventQueue.perEventData.metacaRecGetFixedDataEvent.data_length;
	memcpy(data, eventQueue.perEventData.metacaRecGetFixedDataEvent.data, *data_length);

	return(eventQueue.perEventData.metacaRecGetFixedDataEvent.retValue);
}

/*===========================================================================*/
int METACA_PlayGiveFixedData (NDS_ULONG x_connection,
                              NDS_ULONG context_handle,
							  NDS_BYTE *data, int data_length,
                              NDS_BYTE *tag, int tag_length)
{
	META_STATUS					metaStatus;
	QUEUE_EVENT					eventQueue;
	XBOOL						bAllQueuesEmpty;
	XCONNECTION					receivedXconn;
	int							receivedFixedDataLength;
	NDS_BYTE					*pReceivedFixedData;


	META_PRINT_2(moduleDebug,
				 "METACA_PlayGiveFixedData(xcon = %d, con = %#x)",
			     x_connection,
				 context_handle);

	metaStatus = McQReadEventFromQueue(XMD_VER_TASK_TEST_QUEUE,&eventQueue);
	if (metaStatus == META_SUCCESS)
	{
		if (eventQueue.eventId != EVENT_METACA_PLAY_GIVE_FIXED_DATA)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						 "METACA_PlayGiveFixedData: unexpected passive!! actual event id = %s ",
						 eventNameToString[eventQueue.eventId]);
			CU_ASSERT_EQUAL(eventQueue.eventId,EVENT_METACA_PLAY_GIVE_FIXED_DATA);
		}
		else
		{
			receivedXconn = eventQueue.perEventData.metacaPlayGiveFixedDataEvent.x_connection;
			if (receivedXconn != x_connection)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_PlayGiveFixedData: xConnection, unxpected value: "
							 "xConnection=%d, expected=%d",
							 x_connection,
							 receivedXconn);
				CU_ASSERT_EQUAL(receivedXconn,x_connection);
			}

			receivedFixedDataLength = eventQueue.perEventData.metacaPlayGiveFixedDataEvent.data_length;
			if (receivedFixedDataLength != data_length)
			{
				META_PRINT_2(META_MESSAGE_ERROR,
							 "METACA_PlayGiveFixedData: data_length, unxpected value: "
							 "data_length=%d, expected=%d",
							 data_length,
							 receivedFixedDataLength);
				CU_ASSERT_EQUAL(receivedFixedDataLength,data_length);
			}

			pReceivedFixedData = eventQueue.perEventData.metacaPlayGiveFixedDataEvent.data;
			if (strcmp(pReceivedFixedData,data))
			{
				META_PRINT_2(META_MESSAGE_ERROR,
						 "METACA_PlayGiveFixedData: data, unxpected value: "
						 "data=%s, expected=%s",
						 data,
						 pReceivedFixedData);
				CU_ASSERT_STRING_EQUAL(pReceivedFixedData,data);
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
						 "METACA_PlayGiveFixedData: McQReleaseSynchTestSem failed");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	return(eventQueue.perEventData.metacaPlayGiveFixedDataEvent.retValue);
}

int METACA_ExtendedControlFunction(unsigned long				context_handle, 
								   unsigned long				request_type,
								   void							*request_params,
								   NDS_ULONG					request_params_length,
								   unsigned char				*additional_descriptors,
								   unsigned long				additional_descriptors_length)
{

	META_PRINT_1(moduleDebug,
				 "METACA_ExtendedControlFunction stub is not supported con 0x%lx",
				 context_handle);
}

