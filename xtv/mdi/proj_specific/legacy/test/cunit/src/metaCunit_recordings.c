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
#define FILE_NAME			"metaCunit_recordings.c"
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
#include "meta_ext_rasp.h"
#include "metaCunit_testQueue.h"
#include "rasp_low_stub.h"
#include "metaCunit_writeToQueue.h"
#include "metaCunit_recordUtl.h"
#include "metaCunit_recordings.h"
#include "notifyFunc_stub.h"

#ifdef META_SUPPORT_STORE_DRM_DATA
#include "meta_sublicense_index.h"
#endif


#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

#define	RASP_PKT_TO_ADD_FOR_2MBIT			0x5B	/*	
														for simulating a recording with bitrate of 2Mbit/second.
														calculation:
														2000000 / 8 / 188 / 1000 = ~1.3
														i.e - we get 1.3 packets per millisecond in 2Mbit bitrate
														1.3 * 70 = 91 = 0x5B
													*/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/



/******************** MODULE-LEVEL DATA ***************************************/



/******************** GLOBAL FUNCTIONS ****************************************/

META_STATUS McRec_BDL(
									 XCONNECTION				xconRecord,
									 char						*pDirectorySpec,
									 char						*pInputDbName,
									 META_PACKET_NUM			packetNum,
									 XI64						zero64,
									 XTIME						currentTime,
									 XSTREAM_TRANSPORT_TYPE		transportType,
									 XSTREAM_SYSTEM_TYPE		systemType,
									 XSTREAM_ENCODING_TYPE		encodingType,
									 XSTREAM_DEFINITION_TYPE	definitionType,
									 XUSHORT					videoPid,
									 XUSHORT					audioPid,
									 MW_XSTREAM_TYPE			streamType,
									 TRIGGER_EXECUTOR			triggerExecuter,
									 XUSHORT					eventHighWatermark,
									 XUSHORT					timeHighWatermark,
									 F_RASP_EV_MASK				pidIndependentEvents,
									 F_RASP_EV_MASK				eventMask,
									 F_RASP_EV_MASK				payloadMask,
									 TEST_VAR					*pVars,
									 XSTATUS					retValRaspReset,
									 XSTATUS					retValRaspEventNotifyFunc,
									 XSTATUS					retValRaspOverflowFunc,
									 XSTATUS					retValRaspCofigure,
									 XSTATUS					retValRaspStart,
									 XSTATUS					retValRaspSetEventMask,
									 XSTATUS					retValRaspGetTimerAndPkt,
									 XSTATUS					retValXmwGetCurrent,
									 XSTATUS					retValXmwGetFromTag,
									 XSTATUS					retValXmwGetStreamComp,
									 int						retValGetFixedData)
{
	META_STATUS 		metaStatus;
	XSTATUS 			xStatus;
	META_CONTEXT		recordContextHandle;
	XULONG				recPktNumber;
	XULONG				recTimer;
	META_PACKET_NUM 	pmtPktNum;
	META_EXT_RASP_PID	bdlPid;
	META_EXT_RASP_EVENT bdlRaspEventMask;
	META_EXT_RASP_HANDLE	raspHandle;
	META_EXT_RASP_USER_COOKIE	cookie;

	recTimer = 0;
	recPktNumber = 0;

	metaStatus = McRecUtlStartRecord(XTRUE,
									XTRUE,
									xconRecord,
									pDirectorySpec,
									packetNum,
									zero64,
									currentTime,
									transportType,
									systemType,
									encodingType,
									definitionType,
									videoPid,
									audioPid,
									streamType,
									triggerExecuter,
									eventHighWatermark,
									timeHighWatermark,
									pidIndependentEvents,
									eventMask,
									payloadMask,
									pVars,
									retValRaspReset,
									retValRaspEventNotifyFunc,
									retValRaspOverflowFunc,
									retValRaspCofigure,
									retValRaspSetEventMask,
									retValRaspStart,
									retValXmwGetCurrent,
									retValXmwGetFromTag,
									retValXmwGetStreamComp,
									retValGetFixedData,
									&recordContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

#ifdef META_BUILD_ES_PES_INDEXING
	if (metaStatus == META_SUCCESS)
	{
		xStatus = RaspLowStubSetDbName( recordContextHandle,
										xconRecord,
										pInputDbName);
		if (xStatus != XSTATUS_OK)
		{
			metaStatus = META_FAILURE;
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
#endif

	bdlPid = 126u;
	bdlRaspEventMask = 0X123120U;
	cookie = 777;

#ifdef META_BDL
	metaStatus = McRecUtlRegisterRaspListeners(	xconRecord,
												bdlPid,
												bdlRaspEventMask,
												cookie,
												retValRaspSetEventMask,
												&raspHandle);
#endif
	
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlSendRaspEvent(
										xconRecord, 
										videoPid,
										FIRST_RECORDED_PACKET,
										RASP_PKT_TO_ADD_FOR_2MBIT,
										1,
										&recPktNumber,
										&recTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
#ifdef META_BDL
	metaStatus = McRecUtlSendBdlRaspEvenet(
								xconRecord,
								raspHandle,
								bdlPid,
								bdlRaspEventMask,
								cookie,
								RASP_PKT_TO_ADD_FOR_2MBIT,
								&recPktNumber,
								&recTimer); 
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
#endif	
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlStopRecord(
									xconRecord, 
									recordContextHandle,
									retValRaspReset,
									retValRaspGetTimerAndPkt,
									XTRUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

#ifdef META_BUILD_ES_PES_INDEXING
	xStatus = RaspLowStubRecStopped(xconRecord);
	if (xStatus != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;
	}
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
#endif

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRec_Transcoding()
{
	META_STATUS			metaStatus;

	metaStatus = McRecUtlTranscoding(NULL,0);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRec_R3000_ClrRec_30Sec(
									 XCONNECTION				xconRecord,
									 char						*pDirectorySpec,
									 char						*pInputDbName,
									 META_PACKET_NUM			packetNum,
									 XI64						zero64,
									 XTIME						currentTime,
									 XSTREAM_TRANSPORT_TYPE		transportType,
									 XSTREAM_SYSTEM_TYPE		systemType,
									 XSTREAM_ENCODING_TYPE		encodingType,
									 XSTREAM_DEFINITION_TYPE	definitionType,
									 XUSHORT					videoPid,
									 XUSHORT					audioPid,
									 MW_XSTREAM_TYPE			streamType,
									 TRIGGER_EXECUTOR			triggerExecuter,
									 XUSHORT					eventHighWatermark,
									 XUSHORT					timeHighWatermark,
									 F_RASP_EV_MASK				pidIndependentEvents,
									 F_RASP_EV_MASK				eventMask,
									 F_RASP_EV_MASK				payloadMask,
									 TEST_VAR					*pVars,
									 XSTATUS					retValRaspReset,
									 XSTATUS					retValRaspEventNotifyFunc,
									 XSTATUS					retValRaspOverflowFunc,
									 XSTATUS					retValRaspCofigure,
									 XSTATUS					retValRaspStart,
									 XSTATUS					retValRaspSetEventMask,
									 XSTATUS					retValRaspGetTimerAndPkt,
									 XSTATUS					retValXmwGetCurrent,
									 XSTATUS					retValXmwGetFromTag,
									 XSTATUS					retValXmwGetStreamComp,
									 int						retValGetFixedData)
{
	META_STATUS			metaStatus;
	XSTATUS				xStatus;
	META_CONTEXT		recordContextHandle;
	XULONG				recPktNumber;
	XULONG				recTimer;
	META_PACKET_NUM		pmtPktNum;
	META_PACKET_NUM	        PktNum;

	recTimer = 0;
	recPktNumber = 0;

	metaStatus = McRecUtlStartRecord(XTRUE,
									XFALSE,
									xconRecord,
									pDirectorySpec,
									packetNum,
									zero64,
									currentTime,
									transportType,
									systemType,
									encodingType,
									definitionType,
									videoPid,
									audioPid,
									streamType,
									triggerExecuter,
									eventHighWatermark,
									timeHighWatermark,
									pidIndependentEvents,
									eventMask,
									payloadMask,
									pVars,
									retValRaspReset,
									retValRaspEventNotifyFunc,
									retValRaspOverflowFunc,
									retValRaspCofigure,
									retValRaspSetEventMask,
									retValRaspStart,
									retValXmwGetCurrent,
									retValXmwGetFromTag,
									retValXmwGetStreamComp,
									retValGetFixedData,
									&recordContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
#ifdef META_SUPPORT_STORE_DRM_DATA
	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSubLicense_CreateIndex(recordContextHandle);
		META_PRINT_0(META_MESSAGE_DEBUG,"MetaSubLicense_CreateIndex");
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
	if (metaStatus == META_SUCCESS)
	{		
		metaStatus = McRecUtlStoreSubLicenseData(
											recordContextHandle,											
											strlen("licensedata")+1,
											"licensedata");	
		
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}		
#endif

#ifdef META_BUILD_ES_PES_INDEXING
	if (metaStatus == META_SUCCESS)
	{
		xStatus = RaspLowStubSetDbName(	recordContextHandle,
										xconRecord,
										pInputDbName);
		if (xStatus != XSTATUS_OK)
		{
			metaStatus = META_FAILURE;
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
#endif

	if (metaStatus == META_SUCCESS)
	{
		if (pVars[PMT_VAR].varType == PMT_VAR)
		{
			XI64SetLong(&pmtPktNum, 0, 0);
			metaStatus = McRecUtlSavePmtData(
											recordContextHandle,
											pVars[PMT_VAR].pVarData,
											pVars[PMT_VAR].varDataLength,
											pmtPktNum);
		}
		else
		{
			metaStatus = META_FAILURE;
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
	
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlSendRaspEvent(
										xconRecord, 
										videoPid,
										FIRST_RECORDED_PACKET,
										RASP_PKT_TO_ADD_FOR_2MBIT,
										1,
										&recPktNumber,
										&recTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
	
	if (metaStatus == META_SUCCESS)
	{
		/* ~30 seconds of recording, rasp event every 70 milli */
		metaStatus = McRecUtlSendRaspEvent(
									xconRecord,
									videoPid,
									INTERNAL_RASP_TICK,
									RASP_PKT_TO_ADD_FOR_2MBIT,
									300, 
									&recPktNumber,
									&recTimer); 
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	#ifdef META_SUPPORT_STORE_DRM_DATA

		XI64SetLong(&PktNum, 0, recPktNumber);
		metaStatus = McRecUtlStoreSubLicenseDatabyPacket(
											recordContextHandle,											
											strlen("licensedata1")+1,
											"licensedata1",
											PktNum);	
		
		META_PRINT_1(META_MESSAGE_DEBUG,"McRecUtlStoreSubLicenseDatabyPacket=%ld",recPktNumber);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	#endif

		metaStatus = McRecUtlSendRaspEvent(
									xconRecord,
									videoPid,
									INTERNAL_RASP_TICK,
									RASP_PKT_TO_ADD_FOR_2MBIT,
									130, 
									&recPktNumber,
									&recTimer); 
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
#ifdef META_SUPPORT_STORE_DRM_DATA
	if (metaStatus == META_SUCCESS)
	{		
		metaStatus = McRecUtlStoreSubLicenseData(
											recordContextHandle,											
											strlen("licensedata2")+1,
											"licensedata2");	
		
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSubLicense_CloseIndex(recordContextHandle);
		META_PRINT_0(META_MESSAGE_DEBUG,"MetaSubLicense_CloseIndex");
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
#endif

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlStopRecord(
									xconRecord, 
									recordContextHandle,
									retValRaspReset,
									retValRaspGetTimerAndPkt,
									XTRUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

#ifdef META_BUILD_ES_PES_INDEXING
	xStatus = RaspLowStubRecStopped(xconRecord);
	if (xStatus != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;
	}
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
#endif

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRec_R5000_ScrRec(	
								XCONNECTION				xconRecord,
								char					*pDirectorySpec,
								char					*pInputDbName,
								META_PACKET_NUM			packetNum,
								XI64					zero64,
								XTIME					currentTime,
								XSTREAM_TRANSPORT_TYPE	transportType,
								XSTREAM_SYSTEM_TYPE		systemType,
								XSTREAM_ENCODING_TYPE	encodingType,
								XSTREAM_DEFINITION_TYPE	definitionType,
								XUSHORT                 videoPid,
								XUSHORT					audioPid,
								int						numOfKPs,
								XUSHORT					ecmPid,
								int						*pRecPolarity,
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
								XSTATUS					retValRaspStart,
								XSTATUS					retValRaspSetEventMask,
								XSTATUS					retValRaspGetTimerAndPkt,
								XSTATUS					retValXmwGetCurrent,
								XSTATUS					retValXmwGetFromTag,
								XSTATUS					retValXmwGetStreamComp,
								int						retValGetFixedData,
								XBOOL					bCallStopRec)
{
	META_STATUS			metaStatus;
	XSTATUS				xStatus;
	int					caStatus;
	META_CONTEXT		recordContextHandle;
	XULONG				recordVerContext;
	XULONG				recPktNumber;
	XULONG				recTimer;
	META_PACKET_NUM		pmtPktNum;

	recTimer = 0;
	recPktNumber = 0;

	caStatus = CAMETA_ReqCaComponentHandle(xconRecord, CAMETA_WRITE, 0, &recordVerContext);
	caStatus = CAMETA_AddCaComponent(recordVerContext, CAMETA_WRITE, ecmPid);
	caStatus = CAMETA_AddStreamComponent(recordVerContext, videoPid, ecmPid);
	caStatus = CAMETA_AddStreamComponent(recordVerContext, audioPid, ecmPid);

	metaStatus = McRecUtlStorePecm(
						xconRecord,
						recordVerContext,
						ecmPid,
						(XUCHAR)*pRecPolarity,
						&recPktNumber);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	metaStatus = McRecUtlStartRecord(XFALSE,
									XFALSE,
									xconRecord,
									pDirectorySpec,
									packetNum,
									zero64,
									currentTime,
									transportType,
									systemType,
									encodingType,
									definitionType,
									videoPid,
									audioPid,
									streamType,
									triggerExecuter,
									eventHighWatermark,
									timeHighWatermark,
									pidIndependentEvents,
									eventMask,
									payloadMask,
									pVars,
									retValRaspReset,
									retValRaspEventNotifyFunc,
									retValRaspOverflowFunc,
									retValRaspCofigure,
									retValRaspSetEventMask,
									retValRaspStart,
									retValXmwGetCurrent,
									retValXmwGetFromTag,
									retValXmwGetStreamComp,
									retValGetFixedData,
									&recordContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

#ifdef META_BUILD_ES_PES_INDEXING
	if (metaStatus == META_SUCCESS)
	{
		xStatus = RaspLowStubSetDbName(	recordContextHandle,
										xconRecord,
										pInputDbName);
		if (xStatus != XSTATUS_OK)
		{
			metaStatus = META_FAILURE;
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
#endif

	if (metaStatus == META_SUCCESS)
	{
		if (pVars[PMT_VAR].varType == PMT_VAR)
		{
			XI64SetLong(&pmtPktNum, 0, 0);
			metaStatus = McRecUtlSavePmtData(
											recordContextHandle,
											pVars[PMT_VAR].pVarData,
											pVars[PMT_VAR].varDataLength,
											pmtPktNum);
		}
		else
		{
			metaStatus = META_FAILURE;
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
	
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlSendRaspEvent(
										xconRecord, 
										videoPid,
										FIRST_RECORDED_PACKET | CHANGES_ES_TO_EVEN_SCRAMBLED,
										RASP_PKT_TO_ADD_FOR_2MBIT,
										1,
										&recPktNumber,
										&recTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlSendRaspEvent(
									xconRecord,
									videoPid,
									INTERNAL_RASP_TICK,
									RASP_PKT_TO_ADD_FOR_2MBIT,
									60,				
									&recPktNumber,
									&recTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	*pRecPolarity = SCRAMBLING_ODD; /* pol = 1 */

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlKp(
					recordContextHandle,
				   	recordVerContext,
					xconRecord,
					ecmPid,
					videoPid,
					audioPid,
					RASP_PKT_TO_ADD_FOR_2MBIT,
					125,
					numOfKPs,
					&recPktNumber,
					&recTimer,
					pRecPolarity);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	caStatus = CAMETA_RemoveStreamComponent(recordVerContext, audioPid, ecmPid);
	caStatus = CAMETA_RemoveStreamComponent(recordVerContext, videoPid, ecmPid);
	metaStatus = McRecUtlRemCa(
						recordContextHandle,
						recordVerContext,
						ecmPid,
						XFALSE);

	/*	
		Sleep is needed for the prints in the 
		log to be printed in the correct order:
		otherwise, CAMETA_RemoveStreamComponent / 
		CAMETA_RemoveCaComponent can appear AFTER MetaStopRecord 
	*/
	Sleep(10);

	/*	In case we want to simulate power failure - don't call stop record.
		This way the backup files will not get deleted
		(The code deleting the backup files is in MetaManStopRecord)
	*/
	if (	(metaStatus == META_SUCCESS)
		&&	(bCallStopRec == XTRUE)
		)
	{
		metaStatus = McRecUtlStopRecord(
									xconRecord, 
									recordContextHandle,
									retValRaspReset,
									retValRaspGetTimerAndPkt,
									XTRUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

#ifdef META_BUILD_ES_PES_INDEXING
	xStatus = RaspLowStubRecStopped(xconRecord);
	if (xStatus != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;
	}
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
#endif

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McRec_R5000_ScrRec_NSK2(	
									   XCONNECTION				xconRecord,
									   char						*pDirectorySpec,
									   char						*pInputDbName,
									   META_PACKET_NUM			packetNum,
									   XI64						zero64,
									   XTIME					currentTime,
									   XSTREAM_TRANSPORT_TYPE	transportType,
									   XSTREAM_SYSTEM_TYPE		systemType,
									   XSTREAM_ENCODING_TYPE	encodingType,
									   XSTREAM_DEFINITION_TYPE	definitionType,
									   XUSHORT					videoPid,
									   XUSHORT					audioPid,
									   int						numOfKPs,
									   XUSHORT					ecmPid,
									   int						*pRecPolarity,
									   MW_XSTREAM_TYPE			streamType,
									   TRIGGER_EXECUTOR			triggerExecuter,
									   XUSHORT					eventHighWatermark,
									   XUSHORT					timeHighWatermark,
									   F_RASP_EV_MASK			pidIndependentEvents,
									   F_RASP_EV_MASK			eventMask,
									   F_RASP_EV_MASK			payloadMask,
									   TEST_VAR					*pVars,
									   XSTATUS					retValRaspReset,
									   XSTATUS					retValRaspEventNotifyFunc,
									   XSTATUS					retValRaspOverflowFunc,
									   XSTATUS					retValRaspCofigure,
									   XSTATUS					retValRaspStart,
									   XSTATUS					retValRaspSetEventMask,
									   XSTATUS					retValRaspGetTimerAndPkt,
									   XSTATUS					retValXmwGetCurrent,
									   XSTATUS					retValXmwGetFromTag,
									   XSTATUS					retValXmwGetStreamComp,
									   int						retValGetFixedData,
									   XBOOL					bCallStopRec)
{
	META_STATUS			metaStatus;
	XSTATUS				xStatus;
	int					caStatus;
	META_CONTEXT		recordContextHandle;
	XULONG				recordVerContext;
	XULONG				recPktNumber;
	XULONG				recTimer;
	META_PACKET_NUM		pmtPktNum;

	recTimer = 0;
	recPktNumber = 0;

	recordVerContext = 0;

	/*	error case: trying to store PECM where there is still 
		no open context in meta_ver. We expect to get META_FAILURE	*/
	metaStatus = McRecUtlStorePecm(
							xconRecord,
							recordVerContext,
							ecmPid,
							(XUCHAR)*pRecPolarity,
							&recPktNumber);
	CU_ASSERT_EQUAL(metaStatus,META_FAILURE);

	caStatus = CAMETA_ReqCaComponentHandle(xconRecord, CAMETA_WRITE, 0, &recordVerContext);
	caStatus = CAMETA_AddCaComponent(recordVerContext, CAMETA_WRITE, ecmPid);
	caStatus = CAMETA_AddStreamComponent(recordVerContext, videoPid, ecmPid);
	caStatus = CAMETA_AddStreamComponent(recordVerContext, audioPid, ecmPid);

	/*	error case (pre record pecm): send a xcon that doesn't exist in meta_ver	*/
	metaStatus = McRecUtlStorePecm(
								(xconRecord+1),
								recordVerContext,
								ecmPid,
								(XUCHAR)*pRecPolarity,
								&recPktNumber);
	CU_ASSERT_EQUAL(metaStatus,META_FAILURE);


	/*	valid case (pre record pecm): store PECM where there an open context
		in meta_ver but rasp is not started yet.
		expected PECM packet is 0xffffffff_ffffffff	*/
	metaStatus = McRecUtlStorePecm(
								xconRecord,
								recordVerContext,
								ecmPid,
								(XUCHAR)*pRecPolarity,
								&recPktNumber);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	metaStatus = McRecUtlStartRecord(	XFALSE,
										XFALSE,
										xconRecord,
										pDirectorySpec,
										packetNum,
										zero64,
										currentTime,
										transportType,
										systemType,
										encodingType,
										definitionType,
										videoPid,
										audioPid,
										streamType,
										triggerExecuter,
										eventHighWatermark,
										timeHighWatermark,
										pidIndependentEvents,
										eventMask,
										payloadMask,
										pVars,
										retValRaspReset,
										retValRaspEventNotifyFunc,
										retValRaspOverflowFunc,
										retValRaspCofigure,
										retValRaspSetEventMask,
										retValRaspStart,
										retValXmwGetCurrent,
										retValXmwGetFromTag,
										retValXmwGetStreamComp,
										retValGetFixedData,
										&recordContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	if (metaStatus == META_SUCCESS)
	{
		if (pVars[PMT_VAR].varType == PMT_VAR)
		{
			XI64SetLong(&pmtPktNum, 0, 0);
			metaStatus = McRecUtlSavePmtData(
							recordContextHandle,
							pVars[PMT_VAR].pVarData,
							pVars[PMT_VAR].varDataLength,
							pmtPktNum);
		}
		else
		{
			metaStatus = META_FAILURE;
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlSendRaspEvent(
								xconRecord, 
								videoPid,
								FIRST_RECORDED_PACKET | CHANGES_ES_TO_EVEN_SCRAMBLED,
								RASP_PKT_TO_ADD_FOR_2MBIT,
								1,
								&recPktNumber,
								&recTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlSendRaspEvent(
								xconRecord,
								videoPid,
								INTERNAL_RASP_TICK,
								RASP_PKT_TO_ADD_FOR_2MBIT,
								60,				
								&recPktNumber,
								&recTimer);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	*pRecPolarity = SCRAMBLING_ODD; /* pol = 1 */

	/*	valid case (on going recording): store PECM where there an open context
		in meta_ver and rasp is already started 	*/
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlKp(
							recordContextHandle,
							recordVerContext,
							xconRecord,
							ecmPid,
							videoPid,
							audioPid,
							RASP_PKT_TO_ADD_FOR_2MBIT,
							125,
							numOfKPs,
							&recPktNumber,
							&recTimer,
							pRecPolarity);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	caStatus = CAMETA_RemoveStreamComponent(recordVerContext, audioPid, ecmPid);
	caStatus = CAMETA_RemoveStreamComponent(recordVerContext, videoPid, ecmPid);
	metaStatus = McRecUtlRemCa(
							recordContextHandle,
							recordVerContext,
							ecmPid,
							XFALSE);

	/*	
		Sleep is needed for the prints in the 
		log to be printed in the correct order:
		otherwise, CAMETA_RemoveStreamComponent / 
		CAMETA_RemoveCaComponent can appear AFTER MetaStopRecord 
	*/
	Sleep(10);

	/*	In case we want to simulate power failure - don't call stop record.
		This way the backup files will not get deleted
		(The code deleting the backup files is in MetaManStopRecord)
	*/
	if (	(metaStatus == META_SUCCESS)
		&&	(bCallStopRec == XTRUE)
		)
	{
		metaStatus = McRecUtlStopRecord(
							xconRecord, 
							recordContextHandle,
							retValRaspReset,
							retValRaspGetTimerAndPkt,
							XTRUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}

