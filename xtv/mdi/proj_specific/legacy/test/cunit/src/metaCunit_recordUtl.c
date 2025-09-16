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
#define FILE_NAME			"metaCunit_recordUtl.c"
static const char *helloString		= FILE_NAME;
#endif

#ifdef _MSC_VER
#include <windows.h>
#endif

#include "CUnit.h"
#include "Automated.h"

#include "ndstypes.h"
#include "ca_meta.h"
#ifdef META_BUILD_PACKET_ACQUISITION
#include "pkt_cntr.h"
#endif
#include "raspldi.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_rpl.h"
#include "meta_transcode.h"
#include "metaCunit_testQueue.h"
#include "metaCunit_writeToQueue.h"
#include "metaCunit_recordings.h"
#include "metaCunit_recordUtl.h"
#include "rasp_low_stub.h"
#ifdef META_SUPPORT_STORE_DRM_DATA
#include "meta_sublicense_index.h"
#endif

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

#define	RASP_MILLI_TO_ADD		70

#define MILLI_TO_TICKS(milliToAdd) ((float)milliToAdd / (float)1000) * (float)RASP_LOG_TICKS_PER_SEC

#define RASP_TICKS_TO_ADD	(MILLI_TO_TICKS(RASP_MILLI_TO_ADD))

/******************** LOCAL FUNCTION PROTOTYPES *******************************/



/******************** MODULE-LEVEL DATA ***************************************/



/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================
Important notes:
	1. Error handling for MW calls - is not supported now - i.e - all XMW_xxx
	calls will return XSTATUS_OK. When we will want to test it - we'll have to add the return values
	as a parameter to McRecUtlStartRecord and use it accordingly.

	2. Calls to McWTQXmwConnGetStreamCompInfoEvent:	
		When stream_type = XVIDEO_T and bIsRunning = XTRUE - it is for recording 
		channels with video and audio.
		When we'll want to test Audio channel recording (Radio) -
		it will have to split to two calls for McWTQXmwConnGetStreamCompInfoEvent:
			1st call: stream_type = XVIDEO_T and bIsRunning = XFALSE
			2nd call: stream_type = XAUDIO_T and bIsRunning = XTRUE
/*===========================================================================*/
META_STATUS McRecUtlStartRecord(XBOOL					bIsClear,
								XBOOL					bIsBDL,
								XCONNECTION				xconRecord,
								char					*pDirectorySpec,
								META_PACKET_NUM			packetNum,
								XI64					zero64,
								XTIME					currentTime,
								XSTREAM_TRANSPORT_TYPE	transportType,
								XSTREAM_SYSTEM_TYPE		systemType,
								XSTREAM_ENCODING_TYPE	encodingType,
								XSTREAM_DEFINITION_TYPE	definitionType,
								XUSHORT					videoPid,
								XUSHORT					audioPid,
								MW_XSTREAM_TYPE			streamType,
								TRIGGER_EXECUTOR		triggerExecuter,
								XUSHORT					eventHighWatermark,
								XUSHORT					timeHighWatermark,
								F_RASP_EV_MASK			pidIndependentEvents,
								F_RASP_EV_MASK			eventMask,
								F_RASP_EV_MASK			payloadMask,
								TEST_VAR				*pVars,
								XSTATUS					retValRaspReset,
								XSTATUS					retValRaspEventNotifyFunc,
								XSTATUS					retValRaspOverflowFunc,
								XSTATUS					retValRaspCofigure,
								XSTATUS					retValRaspSetEventMask,
								XSTATUS					retValRaspStart,
								XSTATUS					retValXmwGetCurrent,
								XSTATUS					retValXmwGetFromTag,
								XSTATUS					retValXmwGetStreamComp,
								int						retValGetFixedData,
								META_CONTEXT			*pRecordContextHandle)
{
	META_STATUS				metaStatus;	
	XBOOL					bMpeg4Defined;
	XBOOL					bEsPesIndexingDefined;
	XUSHORT					tmpPid;
	F_RASP_EV_MASK			tmpEventMask;

#ifdef META_BUILD_IFRAME_AVC_SKYHD
	bMpeg4Defined		= XTRUE;
#else
	bMpeg4Defined		= XFALSE;
#endif

#ifdef META_BUILD_ES_PES_INDEXING
	bEsPesIndexingDefined		= XTRUE;
#else
	bEsPesIndexingDefined		= XFALSE;
#endif

	metaStatus = McQAcquireSynchTestSem();
	CU_ASSERT_EQUAL_FATAL(metaStatus,META_SUCCESS);

	if (metaStatus == META_SUCCESS)
	{
		/* EVENT_REC_START_NOTIFY */
		metaStatus = McWTQRecStartNotify();
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);


		/*	
			Setting it for all the following calls to 
			McWTQXmwConnGetFromTagEvent, since there is no 
			call for it from a different queue
		*/
		metaStatus = McQSetPassiveCallQueueToReadFrom(
			GET_FROM_TAG_QUEUE_TO_READ_FROM,
			TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/*	
			Setting it for all the following calls to 
			McWTQXmwConnGetStreamCompInfoEvent, since there is no 
			call for it from a different queue
		*/
		metaStatus = McQSetPassiveCallQueueToReadFrom(
			GET_STREAM_COMP_INFO_QUEUE_TO_READ_FROM,
			TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

#if defined (META_BUILD_IFRAME_AVC_SKYHD) || defined (META_BUILD_ES_PES_INDEXING)
		if (bIsBDL == XFALSE)
		{
			/*
				meta_idv/meta_iup/meta_aud - startRecordNotify:
				MetaMwGetTransportStreamType
					MetaTvCoreGetTransportStreamType
						XMW_CONN_GetFromTag
						XMW_CONN_GetStreamComponentInfo
				MetaMwGetEncodingStreamType
					MetaTvCoreGetEncodingStreamType
						XMW_CONN_GetFromTag
						XMW_CONN_GetStreamComponentInfo
			*/

			/* EVENT_XMW_CONN_GET_FROM_TAG */
			metaStatus = McWTQXmwConnGetFromTagEvent(xconRecord,retValXmwGetFromTag);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			/* EVENT_XMW_CONN_GET_STREAM_COMP_INFO */
			metaStatus = McWTQXmwConnGetStreamCompInfoEvent(
										xconRecord,
										transportType,
										systemType,
										encodingType,
										definitionType,
										videoPid,
										streamType,
										XTRUE,
										retValXmwGetStreamComp);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			/* EVENT_XMW_CONN_GET_FROM_TAG */
			metaStatus = McWTQXmwConnGetFromTagEvent(xconRecord,retValXmwGetFromTag);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);


			/*	In case this is audio only recording - we would like the 1st call to 
				XMW_CONN_GetStreamComponentInfo to fail - and by that simulate 
				that no video was found and we'll call XMW_CONN_GetStreamComponentInfo
				again for the audio
				We will set the value back XSTATUS_OK before the NEXT call to 
				McWTQXmwConnGetStreamCompInfoEvent
			*/
			if(encodingType == XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3)
			{
				retValXmwGetStreamComp = XSTATUS_ERROR;
			}

			/* EVENT_XMW_CONN_GET_STREAM_COMP_INFO */
			metaStatus = McWTQXmwConnGetStreamCompInfoEvent(
										xconRecord,
										transportType,
										systemType,
										encodingType,
										definitionType,
										videoPid,
										streamType,
										XTRUE,
										retValXmwGetStreamComp);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if(encodingType == XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3)
			{
				retValXmwGetStreamComp = XSTATUS_OK;
				/* EVENT_XMW_CONN_GET_STREAM_COMP_INFO */
				metaStatus = McWTQXmwConnGetStreamCompInfoEvent(
										xconRecord,
										transportType,
										systemType,
										encodingType,
										definitionType,
										audioPid,
										streamType,
										XTRUE,
										retValXmwGetStreamComp);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);		
			}


			/*
				meta_idv/meta_iup/meta_aud - startRecordNotify:
			
				meta_idv:
				if( (tsType == META_TRANSPORT_STREAM_MPEG2) && (encType == META_ENCODING_STREAM_AVC) )

				meta_iup:
				if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_MPEG2) )

				meta_aud.c:
				if( (tsType != META_TRANSPORT_STREAM_MPEG2) || (encType != META_ENCODING_STREAM_AUDIO) )

				{
					MetaMwGetPid
						MetaTvCoreGetXconPid
							XMW_CONN_GetFromTag
							XMW_CONN_GetStreamComponentInfo
				}
			*/
			if (	(		(bMpeg4Defined == XTRUE)
						&&	(transportType == XSTREAM_TRANSPORT_TYPE_MPEG2) 
						&&	(encodingType == XSTREAM_ENCODING_TYPE_VIDEO_H264)
					)
				||	(		(bEsPesIndexingDefined == XTRUE)
						&&	(transportType == XSTREAM_TRANSPORT_TYPE_MPEG2) 
						&&	(	(encodingType == XSTREAM_ENCODING_TYPE_VIDEO_H262)
							 ||	(encodingType == XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3)
							 )
					)
				)
			{
				metaStatus = McWTQXmwConnGetFromTagEvent(xconRecord,retValXmwGetFromTag);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				if(encodingType == XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3)
				{
					tmpPid = audioPid;
				}
				else
				{
					tmpPid = videoPid;
				}
				/* EVENT_XMW_CONN_GET_STREAM_COMP_INFO */
				metaStatus = McWTQXmwConnGetStreamCompInfoEvent(
											xconRecord,
											transportType,
											systemType,
											encodingType,
											definitionType,
											tmpPid,
											streamType,
											XTRUE,
											retValXmwGetStreamComp);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			}
		}
#endif
		
		if (bIsBDL == XFALSE)
		{
			/*
				meta_srv - start record:
				fnRecTimeGetData
					MetaMwGetAnsiTime
						MetaTvCoreGetAnsiTime
							XMW_TIME_GetCurrent
			*/
			/* EVENT_XMW_TIME_GET_CURRENT */
			metaStatus = McWTQXmwTimeGetCurrentEvent(currentTime,retValXmwGetCurrent);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
		
#if (!defined META_BUILD_IFRAME_AVC_SKYHD) && (!defined META_BUILD_ES_PES_INDEXING)
		/*
			meta_srv - start record:
			fnRecTransGetData
				MetaMwGetTransportStreamType
					Only in case the information was not retrieved by meta_idv:
					MetaTvCoreGetTransportStreamType
						XMW_CONN_GetFromTag
						XMW_CONN_GetStreamComponentInfo
				MetaMwGetEncodingStreamType
					Only in case the information was not retrieved by meta_idv:
					MetaTvCoreGetEncodingStreamType
						XMW_CONN_GetFromTag
						XMW_CONN_GetStreamComponentInfo
		*/
		
		/* EVENT_XMW_CONN_GET_FROM_TAG */
		metaStatus = McWTQXmwConnGetFromTagEvent(xconRecord,retValXmwGetFromTag);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_XMW_CONN_GET_STREAM_COMP_INFO */
		metaStatus = McWTQXmwConnGetStreamCompInfoEvent(
									xconRecord,
									transportType,
									systemType,
									encodingType,
									definitionType,
									videoPid,
									streamType,
									XTRUE,
									retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_XMW_CONN_GET_FROM_TAG */
		metaStatus = McWTQXmwConnGetFromTagEvent(xconRecord,retValXmwGetFromTag);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_XMW_CONN_GET_STREAM_COMP_INFO */
		metaStatus = McWTQXmwConnGetStreamCompInfoEvent(
									xconRecord,
									transportType,
									systemType,
									encodingType,
									definitionType,
									videoPid,
									streamType,
									XTRUE,
									retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
#endif

		/*
			meta_rsp - start record:
			startRecordNotify
				MetaMwGetTransportStreamType
					will not trigger a call to XMW_CONN_GetFromTag and XMW_CONN_GetStreamComponentInfo 
					because the information was already retrieved by meta_srv or meta_idv/meta_iup/meta_aud and it is
					saved in the meta_mw context
				MetaMwGetEncodingStreamType
					same as MetaMwGetTransportStreamType

				MetaMwGetStreamProperties
					MetaTvCoreGetStreamProperties
						XMW_CONN_GetFromTag
						XMW_CONN_GetStreamComponentInfo	
		*/
		/* EVENT_XMW_CONN_GET_FROM_TAG */
		metaStatus = McWTQXmwConnGetFromTagEvent(xconRecord,retValXmwGetFromTag);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_XMW_CONN_GET_STREAM_COMP_INFO */
		metaStatus = McWTQXmwConnGetStreamCompInfoEvent(
									xconRecord,
									transportType,
									systemType,
									encodingType,
									definitionType,
									videoPid,
									streamType,
									XTRUE,
									retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_RASPLDI_RESET */
		metaStatus = McWTQRaspldiResetEvent(xconRecord,retValRaspReset);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_RASPLDI_SET_EVENT_NOTIFY_FUNC */
		metaStatus = McWTQRaspldiSetEventNotifyFunc(xconRecord,retValRaspEventNotifyFunc);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_RASPLDI_SET_OVERFLOW_FUNC */
		metaStatus = McWTQRaspldiSetOverflowFuncEvent(xconRecord,retValRaspOverflowFunc);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_RASPLDI_CONFIGURE */
		metaStatus = McWTQRaspldiConfigureEvent(
								xconRecord,
								triggerExecuter,
								eventHighWatermark,
								timeHighWatermark,
								pidIndependentEvents,
								retValRaspCofigure);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);


		if(		(bEsPesIndexingDefined == XTRUE)
			&&	(transportType == XSTREAM_TRANSPORT_TYPE_MPEG2) 
			&&	(encodingType == XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3)
		   )
		{
			tmpPid = audioPid;
		}
		else
		{
			tmpPid = videoPid;
		}

		if (bIsClear == XFALSE)
		{

			/*	if scrambled recording then the test will set eventMask
				to EVENT_SCRAMBLING_MASK = 0x0000000e

				tmpEventMask will be = 0x000020f:
					EVENT_SCRAMBLING_MASK |
					COMMON_RANDOM_ACCESS_INDICATOR | 
					COMMON_PAYLOAD_UNIT_START_INDICATOR	|
					
			*/
			tmpEventMask = eventMask;

			/*	if this is scrambled mpeg4 recording - we should add 0x0000201 to eventMask.
				
				No need to check for a case of mpeg2 iframe indexing or audio only pts indexing:
				the call to RaspAddTpPayloadPidFilter is a stub that currently
				initiate any passive call
			*/
			if 	(		(bMpeg4Defined == XTRUE)
					&&	(transportType == XSTREAM_TRANSPORT_TYPE_MPEG2) 
					&&	(encodingType == XSTREAM_ENCODING_TYPE_VIDEO_H264)
				)
			{
				tmpEventMask |= 0x0000201;	/*	COMMON_RANDOM_ACCESS_INDICATOR | 
												COMMON_PAYLOAD_UNIT_START_INDICATOR	*/

			}

			/* EVENT_RASPLDI_SET_EVENT_MASK */
			metaStatus = McWTQRaspldiSetEventMask(	
								xconRecord,
								tmpPid,
								tmpEventMask,
								payloadMask,
								retValRaspSetEventMask);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			/*	in case of scrambled recording (NOT audio only recording), 
				also need to add the call for the audio pid	*/
			if (tmpPid == videoPid)
			{

				/* EVENT_RASPLDI_SET_EVENT_MASK - audio */
				metaStatus = McWTQRaspldiSetEventMask(	
									xconRecord,
									audioPid,
									eventMask,
									payloadMask,
									retValRaspSetEventMask);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			}
		}
		else
		{
			/*	If clear recording - need to set eventMask only in case meta_idv
			
				No need to check for a case of mpeg2 iframe indexing or audio only pts indexing:
				the call to RaspAddTpPayloadPidFilter is a stub that currently
				initiate any passive call
			*/
			if 	(		(bMpeg4Defined == XTRUE)
					&&	(transportType == XSTREAM_TRANSPORT_TYPE_MPEG2) 
					&&	(encodingType == XSTREAM_ENCODING_TYPE_VIDEO_H264)
				)
			{
				eventMask = 0x0000201;		

				/* EVENT_RASPLDI_SET_EVENT_MASK */
				metaStatus = McWTQRaspldiSetEventMask(	
									xconRecord,
									tmpPid,
									eventMask,
									payloadMask,
									retValRaspSetEventMask);
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			}
		}

		/* EVENT_RASPLDI_START */
		metaStatus = McWTQRaspldiStartEvent(xconRecord,retValRaspStart);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		if (bIsBDL == XFALSE)
		{
			/* EVENT_METACA_REC_GET_FIXED_DATA */
			if (pVars[FIXED_DATA_VAR].varType == FIXED_DATA_VAR)
			{
				metaStatus = McWTQMetacaRecGetFixedDataEvent(
												xconRecord,
												pVars[FIXED_DATA_VAR].pVarData,
												pVars[FIXED_DATA_VAR].varDataLength,
												retValGetFixedData);
			}
			else
			{
				metaStatus = META_FAILURE;
			}
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}

		Sleep(4000);

		/* ACTIVE CALL - MetaStartRecord */
		metaStatus = MetaStartRecord((META_FILE_DIR) pDirectorySpec,
									 xconRecord,
									 packetNum,
									 zero64,
									 pRecordContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McQAcquireSynchTestSem();
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQReleaseSynchTestSem();
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_0(META_MESSAGE_ERROR,
							 "McRecUtlStartRecord: McQReleaseSynchTestSem failed");
			}
		}
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRecUtlStopRecord(
						XCONNECTION			xconRecord,
						META_CONTEXT		recordContextHandle,
						XSTATUS				retValRaspReset,
						XSTATUS				retValRaspGetTimerAndPkt,
						XBOOL				bNotifyStop)
{
	META_STATUS				metaStatus;	
	
	metaStatus = McQAcquireSynchTestSem();
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	
	if (metaStatus == META_SUCCESS)
	{
		/* EVENT_RASPLDI_GET_TIMER_AND_PKT */
		metaStatus = McWTQRaspldiGetTimerAndPacketNumber(xconRecord,retValRaspGetTimerAndPkt);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/* EVENT_RASPLDI_RESET */
		metaStatus = McWTQRaspldiResetEvent(xconRecord,retValRaspReset);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		if (bNotifyStop == XTRUE)
		{
			/* EVENT_REC_STOP_NOTIFY */
			metaStatus = McQSetPassiveCallQueueToReadFrom(
									FN_REC_STOP_NOTIFY_QUEUE_TO_READ_FROM,
									TEST_QUEUE);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			
			metaStatus = McWTQRecStopNotify(recordContextHandle);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaStopRecord(recordContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McQAcquireSynchTestSem();
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQReleaseSynchTestSem();
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_0(META_MESSAGE_ERROR,
							 "McRecUtlStopRecordWithNotify: McQReleaseSynchTestSem failed");
			}
		}
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRecUtlTranscoding(ASSIGNMENT_DATA			*aAssignmentData, int const numOfAssignmentData)
{
	META_STATUS				metaStatus;	
	char					*writeDirectoryHandle = "transc";
	char					*writeDirectoryHandle2 = "trans2";
	XCONNECTION 			connectionHandle;
	META_PACKET_NUM 		recordAppendOffset;
	META_CONTEXT			writeContextHandle;
	META_CONTEXT			writeContextHandle2;
	int 					i;
	META_TIME				timeOffset;
	META_PACKET_NUM			packetNumber;

	connectionHandle = 7;
	XI64SetLong(&recordAppendOffset, 0 ,0U);

	metaStatus = MetaStartTranscodeToDisk(	(META_FILE_DIR)writeDirectoryHandle,
											connectionHandle,
											recordAppendOffset,
											&writeContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	connectionHandle = 8;
	XI64SetLong(&recordAppendOffset, 0 ,0U);

	metaStatus = MetaStartTranscodeToDisk(	(META_FILE_DIR)writeDirectoryHandle2,
											connectionHandle,
											recordAppendOffset,
											&writeContextHandle2);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	if (metaStatus == META_SUCCESS)
	{
		for (i=0; i<numOfAssignmentData ; i++)
		{
			metaStatus = MetaSrvStoreAssignemntData(writeContextHandle,"randomPacketsType",aAssignmentData[i]);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			metaStatus = MetaSrvStoreAssignemntData(writeContextHandle2,"randomPacketsType",aAssignmentData[i]);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64SetLong(&timeOffset, 0 ,10U);
		XI64SetLong(&packetNumber, 0 ,10U);
		metaStatus = MetaMstRecordIndexEntry(	writeContextHandle,
												timeOffset,
												packetNumber,
												META_ENTRY_TYPE_TIME,
												0u,
												XFALSE);
		XI64SetLong(&timeOffset, 0 ,20U);
		XI64SetLong(&packetNumber, 0 ,20U);
		metaStatus = MetaMstRecordIndexEntry(	writeContextHandle,
												timeOffset,
												packetNumber,
												META_ENTRY_TYPE_TIME,
												0u,
												XFALSE);
		XI64SetLong(&timeOffset, 0 ,30U);
		XI64SetLong(&packetNumber, 0 ,30U);
		metaStatus = MetaMstRecordIndexEntry(	writeContextHandle2,
												timeOffset,
												packetNumber,
												META_ENTRY_TYPE_TIME,
												0u,
												XFALSE);
		XI64SetLong(&timeOffset, 0 ,40U);
		XI64SetLong(&packetNumber, 0 ,40U);
		metaStatus = MetaMstRecordIndexEntry(	writeContextHandle2,
												timeOffset,
												packetNumber,
												META_ENTRY_TYPE_TIME,
												0u,
												XFALSE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaStopTranscodeToDisk(writeContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaStopTranscodeToDisk(writeContextHandle2);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	connectionHandle = 9;
	XI64SetLong(&recordAppendOffset, 0 ,0x50000U);

	metaStatus = MetaStartTranscodeToDisk(	(META_FILE_DIR)writeDirectoryHandle,
											connectionHandle,
											recordAppendOffset,
											&writeContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);


	if ((metaStatus == META_SUCCESS) && (aAssignmentData != NULL))
	{
		for (i=0; i<numOfAssignmentData ; i++)
		{
			metaStatus = MetaSrvStoreAssignemntData(writeContextHandle,"randomPacketsType",aAssignmentData[i]);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64SetLong(&timeOffset, 0 ,10U);
		XI64SetLong(&packetNumber, 0 ,10U);
		metaStatus = MetaMstRecordIndexEntry(	writeContextHandle,
												timeOffset,
												packetNumber,
												META_ENTRY_TYPE_TIME,
												0u,
												XFALSE);
		XI64SetLong(&timeOffset, 0 ,20U);
		XI64SetLong(&packetNumber, 0 ,20U);
		metaStatus = MetaMstRecordIndexEntry(	writeContextHandle,
												timeOffset,
												packetNumber,
												META_ENTRY_TYPE_TIME,
												0u,
												XFALSE);
		XI64SetLong(&timeOffset, 0 ,30U);
		XI64SetLong(&packetNumber, 0 ,30U);
		metaStatus = MetaMstRecordIndexEntry(	writeContextHandle,
												timeOffset,
												packetNumber,
												META_ENTRY_TYPE_TIME,
												0u,
												XFALSE);
		XI64SetLong(&timeOffset, 0 ,40U);
		XI64SetLong(&packetNumber, 0 ,40U);
		metaStatus = MetaMstRecordIndexEntry(	writeContextHandle,
												timeOffset,
												packetNumber,
												META_ENTRY_TYPE_TIME,
												0u,
												XFALSE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaStopTranscodeToDisk(writeContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	McRecUtlRemCa(
						META_CONTEXT		recordContextHandle,
						XULONG				recordVerContext,
						XUSHORT				ecmPid,
						XBOOL				bNotifyStop)
{
	META_STATUS			metaStatus;
	int					caStatus;
	XBOOL				bSemAcquired;
	
	metaStatus = META_SUCCESS;
	bSemAcquired = XFALSE;
	
	if (bNotifyStop == XTRUE)
	{
		metaStatus = McQAcquireSynchTestSem();
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		if (metaStatus == META_SUCCESS)
		{
			bSemAcquired = XTRUE;
			/* EVENT_REC_STOP_NOTIFY */
			metaStatus = McQSetPassiveCallQueueToReadFrom(
									FN_REC_STOP_NOTIFY_QUEUE_TO_READ_FROM,
									XMD_VER_TASK_TEST_QUEUE);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			
			metaStatus = McWTQRecStopNotify(recordContextHandle);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		caStatus = CAMETA_RemoveCaComponent(recordVerContext, ecmPid);		
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
		if (caStatus != CAMETA_OK)
		{
			metaStatus = META_FAILURE;
		}
	}

	if (bSemAcquired == XTRUE)
	{
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQAcquireSynchTestSem();
			if (metaStatus == META_SUCCESS)
			{
				metaStatus = McQReleaseSynchTestSem();
				CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_0(META_MESSAGE_ERROR,
								 "McRecUtlRemCa: McQReleaseSynchTestSem failed");
				}
			}
		}
	}
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRecUtlKp(
					META_CONTEXT	recordContextHandle,
				   	XULONG			recordVerContext,
					XCONNECTION		xconRecord,
					XUSHORT			ecmPid,
					XUSHORT			videoPid,
					XUSHORT			audioPid,
					XULONG			raspPacketToAdd,
					int				numOfTickEvents,
					int				numOfKPs,
					XULONG			*pRecPktNumber,
					XULONG			*pRecTimer,
					int				*pRecPolarity)
{
	META_STATUS			metaStatus;
	int					i;
	XULONG				raspEventDescriptor;

	metaStatus = META_SUCCESS;

	for(i=0; i<numOfKPs; i++)
	{
		metaStatus = McRecUtlStorePecm(
								xconRecord,
								recordVerContext,
								ecmPid,
								(XUCHAR)*pRecPolarity,
								pRecPktNumber);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McRecUtlSendRaspEvent(
									xconRecord,
									videoPid,
									INTERNAL_RASP_TICK,
									raspPacketToAdd,
									4, 
									pRecPktNumber,
									pRecTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		if (*pRecPolarity == SCRAMBLING_ODD)
		{
			raspEventDescriptor = CHANGES_ES_TO_ODD_SCRAMBLED;
		}
		else
		{
			raspEventDescriptor = CHANGES_ES_TO_EVEN_SCRAMBLED;
		}
			
		metaStatus = McRecUtlSendRaspEvent(
									xconRecord,
									videoPid,
									raspEventDescriptor,
									raspPacketToAdd,
									1, 
									pRecPktNumber,
									pRecTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McRecUtlSendRaspEvent(
									xconRecord,
									videoPid,
									INTERNAL_RASP_TICK,
									raspPacketToAdd,
									numOfTickEvents, 
									pRecPktNumber,
									pRecTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		
		*pRecPolarity = *pRecPolarity ^ 1;

		/*	Call flush record every other KP - each KP has 129 tick
			we assume 1 tick every 70 milli - i.e 115*70 = ~8 seconds
			So flush after 2KP is simulating flush every ~16 seconds...
		*/
		if (i%2)
		{
			metaStatus = MetaSupFlushTimer(recordContextHandle);
		}
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRecUtlStorePecm(
						XCONNECTION		xconRecord,
						XULONG			recordVerContext,
						XUSHORT			ecmPid,
						XUCHAR			ecmPolarity,
						XULONG			*pRecPktNumber)
{
	META_STATUS						metaStatus;
	NDS_BYTE						controlPkt[512];
	int								controlPktLength;
	NDS_BYTE						tag[8];
	int								tagLength;
	META_PACKET_NUM					pktNum;
	static int						indexInfo;
	int								indexInfoLength;
#ifdef META_BUILD_PACKET_ACQUISITION
	PKT_COUNTER_ACQUISITION_STATUS	pktAcqStatus;
#endif

	metaStatus = META_SUCCESS;

	strcpy(controlPkt, "controlPacket");
	controlPktLength = strlen(controlPkt)+1;
	tagLength = 8;

#ifndef META_BUILD_PACKET_ACQUISITION
	XI64SetLong(&pktNum, 0 ,*pRecPktNumber);
	MetaUtlIntToMsb(&pktNum, tag, tagLength);
#else
	pktAcqStatus = PKT_COUNTER_ACQUISITION_STATUS_OK;

	pktAcqStatus = getPacketNumForPECM(xconRecord, tag, tagLength);

	if (	(pktAcqStatus == PKT_COUNTER_ACQUISITION_STATUS_OK)
		||	(pktAcqStatus == PKT_COUNTER_ACQUISITION_STATUS_DEVICE_NOT_RUNNING)
		)
	{
#endif
		indexInfo++;
		indexInfoLength = sizeof(indexInfo);

		metaStatus = CAMETA_StoreControlPacket(
									recordVerContext,
									controlPkt,
									controlPktLength,
									ecmPid,
									ecmPolarity,
									tag,
									tagLength,
									(NDS_BYTE*)&indexInfo,
									indexInfoLength);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
#ifdef META_BUILD_PACKET_ACQUISITION
	}
	else
	{
		metaStatus = META_FAILURE;
		META_PRINT_1(META_MESSAGE_ERROR, 
			"McRecUtlStorePecm: Failed to get packetNumber for storing PECM. Return pktAcqStatus=%d",
					 pktAcqStatus);
	}
#endif
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRecUtlSendRaspEvent(
							XCONNECTION		xconRecord,
							XUSHORT			esPid,
							XULONG			raspEventDescriptor,
							XULONG			raspPacketToAdd,
							int				numOfEvents,
							XULONG			*pRecPktNumber,
							XULONG			*pRecTimer)
{
	META_STATUS			metaStatus;	
	RASP_EVENT			raspEvent;
	XSTATUS				xStatus;
	int					i;


	metaStatus = META_SUCCESS;

	for(i=0; i<numOfEvents; i++)
	{

		raspEvent.event_descriptor	= raspEventDescriptor;
		raspEvent.pid				= esPid;
		raspEvent.timer				= *pRecTimer;
		raspEvent.packet_number		= *pRecPktNumber;
		if ((xStatus = RaspLowStubEventNotify(xconRecord, 1, &raspEvent, NULL)) != XSTATUS_OK)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						"fnRaspEventNotify status = %d!",
						xStatus);
			CU_ASSERT_EQUAL(xStatus,XSTATUS_OK);
			//metaStatus  = META_FAILURE;
		}

		McRecUtlIncreasRaspPktAndTime(raspPacketToAdd, pRecPktNumber, pRecTimer);
		
		Sleep(10);	/*	when sending large number of ticks, rsph_ldi sendMessageToTask
						fails since NDS_OS_Send_MessageEx fails */
	}

	return (metaStatus);
}

/*===========================================================================*/
void McRecUtlIncreasRaspPktAndTime(XULONG	raspPacketToAdd,
								   XULONG	*pRecPktNumber,
								   XULONG	*pRecTimer)
{
	*pRecTimer = *pRecTimer + RASP_TICKS_TO_ADD;
	*pRecPktNumber	= *pRecPktNumber + raspPacketToAdd; 
}

/*===========================================================================*/
META_STATUS McRecUtlSavePmtData(META_CONTEXT		recConHandle,
								NDS_BYTE			*pPmtData,
								int					pmtDataLength,
								META_PACKET_NUM		packetNumber)
{
	META_STATUS			metaStatus;

	metaStatus = MetaSavePmtData(
							recConHandle,
							pPmtData,
							pmtDataLength,
							packetNumber);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	return (metaStatus);
}
#ifdef META_SUPPORT_STORE_DRM_DATA
META_STATUS McRecUtlStoreSubLicenseData(META_CONTEXT		recConHandle,
												int					licenseDataLength,
												NDS_BYTE			*plicenseData)
{
	META_STATUS			metaStatus;

	metaStatus = MetaSubLicense_SetCurrentAssignment(
							recConHandle,							
							licenseDataLength,
							plicenseData);
	
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	return (metaStatus);
}

META_STATUS McRecUtlStoreSubLicenseDatabyPacket(META_CONTEXT		recConHandle,								
								int					licenseDataLength,
								NDS_BYTE			*plicenseData,
								META_PACKET_NUM		pRecPktNumber)
{
	META_STATUS 		metaStatus;
	
	metaStatus = MetaSubLicense_SetNewAssignmentByPacket(
								recConHandle,							
								licenseDataLength,
								plicenseData,
								pRecPktNumber);
		
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	
	return (metaStatus);
}
#endif
/*===========================================================================*/
META_STATUS McRecUtlRegisterRaspListeners(
							XCONNECTION 				xconRecord,
							META_EXT_RASP_PID			pid,
							META_EXT_RASP_EVENT 		raspEventMask,
							META_EXT_RASP_USER_COOKIE	cookie,	
							XSTATUS						retValRaspSetEventMask,
							META_EXT_RASP_HANDLE		*pRaspHandle)
{
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;
#ifdef META_BDL
	metaStatus = RegisterRaspListeners( xconRecord,
										cookie,
										pRaspHandle);

	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	/* the semaphore wll be released by the callback of addRaspEvent*/
	metaStatus = McQAcquireSynchTestSem();
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	/* EVENT_RASPLDI_SET_EVENT_MASK */
	metaStatus = McWTQRaspldiSetEventMask(	
						xconRecord,
						pid,
						raspEventMask,
						0,
						retValRaspSetEventMask);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	metaStatus = META_EXT_RASP_AddRaspEvent( *pRaspHandle, pid, META_EXT_RASP_EVENT_TYPE_RASP, raspEventMask, 0);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
#endif
	return metaStatus;
}

/*===========================================================================*/
META_STATUS McRecUtlSendBdlRaspEvenet(
							XCONNECTION 				xconRecord,
							META_EXT_RASP_HANDLE		raspHandle,
							META_EXT_RASP_PID			pid,
							META_EXT_RASP_EVENT 		raspEventMask,
							META_EXT_RASP_USER_COOKIE	cookie,
							XULONG						raspPacketToAdd,
							XULONG						*pRecPktNumber,
							XULONG						*pRecTimer)
{
	META_STATUS		metaStatus;

	metaStatus = META_SUCCESS;
#ifdef META_BDL
	/* the semaphore wll be released by the callback of McRecUtlSendRaspEvent (raspEventListener)*/
	metaStatus = McQAcquireSynchTestSem();
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	metaStatus = McWTQGetRaspEvent(raspHandle, cookie);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlSendRaspEvent(
									xconRecord,
									pid,
									raspEventMask,
									raspPacketToAdd,
									1, 
									pRecPktNumber,
									pRecTimer); 
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McQAcquireSynchTestSem();
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = McQReleaseSynchTestSem();
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_0(META_MESSAGE_ERROR,
							 "McRecUtlStartRecord: McQReleaseSynchTestSem failed");
			}
		}
	}
#endif
	return metaStatus;
}

