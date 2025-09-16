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
#define FILE_NAME			"metaCunit_playbacks.c"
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
#include "metaCunit_writeToQueue.h"
#include "metaCunit_playbackUtl.h"
#include "metaCunit_playbacks.h"
#include "meta_mst.h"
#include "meta_srv.h"
#ifdef META_SUPPORT_STORE_DRM_DATA
#include "meta_sublicense_index.h"
#endif

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

#ifdef META_SUPPORT_STORE_DRM_DATA
uint8_t license_data[64];
#define NUM_LICENSES_BEFORE_CURR_POS 	2
#define MIN_LICENSES_AFTER_CURR_POS  	2
#endif

/* 
 	we use MAX_ASSIGNMENT_FOR_RECORD only to check the assignment for transcoding (which we saved in recording) therefore it dont
	need to be bigger
*/
#define MAX_ASSIGNMENT_FOR_RECORD 20 
#define MAX_SIZE_OF_DATA_BUFFER 30

/******************** LOCAL FUNCTION PROTOTYPES *******************************/


/******************** MODULE-LEVEL DATA ***************************************/


/******************** GLOBAL FUNCTIONS ****************************************/

META_STATUS McPlay_P4000_R3000_ClrRec_30Sec_x1000_start(	
										XCONNECTION			xconPlay,
										char				*pDirectorySpec,
										TEST_VAR			*pVars)
{
	META_STATUS				metaStatus;
	META_CONTEXT			playContextHandle;
	META_TIME				playbackCurrTime;
	META_PACKET_NUM			playbackCurrPktNum;
	META_PACKET_NUM			rangeStartPktNum;
	META_PACKET_NUM			rangeEndPktNum;
	int						timeOrigin;
	META_TIME				timeOffset;
	int						retValGiveFixedData;
	int						playbackSpeed;
	META_PACKET_NUM			hopPacket;
	int						direction;
	META_PACKET_NUM			stopLimitPkt;
	XBOOL					bPlaybackStarted;
#ifdef META_SUPPORT_STORE_DRM_DATA
	SUBLICENSE_ASSIGNMENT   sublicense_data;
	SUBLICENSE_ASSIGNMENT   sublicense_array_before[NUM_LICENSES_BEFORE_CURR_POS];	
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	XBOOL					bRetrive_assignments_time;
	uint16_t				requested_assignments_count;
	uint16_t				*pReturned_assignments_count;
	int i;
#endif	
	XI64SetLong(&rangeStartPktNum, 0, 0);
	XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
	timeOrigin = META_ORIGIN_BEGINNING;
	XI64SetLong(&timeOffset, 0, 0);
	retValGiveFixedData = CAMETA_OK;
	playbackSpeed = 1000;
	XI64SetLong(&hopPacket, 0, 0x600);
	direction = 1;
	XI64SetLong(&stopLimitPkt, 0, 0x98db);	/*	== last event before stop: time = 0_00007594, pkt = 0_000098db	*/
	bPlaybackStarted = XFALSE;
	
	metaStatus = MetaStartPlayback((META_FILE_DIR) pDirectorySpec,
									xconPlay,
									&playContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	/* SetPlaybackTime */
	if (metaStatus == META_SUCCESS)
	{
		bPlaybackStarted = XTRUE;
		metaStatus = McQSetPassiveCallQueueToReadFrom(
								FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
								TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McPlayUtlSetPlaybackTime(
									xconPlay,
									pVars,
									rangeStartPktNum,
									rangeEndPktNum,
									timeOrigin,
									timeOffset,
									retValGiveFixedData,
									playContextHandle,
									&playbackCurrTime,
									&playbackCurrPktNum);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

#ifdef META_SUPPORT_STORE_DRM_DATA
	memset(&sublicense_data,0,sizeof(SUBLICENSE_ASSIGNMENT));

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSubLicense_OpenIndex(playContextHandle);
		META_PRINT_0(META_MESSAGE_DEBUG,"MetaSubLicense_OpenIndex");
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
					
	}

#if 0
	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaSubLicense_RegisterNewAssignmentStoredListener(playContextHandle,);
		META_PRINT_0(META_MESSAGE_DEBUG,"MetaSubLicense_RegisterNewAssignmentStoredListener");
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
#endif
	if(metaStatus == META_SUCCESS)
	{
		sublicense_data.data_length = 64;
		sublicense_data.pData = license_data;

		metaStatus = MetaSubLicense_GetFirstAssignment(playContextHandle,&sublicense_data);
		if(metaStatus == META_SUCCESS)
		META_PRINT_3(META_MESSAGE_DEBUG,"MetaSubLicense_GetFirstAssignment sublicense_data.lenght=%ld time=%s, pkt=%s",
		sublicense_data.data_length,MetaUtlXi64ToHex(sublicense_data.position_by_time, hex64Buffer1),
								MetaUtlXi64ToHex(sublicense_data.position_by_packet, hex64Buffer2));		
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
#endif
	/* ReportSpeed */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, playbackSpeed);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* Calling MetaSetPlaybackPacketNumber in a loop */
	if (metaStatus == META_SUCCESS)
	{
#ifdef META_SUPPORT_STORE_DRM_DATA
        if(metaStatus == META_SUCCESS)
		{
			bRetrive_assignments_time = XTRUE;
			requested_assignments_count = 1;
		
			for(i=0;i<requested_assignments_count;i++)
			{
				memset(&sublicense_array_before[i],0,sizeof(SUBLICENSE_ASSIGNMENT));
						sublicense_array_before[i].data_length = 64;			
						sublicense_array_before[i].pData = license_data;					
			}	
								
			metaStatus = MetaSubLicense_GetNextAssigFromPktOptTime(playContextHandle,playbackCurrPktNum,requested_assignments_count,bRetrive_assignments_time,&sublicense_array_before,&pReturned_assignments_count);
			if(metaStatus == META_SUCCESS)
			META_PRINT_3(META_MESSAGE_DEBUG,"MetaSubLicense_GetNextAssigFromPktOptTime sublicense_data.lenght=%ld time=%s, pkt=%s",
			sublicense_data.data_length,MetaUtlXi64ToHex(sublicense_data.position_by_time, hex64Buffer1),
												MetaUtlXi64ToHex(sublicense_data.position_by_packet, hex64Buffer2));
					
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
#endif	
		/*	Clear recording:  no Prepare/Apply pecm, numOfKp is 0
			no fnRange, no fixedDataNotify or PmtNotify	- was done 
			before when McPlayUtlSetPlaybackTime was called
		*/
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										0,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										0,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);

		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

#ifdef META_SUPPORT_STORE_DRM_DATA		
		if(metaStatus == META_SUCCESS)
		{
			bRetrive_assignments_time = XFALSE;
			requested_assignments_count = 2;

			for(i=0;i<requested_assignments_count;i++)
			{
				memset(&sublicense_array_before[i],0,sizeof(SUBLICENSE_ASSIGNMENT));
				sublicense_array_before[i].data_length = 64;			
				sublicense_array_before[i].pData = license_data;					
	        }

			metaStatus = MetaSubLicense_GetNextAssigFromPktOptTime(playContextHandle,playbackCurrPktNum,requested_assignments_count,bRetrive_assignments_time,&sublicense_array_before,&pReturned_assignments_count);
			if(metaStatus == META_SUCCESS)
			META_PRINT_3(META_MESSAGE_DEBUG,"MetaSubLicense_GetNextAssigFromPktOptTime sublicense_data.lenght=%ld time=%s, pkt=%s",
			sublicense_data.data_length,MetaUtlXi64ToHex(sublicense_data.position_by_time, hex64Buffer1),
										MetaUtlXi64ToHex(sublicense_data.position_by_packet, hex64Buffer2));			
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
		if(metaStatus == META_SUCCESS)
		{
			memset(&sublicense_data,0,sizeof(SUBLICENSE_ASSIGNMENT));
			sublicense_data.data_length = 64;			
			sublicense_data.pData = license_data;
		
			metaStatus = MetaSubLicense_GetCurrentAssignment(playContextHandle,&sublicense_data);
			if(metaStatus == META_SUCCESS)
			META_PRINT_3(META_MESSAGE_DEBUG,"MetaSubLicense_GetCurrentAssignment sublicense_data.lenght=%ld time=%s, pkt=%s",
			sublicense_data.data_length,MetaUtlXi64ToHex(sublicense_data.position_by_time, hex64Buffer1),
									MetaUtlXi64ToHex(sublicense_data.position_by_packet, hex64Buffer2));
			
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
		if(metaStatus == META_SUCCESS)
		{
			memset(&sublicense_data,0,sizeof(SUBLICENSE_ASSIGNMENT));
			sublicense_data.data_length = 64;			
			sublicense_data.pData = license_data;		
			
			metaStatus = MetaSubLicense_GetAssignmentByPacket(playContextHandle,playbackCurrPktNum,&sublicense_data);
			if(metaStatus == META_SUCCESS)
			META_PRINT_3(META_MESSAGE_DEBUG,"MetaSubLicense_GetAssignmentByPacket sublicense_data.lenght=%ld time=%s, pkt=%s",
			sublicense_data.data_length,MetaUtlXi64ToHex(sublicense_data.position_by_time, hex64Buffer1),
										MetaUtlXi64ToHex(sublicense_data.position_by_packet, hex64Buffer2));
			
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
#endif
	}	

	if (bPlaybackStarted == XTRUE)
	{
#ifdef META_SUPPORT_STORE_DRM_DATA
		if(metaStatus == META_SUCCESS)
		{
			metaStatus = MetaSubLicense_CloseIndex(playContextHandle);
			META_PRINT_0(META_MESSAGE_DEBUG,"MetaSubLicense_CloseIndex");
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
#endif		
                metaStatus = MetaStopPlayback(playContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McPlay_P4000_R3000_ClrRec_30Sec_x1000_start_with_transcoding(	
										XCONNECTION			xconPlay,
										char				*pDirectorySpec,
										TEST_VAR			*pVars,
										ASSIGNMENT_DATA 	*pAssignmentData,
										const int 			numOfAssignmentData)
{
	META_STATUS				metaStatus;
	META_CONTEXT			playContextHandle;
	META_TIME				playbackCurrTime;
	META_PACKET_NUM			playbackCurrPktNum;
	META_PACKET_NUM			rangeStartPktNum;
	META_PACKET_NUM			rangeEndPktNum;
	int						timeOrigin;
	META_TIME				timeOffset;
	int						retValGiveFixedData;
	int						playbackSpeed;
	META_PACKET_NUM			hopPacket;
	int						direction;
	META_PACKET_NUM			stopLimitPkt;
	XBOOL					bPlaybackStarted;
	
	
	XI64SetLong(&rangeStartPktNum, 0, 0);
	XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
	timeOrigin = META_ORIGIN_BEGINNING;
	XI64SetLong(&timeOffset, 0, 0);
	retValGiveFixedData = CAMETA_OK;
	playbackSpeed = 1000;
	XI64SetLong(&hopPacket, 0, 0x600);
	direction = 1;
	XI64SetLong(&stopLimitPkt, 0, 0x98db);	/*	== last event before stop: time = 0_00007594, pkt = 0_000098db	*/
	bPlaybackStarted = XFALSE;

	metaStatus = MetaStartPlayback((META_FILE_DIR) pDirectorySpec,
									xconPlay,
									&playContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	/* SetPlaybackTime */
	if (metaStatus == META_SUCCESS)
	{
		bPlaybackStarted = XTRUE;
		metaStatus = McQSetPassiveCallQueueToReadFrom(
								FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
								TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McPlayUtlSetPlaybackTime(
									xconPlay,
									pVars,
									rangeStartPktNum,
									rangeEndPktNum,
									timeOrigin,
									timeOffset,
									retValGiveFixedData,
									playContextHandle,
									&playbackCurrTime,
									&playbackCurrPktNum);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* ReportSpeed */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, playbackSpeed);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* Calling MetaSetPlaybackPacketNumber in a loop */
	if (metaStatus == META_SUCCESS)
	{
		/*	Clear recording:  no Prepare/Apply pecm, numOfKp is 0
			no fnRange, no fixedDataNotify or PmtNotify	- was done 
			before when McPlayUtlSetPlaybackTime was called
		*/
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										0,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										0,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);		

		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = McRecUtlTranscoding(pAssignmentData,numOfAssignmentData);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
	
	if (bPlaybackStarted == XTRUE)
	{
		metaStatus = MetaStopPlayback(playContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McPlay_transcoding(	
										XCONNECTION			xconPlay,
										char				*pDirectorySpec,
										TEST_VAR			*pVars,
										ASSIGNMENT_DATA		*pExpectedAssignment,
										const XULONG		numOfExpectedAssignment)
{
	META_STATUS				metaStatus;
	META_CONTEXT			playContextHandle;
	META_TIME				playbackCurrTime;
	META_PACKET_NUM			playbackCurrPktNum;
	META_PACKET_NUM			rangeStartPktNum;
	META_PACKET_NUM			rangeEndPktNum;
	int						timeOrigin;
	META_TIME				timeOffset;
	int						retValGiveFixedData;
	int						playbackSpeed;
	META_PACKET_NUM			hopPacket;
	int						direction;
	META_PACKET_NUM			stopLimitPkt;
	XBOOL					bPlaybackStarted;
	META_HEX64				hex64Buffer;
	int 					i;
	META_PACKET_NUM			fromPacketNum;
	XULONG					returnedAssignmentsCount;
	ASSIGNMENT_DATA			aAssignmentData[MAX_ASSIGNMENT_FOR_RECORD];
	char					dataBuffer[MAX_ASSIGNMENT_FOR_RECORD][MAX_SIZE_OF_DATA_BUFFER];
	char					expectedBuffer[MAX_SIZE_OF_DATA_BUFFER];
	char					returnValBuffer[MAX_SIZE_OF_DATA_BUFFER];
	META_PACKET_NUM			subResult;
		
	XI64SetLong(&rangeStartPktNum, 0, 0);
	XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
	timeOrigin = META_ORIGIN_BEGINNING;
	XI64SetLong(&timeOffset, 0, 0);
	retValGiveFixedData = CAMETA_OK;
	playbackSpeed = 1000;
	XI64SetLong(&hopPacket, 0, 0x600);
	direction = 1;
	XI64SetLong(&stopLimitPkt, 0, 0x98db);	/*	== last event before stop: time = 0_00007594, pkt = 0_000098db	*/
	bPlaybackStarted = XFALSE;

	for (i=0 ; i< MAX_ASSIGNMENT_FOR_RECORD;i++)
	{
		aAssignmentData[i].dataBuffer=dataBuffer[i];
	}

	metaStatus = MetaStartPlayback((META_FILE_DIR) pDirectorySpec,
									xconPlay,
									&playContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);


	XI64SetLong(&fromPacketNum, 0, 0);
	
	metaStatus = MetaSrvGetNextAssignmentsDataFromPacket(playContextHandle,
														"randomPacketsType",
														fromPacketNum,
														numOfExpectedAssignment,
														&returnedAssignmentsCount,
														&aAssignmentData);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	for (i=0 ; i< returnedAssignmentsCount;i++)
	{
		if (	aAssignmentData[i].dataLength != pExpectedAssignment[i].dataLength 
			||	strncmp(aAssignmentData[i].dataBuffer,pExpectedAssignment[i].dataBuffer,pExpectedAssignment[i].dataLength)!=0
			||	!XI64Equal(&(aAssignmentData[i].dataPacketNumber),&(pExpectedAssignment[i].dataPacketNumber)))
		{
			META_PRINT_2(META_MESSAGE_ERROR, 
							"Unexpect values returned from function MetaSrvGetNextAssignmentsDataFromPacket: "
							"Expected Assignment: %s "
							"returned assignment: %s ",
							pExpectedAssignment[i].dataBuffer,
							aAssignmentData[i].dataBuffer);
			CU_FAIL("Unexpect values returned from function MetaSrvGetNextAssignmentsDataFromPacket: ");
			break;
		}
	}

	/* 
		Here we want to simulate getting next assignments from append point and also user asking for more assignment than exist.
		in recording we save all assignment swice (10 in record and 10 in append ) this test start from append point and ask for 11 next.
		Supposed to return same assignment as in last test with packet offset of 0x50000
	*/
	XI64SetLong(&fromPacketNum, 0, 0x50000);
	metaStatus = MetaSrvGetNextAssignmentsDataFromPacket(playContextHandle,
														"randomPacketsType",
														fromPacketNum,
														numOfExpectedAssignment+1,
														&returnedAssignmentsCount,
														&aAssignmentData);

	for (i=0 ; i< returnedAssignmentsCount;i++)
	{
		XI64Sub(&subResult,&(aAssignmentData[i].dataPacketNumber),&fromPacketNum);
		if (	aAssignmentData[i].dataLength != pExpectedAssignment[i].dataLength 
			||	strncmp(aAssignmentData[i].dataBuffer,pExpectedAssignment[i].dataBuffer,pExpectedAssignment[i].dataLength)!=0
			||	!XI64Equal(&subResult,&(pExpectedAssignment[i].dataPacketNumber)))
		{
			META_PRINT_2(META_MESSAGE_ERROR, 
							"Unexpect values returned from function MetaSrvGetNextAssignmentsDataFromPacket: "
							"Expected Assignment: %s "
							"returned assignment: %s ",
							pExpectedAssignment[i].dataBuffer,
							aAssignmentData[i].dataBuffer);
			CU_FAIL("Unexpect values returned from function MetaSrvGetNextAssignmentsDataFromPacket: ");
			break;
		}
	}

	if (bPlaybackStarted == XTRUE)
	{
		metaStatus = MetaStopPlayback(playContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McPlay_P4000_R3000_ClrUpcRec_ConvertPts(	
											XCONNECTION			xconPlay,
											char				*pDirectorySpec,
											TEST_VAR			*pVars,
											CONVERT_PTS_TEST		*pConvertPtsTest)
{
	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	META_STATUS				convertTestStatus;
	META_CONTEXT			playContextHandle;
	META_TIME				playbackCurrTime;
	META_PACKET_NUM			playbackCurrPktNum;
	META_PACKET_NUM			rangeStartPktNum;
	META_PACKET_NUM			rangeEndPktNum;
	int						timeOrigin;
	META_TIME				timeOffset;
	int						retValGiveFixedData;
	int						playbackSpeed;
	META_PACKET_NUM			hopPacket;
	int						direction;
	META_PACKET_NUM			stopLimitPkt;
	int						featuresVersion;
	XULONG					featuresBitmask;
	META_TIME				convertedTime;
	META_PACKET_NUM			convertedPktNum;
	int						i;
	XBOOL					bPlaybackStarted;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;

	XI64SetLong(&rangeStartPktNum, 0, 0);
	XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
	timeOrigin = META_ORIGIN_BEGINNING;
	XI64SetLong(&timeOffset, 0, 0);
	retValGiveFixedData = CAMETA_OK;
	playbackSpeed = 1000;
	bPlaybackStarted = XFALSE;

	metaStatus = MetaStartPlayback((META_FILE_DIR) pDirectorySpec,
									xconPlay,
									&playContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	/* SetPlaybackTime */
	if (metaStatus == META_SUCCESS)
	{
		bPlaybackStarted = XTRUE;
		metaStatus = McQSetPassiveCallQueueToReadFrom(
										FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
										TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McPlayUtlSetPlaybackTime(
										xconPlay,
										pVars,
										rangeStartPktNum,
										rangeEndPktNum,
										timeOrigin,
										timeOffset,
										retValGiveFixedData,
										playContextHandle,
										&playbackCurrTime,
										&playbackCurrPktNum);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* ReportSpeed */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, playbackSpeed);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus  = MetaMstGetSupportedFeatures(playContextHandle,
												  &featuresVersion,
												  &featuresBitmask);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* Calling MetaSetPlaybackPacketNumber in a loop */
	if (metaStatus == META_SUCCESS)
	{
		/*	Clear recording:  no Prepare/Apply pecm, numOfKp is 0
			no fnRange, no fixedDataNotify or PmtNotify	- was done 
			before when McPlayUtlSetPlaybackTime was called
		*/
		i = 0;
		direction = 1;
		XI64SetLong(&hopPacket, 0, 0);

		while (		(i < MAX_CONVERT_TESTS)
				&&	(!MetaUtlTestInvalidUI64(&pConvertPtsTest[i].playbackCurrPktNum))
				)
		{
			/*	init variables for next convert test	*/
			convertTestStatus = META_SUCCESS;
			MetaUtlTestInvalidUI64(&convertedTime);
			MetaUtlTestInvalidUI64(&convertedPktNum);

			/*	set position according to array for next convert test	*/
			XI64Set(&stopLimitPkt, &pConvertPtsTest[i].playbackCurrPktNum);
			XI64Set(&playbackCurrPktNum, &pConvertPtsTest[i].playbackCurrPktNum);

			metaStatus = McPlayUtlSetPlaybackPktNum(
												xconPlay,
												playContextHandle,
												0,			/* Verifier play context */
												hopPacket,	/* Packets to add to current pkt*/
												stopLimitPkt,	/* The maximum pkt to reach to */
												&playbackCurrPktNum,
												direction,		/* 0 - REW, 1 - FF */
												XTRUE,			/* XTRUE - Stops exactly at stopLimitPktNum */
												NULL,			/* Array of KPs - not relevant to clear */
												0,				/* numOfKP - not relevant to clear */
												0,				/* ecmPid - not relevant to clear */
												rangeStartPktNum,
												rangeEndPktNum,
												NULL,			/* pVars - not relevant, no notification is expected */
												XFALSE,			/* bFnRange - not relevant, no fnRange is expected */
												XFALSE,			/* bFixedData - not relevant, no fixedDataNotify is expected */
												XFALSE,			/* bPmtNotify - not relevant, no pmtNotify is expected */
												XFALSE,			/* bCalcRange - don't call range, not relevant,
																	since range doesn't change, clear rec */
												0);				/* retValGiveFixedData - not relevant*/

			if (metaStatus == META_SUCCESS)
			{
				/*	
				META_PRINT_4(moduleDebug, 
								"Calling MetaMstConvertPtsToTimeAndPacket with: "
								"con=%#x, pts=%s, convertTimeOffset=%s, maxSearchTime=%#x",
								playContextHandle,
								MetaUtlXi64ToHex(pConvertPtsTest[i].requestedPts, hex64Buffer),
								MetaUtlXi64ToHex(pConvertPtsTest[i].pTimeOffset, hex64Buffer2),
								maxSearchTime);
				*/		 
				tempStatus  = MetaMstConvertPtsToTimeAndPacket (
											playContextHandle,
											&pConvertPtsTest[i].requestedPts,
											pConvertPtsTest[i].origin,					   
											pConvertPtsTest[i].pTimeOffset,
											pConvertPtsTest[i].pPacketOffset,
											pConvertPtsTest[i].isSearchForward,
											pConvertPtsTest[i].maxSearchTime, /* how long to search from origin point */
											&convertedTime,
											&convertedPktNum);
				/*	
				META_PRINT_5(moduleDebug, 
								"MetaMstConvertPtsToTimeAndPacket returned: "
								"con=%#x, status=%s, pts=%s, ret time=%s, ret pkt=%s",
								playContextHandle,
								MetaUtlStatusToString(tempStatus),
								MetaUtlXi64ToHex(pConvertPtsTest[i].requestedPts, hex64Buffer),
								MetaUtlXi64ToHex(convertedTime, hex64Buffer2),
								MetaUtlXi64ToHex(convertedPktNum, hex64Buffer2));
				*/

				/*	If all low & high time & packet are invalid, we expect 
					convert to fail (i.e tempStatus should not be META_SUCCESS)	*/
				if	(	(MetaUtlTestInvalidUI64(&pConvertPtsTest[i].lowConvertedTime))
					&&	(MetaUtlTestInvalidUI64(&pConvertPtsTest[i].highConvertedTime))
					&&	(MetaUtlTestInvalidUI64(&pConvertPtsTest[i].lowConvertedPktNum))
					&&	(MetaUtlTestInvalidUI64(&pConvertPtsTest[i].highConvertedPktNum))
					)
				{
					if (tempStatus == META_SUCCESS)
					{
						convertTestStatus = META_FAILURE;
						CU_ASSERT_EQUAL(convertTestStatus,META_SUCCESS);
						META_PRINT_4(META_MESSAGE_ERROR, 
							"MetaMstConvertPtsToTimeAndPacket returned a converted value "
							"where it should not have found a pts, "
							"con=%#x, i=%d, ret time=%s, ret pkt=%s",
							playContextHandle,
							i,
							MetaUtlXi64ToHex(convertedTime, hex64Buffer),
							MetaUtlXi64ToHex(convertedPktNum, hex64Buffer2));
					}
				} else if (pConvertPtsTest[i].bIsEqual == XTRUE)
				{
					/*	If bIsEqual == XTRUE then we expect both low & high time & packet to be
						equal to the returned value	*/
					if	(	(!XI64Equal(&convertedTime, &pConvertPtsTest[i].lowConvertedTime))
						||	(!XI64Equal(&convertedTime, &pConvertPtsTest[i].highConvertedTime))
						||	(!XI64Equal(&convertedPktNum, &pConvertPtsTest[i].lowConvertedPktNum))
						||	(!XI64Equal(&convertedPktNum, &pConvertPtsTest[i].highConvertedPktNum))
						)
					{
						convertTestStatus = META_FAILURE;
						CU_ASSERT_EQUAL(convertTestStatus,META_SUCCESS);
						META_PRINT_6(META_MESSAGE_ERROR, 
								"MetaMstConvertPtsToTimeAndPacket returned: "
								"con=%#x, i=%d, expectedTime=%s, expectedPkt=%s, "
								"ret time=%s, ret pkt=%s",
								playContextHandle,
								i,
								MetaUtlXi64ToHex(pConvertPtsTest[i].lowConvertedTime, hex64Buffer),
								MetaUtlXi64ToHex(pConvertPtsTest[i].lowConvertedPktNum, hex64Buffer2),
								MetaUtlXi64ToHex(convertedTime, hex64Buffer3),
								MetaUtlXi64ToHex(convertedPktNum, hex64Buffer4));
					}
				}
				else
				{
	
					/*	If bIsEqual == XFALSE and all low & high time & packet are NOT invalid, 
						we expect convert to succeed (i.e tempStatus should be META_SUCCESS)
						and convertedTime and convertedPktNum should be between low and high	*/
					 if (		(tempStatus == META_SUCCESS)
						&&	(	(XI64GR(&convertedTime, &pConvertPtsTest[i].lowConvertedTime))
							&&	(XI64GR(&pConvertPtsTest[i].highConvertedTime, &convertedTime))
							)
						&&	(	(XI64GR(&convertedPktNum, &pConvertPtsTest[i].lowConvertedPktNum))
							&&	(XI64GR(&pConvertPtsTest[i].highConvertedPktNum, &convertedPktNum))
							)
						)
					{
						convertTestStatus = META_SUCCESS;
					}
					else
					{
						convertTestStatus = META_FAILURE;
						CU_ASSERT_EQUAL(convertTestStatus,META_SUCCESS);
						META_PRINT_5(META_MESSAGE_ERROR, 
								"MetaMstConvertPtsToTimeAndPacket returned: "
								"con=%#x, i=%d, status=%s, expectedLowTime=%s, expectedHighTime=%s ",
								playContextHandle,
								i,
								MetaUtlStatusToString(tempStatus),
								MetaUtlXi64ToHex(pConvertPtsTest[i].lowConvertedTime, hex64Buffer),
								MetaUtlXi64ToHex(pConvertPtsTest[i].highConvertedTime, hex64Buffer2));
						META_PRINT_4(META_MESSAGE_ERROR, 
								"expectedLowPkt=%s, expectedHighPkt=%s, ret time=%s, ret pkt=%s",
								MetaUtlXi64ToHex(pConvertPtsTest[i].lowConvertedPktNum, hex64Buffer),
								MetaUtlXi64ToHex(pConvertPtsTest[i].highConvertedPktNum, hex64Buffer2),
								MetaUtlXi64ToHex(convertedTime, hex64Buffer3),
								MetaUtlXi64ToHex(convertedPktNum, hex64Buffer4));
					}
				}
			}

			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
			i++;
		}
	}

	if (bPlaybackStarted == XTRUE)
	{
		metaStatus = MetaStopPlayback(playContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McPlay_P6000_R5000_ScrRec_x1000_start(	
									XCONNECTION				xconPlay,
									char					*pDirectorySpec,
									XUSHORT					videoPid,
									XUSHORT					audioPid,
									XUSHORT					ecmPid,
									TEST_VAR				*pVars,
									PLAYBACK_KEY_PERIOD		*pPlaybackKP,
									int						numOfKP,
									XSTREAM_TRANSPORT_TYPE	transportType,
									XSTREAM_SYSTEM_TYPE		systemType,
									XSTREAM_ENCODING_TYPE	encodingType,
									XSTREAM_DEFINITION_TYPE	definitionType,
									XSTATUS					retValXmwGetFromTag,
									XSTATUS					retValXmwGetStreamComp,
									ASSIGNMENT_DATA			*expectedAssignment)
{
	META_STATUS						metaStatus;
	int								caStatus;
	META_CONTEXT					playContextHandle;
	XULONG							playVerContextHandle;
	META_TIME						playbackCurrTime;
	META_PACKET_NUM					playbackCurrPktNum;
	META_PACKET_NUM					rangeStartPktNum;
	META_PACKET_NUM					rangeEndPktNum;
	int								timeOrigin;
	META_TIME						timeOffset;
	int								retValGiveFixedData;
	int								playbackSpeed;
	META_PACKET_NUM					hopPacket;
	int								direction;
	META_PACKET_NUM					stopLimitPkt;
	const CAMETA_REQUEST_PARAMS		*pRequestParams;
	int								i;
	XBOOL							bPlaybackStarted;
/*************************transcoding*************************************/
	XULONG							pReturnedAssignmentsCount;
	META_PACKET_NUM					from_packet;
	ASSIGNMENT_DATA					aAssignmentData[10];
	char 							buffer[10][50];
/*************************transcoding*************************************/	

	/*	Last event before stop: time = 0x0_00009e98, pkt = 0x0_0000ce2d	*/

	XI64SetLong(&rangeStartPktNum, 0, 0);
	XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
	timeOrigin = META_ORIGIN_BEGINNING;
	XI64SetLong(&timeOffset, 0, 0);
	retValGiveFixedData = CAMETA_OK;
	playbackSpeed = 1000;
	XI64SetLong(&hopPacket, 0, 0);
	direction = 1;
	XI64SetLong(&stopLimitPkt, 0, 0);
	pRequestParams = NULL;
	bPlaybackStarted = XFALSE;

/*************************transcoding*************************************/
	for (i=0 ; i<10 ; i++)
	{
		aAssignmentData[i].dataBuffer=buffer[i];
	}
	XI64SetLong(&from_packet,0,0);
/*************************transcoding*************************************/

	metaStatus = MetaStartPlayback((META_FILE_DIR) pDirectorySpec,
									xconPlay,
									&playContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	/* SetPlaybackTime */
	if (metaStatus == META_SUCCESS)
	{
		bPlaybackStarted = XTRUE;
		metaStatus = McQSetPassiveCallQueueToReadFrom(
			FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
			TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McPlayUtlSetPlaybackTime(
			xconPlay,
			pVars,
			rangeStartPktNum,
			rangeEndPktNum,
			timeOrigin,
			timeOffset,
			retValGiveFixedData,
			playContextHandle,
			&playbackCurrTime,
			&playbackCurrPktNum);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* ReportSpeed */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, playbackSpeed);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
	if (metaStatus == META_SUCCESS)
	{
		caStatus = CAMETA_ReqCaComponentHandle(xconPlay,
											   CAMETA_READ,
											   ecmPid,
											   &playVerContextHandle);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		caStatus = CAMETA_ControlFunction(playVerContextHandle,
										CAMETA_CP_RESEND_OFF,
										pRequestParams);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/* MAX_PECM_PREPARE = 5 - maybe move this define to meta_stb.h to be able to use it here as well? */
		for(i=0; (i<numOfKP) && (i<5); i++)
		{
			pPlaybackKP[i].retValPrepareCw = CAMETA_IN_PROGRESS;
		}

		metaStatus = McQSetPassiveCallQueueToReadFrom(
			FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
			XMD_VER_TASK_TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/*	Range is closed as a result of calling CAMETA_AddCaComponent	*/
		XI64SetLong(&rangeStartPktNum, 0x7fffffff, 0xffffffff);

		metaStatus = McPlayUtlAddCaComponent(
								playContextHandle,
								playVerContextHandle,
								CAMETA_READ,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/*	AddStreamComponent - for video pid	*/
		metaStatus = McUtlPlayAddStreamComponent(
									xconPlay,
									playVerContextHandle,
									ecmPid,
									videoPid,
									transportType,
									systemType,
									encodingType,
									definitionType,
									XVIDEO_T,
									retValXmwGetFromTag,
									retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/*	AddStreamComponent - for audio pid	*/
		metaStatus = McUtlPlayAddStreamComponent(
									xconPlay,
									playVerContextHandle,
									ecmPid,
									audioPid,
									transportType,
									systemType,
									encodingType,
									definitionType,
									XAUDIO_T,
									retValXmwGetFromTag,
									retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/*	
		Sleep is needed for the prints in the 
		log to be printed in the correct order:
		otherwise, playAddStreamComponent can 
		appear AFTER MetaStopPlaybak 
	*/
	Sleep(10);

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to 0, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		metaStatus = McPlayUtlSetPlaybackPktNum(
											xconPlay,
											playContextHandle,
											playVerContextHandle,
											hopPacket,
											stopLimitPkt,
											&playbackCurrPktNum,
											direction,
											XTRUE,
											NULL,
											0,
											ecmPid,
											rangeStartPktNum,
											rangeEndPktNum,
											NULL,
											XFALSE,
											XFALSE,
											XFALSE,
											XFALSE,
											0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* RecScr KPs:
	0                    1                  2                  3                 4
	|--|---------------|--|---------------|--|---------------|--|---------------|--|---------------
		0  0            15af  171b          43e5  4551         721b  7387         a051  a1bd  
	*/

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that have pecm in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[0].bPreparePecm = XFALSE;
		pPlaybackKP[0].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0);
		XI64SetLong(&rangeEndPktNum, 0, 0x171a);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x100, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x100);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x100);
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										playVerContextHandle,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[1].bPreparePecm = XFALSE;
		pPlaybackKP[1].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0);
		XI64SetLong(&rangeEndPktNum, 0, 0x43e4);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x600, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x3000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										playVerContextHandle,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XTRUE;
		pPlaybackKP[0].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[0].bPreparePecm = XFALSE;
		pPlaybackKP[0].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x171b);
		XI64SetLong(&rangeEndPktNum, 0, 0x721a);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x600, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x6000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										playVerContextHandle,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[3].bPreparePecm = XFALSE;
		pPlaybackKP[3].bApplyPecm = XTRUE;
		pPlaybackKP[1].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[1].bPreparePecm = XFALSE;
		pPlaybackKP[1].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x4551);
		XI64SetLong(&rangeEndPktNum, 0, 0xa050);

		metaStatus = McUtlPlayCpProcessed(
									playContextHandle,
									playVerContextHandle,
									ecmPid,
									rangeStartPktNum,
									rangeEndPktNum,
									pPlaybackKP,
									numOfKP,
									XTRUE,
									XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x600, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x9000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										playVerContextHandle,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[4].bPreparePecm = XFALSE;
		pPlaybackKP[4].bApplyPecm = XTRUE;
		pPlaybackKP[2].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x7387);
		XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);

		metaStatus = McUtlPlayCpProcessed(
									playContextHandle,
									playVerContextHandle,
									ecmPid,
									rangeStartPktNum,
									rangeEndPktNum,
									pPlaybackKP,
									numOfKP,
									XTRUE,
									XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x300, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0xce2d);
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										playVerContextHandle,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveStreamComponent(
										playVerContextHandle, 
										audioPid,
										ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveStreamComponent(
										playVerContextHandle, 
										videoPid,
										ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveCaComponent(playVerContextHandle, ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	/*	
		Sleep is needed for the prints in the 
		log to be printed in the correct order:
		otherwise, playRemStreamComponent / 
		playRemCaComponent, can appear AFTER MetaStopPlaybak 
	*/
	Sleep(10);

	if (bPlaybackStarted == XTRUE)	
	{
		metaStatus = MetaStopPlayback(playContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McPlay_P6000_R5000_ScrRec_x1000_Rew_RequestRange(	
											XCONNECTION				xconPlay,
											char					*pDirectorySpec,
											XUSHORT					videoPid,
											XUSHORT					audioPid,
											XUSHORT					ecmPid,
											TEST_VAR				*pVars,
											PLAYBACK_KEY_PERIOD		*pPlaybackKP,
											int						numOfKP,
											XSTREAM_TRANSPORT_TYPE	transportType,
											XSTREAM_SYSTEM_TYPE		systemType,
											XSTREAM_ENCODING_TYPE	encodingType,
											XSTREAM_DEFINITION_TYPE	definitionType,
											XSTATUS					retValXmwGetFromTag,
											XSTATUS					retValXmwGetStreamComp)
{
	META_STATUS						metaStatus;
	int								caStatus;
	META_CONTEXT					playContextHandle;
	XULONG							playVerContextHandle;
	META_TIME						playbackCurrTime;
	META_PACKET_NUM					playbackCurrPktNum;
	META_PACKET_NUM					rangeStartPktNum;
	META_PACKET_NUM					rangeEndPktNum;
	int								timeOrigin;
	META_TIME						timeOffset;
	int								retValGiveFixedData;
	int								playbackSpeed;
	META_PACKET_NUM					hopPacket;
	int								direction;
	META_PACKET_NUM					stopLimitPkt;
	const CAMETA_REQUEST_PARAMS		*pRequestParams;
	int								i;
	XBOOL							bPlaybackStarted;
	META_PACKET_NUM					rangeStart;
	META_PACKET_NUM					rangeLength;

	/*	Last event before stop: time = 0x0_00009e98, pkt = 0x0_0000ce2d	*/

	XI64SetLong(&rangeStartPktNum, 0, 0);
	XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
	timeOrigin = META_ORIGIN_BEGINNING;
	XI64SetLong(&timeOffset, 0, 0);
	retValGiveFixedData = CAMETA_OK;
	playbackSpeed = 1000;
	XI64SetLong(&hopPacket, 0, 0);
	direction = 1;
	XI64SetLong(&stopLimitPkt, 0, 0);
	pRequestParams = NULL;
	bPlaybackStarted = XFALSE;
	
	metaStatus = MetaStartPlayback((META_FILE_DIR) pDirectorySpec,
									xconPlay,
									&playContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	/* SetPlaybackTime */
	if (metaStatus == META_SUCCESS)
	{
		bPlaybackStarted = XTRUE;
		metaStatus = McQSetPassiveCallQueueToReadFrom(
									FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
									TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McPlayUtlSetPlaybackTime(
									xconPlay,
									pVars,
									rangeStartPktNum,
									rangeEndPktNum,
									timeOrigin,
									timeOffset,
									retValGiveFixedData,
									playContextHandle,
									&playbackCurrTime,
									&playbackCurrPktNum);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* ReportSpeed */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, playbackSpeed);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
	if (metaStatus == META_SUCCESS)
	{
		caStatus = CAMETA_ReqCaComponentHandle(xconPlay,
											  CAMETA_READ,
											  ecmPid,
											  &playVerContextHandle);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		caStatus = CAMETA_ControlFunction(playVerContextHandle,
										  CAMETA_CP_RESEND_OFF,
										  pRequestParams);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/* MAX_PECM_PREPARE = 5 - maybe move this define to meta_stb.h to be able to use it here as well? */
		for(i=0; (i<numOfKP) && (i<5); i++)
		{
			pPlaybackKP[i].retValPrepareCw = CAMETA_IN_PROGRESS;
		}

		metaStatus = McQSetPassiveCallQueueToReadFrom(
										FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
										XMD_VER_TASK_TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/*	Range is closed as a result of calling CAMETA_AddCaComponent	*/
		XI64SetLong(&rangeStartPktNum, 0x7fffffff, 0xffffffff);

		metaStatus = McPlayUtlAddCaComponent(
								playContextHandle,
								playVerContextHandle,
								CAMETA_READ,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/*	AddStreamComponent - for video pid	*/
		metaStatus = McUtlPlayAddStreamComponent(
										xconPlay,
										playVerContextHandle,
										ecmPid,
										videoPid,
										transportType,
										systemType,
										encodingType,
										definitionType,
										XVIDEO_T,
										retValXmwGetFromTag,
										retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/*	AddStreamComponent - for audio pid	*/
		metaStatus = McUtlPlayAddStreamComponent(
										xconPlay,
										playVerContextHandle,
										ecmPid,
										audioPid,
										transportType,
										systemType,
										encodingType,
										definitionType,
										XAUDIO_T,
										retValXmwGetFromTag,
										retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/*	
		Sleep is needed for the prints in the 
		log to be printed in the correct order:
		otherwise, playAddStreamComponent can 
		appear AFTER MetaStopPlaybak 
	*/
	Sleep(100);

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to 0, 
			no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										playVerContextHandle,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* RecScr KPs:
	0                    1                  2                  3                 4
	|--|---------------|--|---------------|--|---------------|--|---------------|--|---------------
		0  0            15af  171b          43e5  4551         721b  7387         a051  a1bd  
	*/

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
			in order to know for which one of the KP
			that have pecm in state TEST_PECM_PREPARING,
			CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[0].bPreparePecm = XFALSE;
		pPlaybackKP[0].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0);
		XI64SetLong(&rangeEndPktNum, 0, 0x171a);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x100, 
			no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x100);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x100);
		metaStatus = McPlayUtlSetPlaybackPktNum(
									xconPlay,
									playContextHandle,
									playVerContextHandle,
									hopPacket,
									stopLimitPkt,
									&playbackCurrPktNum,
									direction,
									XTRUE,
									NULL,
									0,
									ecmPid,
									rangeStartPktNum,
									rangeEndPktNum,
									NULL,
									XFALSE,
									XFALSE,
									XFALSE,
									XFALSE,
									0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
			in order to know for which one of the KP
			that are with pecms in state TEST_PECM_PREPARING,
			CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[1].bPreparePecm = XFALSE;
		pPlaybackKP[1].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0);
		XI64SetLong(&rangeEndPktNum, 0, 0x43e4);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x600, 
			no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x3000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										playVerContextHandle,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
			in order to know for which one of the KP
			that are with pecms in state TEST_PECM_PREPARING,
			CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XTRUE;
		pPlaybackKP[0].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[0].bPreparePecm = XFALSE;
		pPlaybackKP[0].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x171b);
		XI64SetLong(&rangeEndPktNum, 0, 0x721a);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x600, 
			no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/

		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x6000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
							xconPlay,
							playContextHandle,
							playVerContextHandle,
							hopPacket,
							stopLimitPkt,
							&playbackCurrPktNum,
							direction,
							XTRUE,
							NULL,
							0,
							ecmPid,
							rangeStartPktNum,
							rangeEndPktNum,
							NULL,
							XFALSE,
							XFALSE,
							XFALSE,
							XFALSE,
							0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
			in order to know for which one of the KP
			that are with pecms in state TEST_PECM_PREPARING,
			CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[3].bPreparePecm = XFALSE;
		pPlaybackKP[3].bApplyPecm = XTRUE;
		pPlaybackKP[1].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[1].bPreparePecm = XFALSE;
		pPlaybackKP[1].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x4551);
		XI64SetLong(&rangeEndPktNum, 0, 0xa050);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x300, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x9000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
									xconPlay,
									playContextHandle,
									playVerContextHandle,
									hopPacket,
									stopLimitPkt,
									&playbackCurrPktNum,
									direction,
									XTRUE,
									NULL,
									0,
									ecmPid,
									rangeStartPktNum,
									rangeEndPktNum,
									NULL,
									XFALSE,
									XFALSE,
									XFALSE,
									XFALSE,
									0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}


	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[4].bPreparePecm = XFALSE;
		pPlaybackKP[4].bApplyPecm = XTRUE;
		pPlaybackKP[2].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x7387);
		XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* RecScr KPs:
	0                    1                  2                  3                 4
	|--|---------------|--|---------------|--|---------------|--|---------------|--|---------------
		0  0            15af  171b          43e5  4551         721b  7387         a051  a1bd  
	*/

	/*	Simulating playing in reverse, when calling requestPlayRange.
		There is no verification of range	*/
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, -1000);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McQSetPassiveCallQueueToReadFrom(
									FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
									XMD_VER_TASK_TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/*	All requested range is in one KP	*/
		XI64SetLong(&rangeStart, 0, 0x7000);
		XI64SetLong(&rangeLength, 0, 0x1000);

		pPlaybackKP[4].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[4].bPreparePecm = XFALSE;
		pPlaybackKP[4].bApplyPecm = XFALSE;
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0x4551);
		XI64SetLong(&rangeEndPktNum, 0, 0xa050);

		metaStatus =  McPlayUtlRequestPlaybackRange(
								playContextHandle,
								playVerContextHandle,
								rangeStart,
								rangeLength,								
								pPlaybackKP,
								numOfKP,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								XTRUE,
								XFALSE);
		
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, -6000);
		
		metaStatus = McQSetPassiveCallQueueToReadFrom(
			FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
			XMD_VER_TASK_TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/*	All requested range is between two KPs	*/
		XI64SetLong(&rangeStart, 0, 0x4200);
		XI64SetLong(&rangeLength, 0, 0x1000);

		pPlaybackKP[3].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[3].bPreparePecm = XFALSE;
		pPlaybackKP[3].bApplyPecm = XFALSE;
		pPlaybackKP[1].bPreparePecm = XFALSE;
		pPlaybackKP[1].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0x171b);
		XI64SetLong(&rangeEndPktNum, 0, 0x721a);

		metaStatus =  McPlayUtlRequestPlaybackRange(
								playContextHandle,
								playVerContextHandle,
								rangeStart,
								rangeLength,								
								pPlaybackKP,
								numOfKP,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								XTRUE,
								XFALSE);

		metaStatus = McQSetPassiveCallQueueToReadFrom(
							FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
							XMD_VER_TASK_TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/*	All requested range is in one KP	*/
		XI64SetLong(&rangeStart, 0, 0x2000);
		XI64SetLong(&rangeLength, 0, 0x1000);

		pPlaybackKP[2].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XFALSE;
		pPlaybackKP[0].bPreparePecm = XFALSE;
		pPlaybackKP[0].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0);
		XI64SetLong(&rangeEndPktNum, 0, 0x43e4);

		metaStatus =  McPlayUtlRequestPlaybackRange(
										playContextHandle,
										playVerContextHandle,
										rangeStart,
										rangeLength,
										pPlaybackKP,
										numOfKP,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										XTRUE,
										XFALSE);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveStreamComponent(
										playVerContextHandle, 
										audioPid,
										ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveStreamComponent(
								playVerContextHandle, 
								videoPid,
								ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveCaComponent(playVerContextHandle, ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	/*	
		Sleep is needed so that MetaStopPlayback will not get called BEFORE all the 
		messages were handled in meta_ver!!

		Sleep is needed for the prints in the 
		log to be printed in the correct order:
		otherwise, playRemStreamComponent / 
		playRemCaComponent, can appear AFTER MetaStopPlaybak 
	*/
	Sleep(10);

	if (bPlaybackStarted == XTRUE)	
	{
		metaStatus = MetaStopPlayback(playContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}

/*===========================================================================*/
META_STATUS McPlay_P6000_R5000_ScrRec_x1000_Rew(	
									XCONNECTION				xconPlay,
									char					*pDirectorySpec,
									XUSHORT					videoPid,
									XUSHORT					audioPid,
									XUSHORT					ecmPid,
									TEST_VAR				*pVars,
									PLAYBACK_KEY_PERIOD		*pPlaybackKP,
									int						numOfKP,
									XSTREAM_TRANSPORT_TYPE	transportType,
									XSTREAM_SYSTEM_TYPE		systemType,
									XSTREAM_ENCODING_TYPE	encodingType,
									XSTREAM_DEFINITION_TYPE	definitionType,
									XSTATUS					retValXmwGetFromTag,
									XSTATUS					retValXmwGetStreamComp)
{
	META_STATUS						metaStatus;
	int								caStatus;
	META_CONTEXT					playContextHandle;
	XULONG							playVerContextHandle;
	META_TIME						playbackCurrTime;
	META_PACKET_NUM					playbackCurrPktNum;
	META_PACKET_NUM					rangeStartPktNum;
	META_PACKET_NUM					rangeEndPktNum;
	int								timeOrigin;
	META_TIME						timeOffset;
	int								retValGiveFixedData;
	int								playbackSpeed;
	META_PACKET_NUM					hopPacket;
	int								direction;
	META_PACKET_NUM					stopLimitPkt;
	const CAMETA_REQUEST_PARAMS		*pRequestParams;
	int								i;
	XBOOL							bPlaybackStarted;
	META_PACKET_NUM					rangeStart;
	META_PACKET_NUM					rangeLength;

	
	/*	Last event before stop: time = 0x0_00009e98, pkt = 0x0_0000ce2d	*/

	XI64SetLong(&rangeStartPktNum, 0, 0);
	XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
	timeOrigin = META_ORIGIN_BEGINNING;
	XI64SetLong(&timeOffset, 0, 0);
	retValGiveFixedData = CAMETA_OK;
	playbackSpeed = 1000;
	XI64SetLong(&hopPacket, 0, 0);
	direction = 1;
	XI64SetLong(&stopLimitPkt, 0, 0);
	pRequestParams = NULL;
	bPlaybackStarted = XFALSE;

	metaStatus = MetaStartPlayback((META_FILE_DIR) pDirectorySpec,
		xconPlay,
		&playContextHandle);
	CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

	/* SetPlaybackTime */
	if (metaStatus == META_SUCCESS)
	{
		bPlaybackStarted = XTRUE;
		metaStatus = McQSetPassiveCallQueueToReadFrom(
			FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
			TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McPlayUtlSetPlaybackTime(
			xconPlay,
			pVars,
			rangeStartPktNum,
			rangeEndPktNum,
			timeOrigin,
			timeOffset,
			retValGiveFixedData,
			playContextHandle,
			&playbackCurrTime,
			&playbackCurrPktNum);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* ReportSpeed */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, playbackSpeed);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
	if (metaStatus == META_SUCCESS)
	{
		caStatus = CAMETA_ReqCaComponentHandle(xconPlay,
			CAMETA_READ,
			ecmPid,
			&playVerContextHandle);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		caStatus = CAMETA_ControlFunction(playVerContextHandle,
			CAMETA_CP_RESEND_OFF,
			pRequestParams);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/* MAX_PECM_PREPARE = 5 - maybe move this define to meta_stb.h to be able to use it here as well? */
		for(i=0; (i<numOfKP) && (i<5); i++)
		{
			pPlaybackKP[i].retValPrepareCw = CAMETA_IN_PROGRESS;
		}

		metaStatus = McQSetPassiveCallQueueToReadFrom(
			FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
			XMD_VER_TASK_TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		/*	Range is closed as a result of calling CAMETA_AddCaComponent	*/
		XI64SetLong(&rangeStartPktNum, 0x7fffffff, 0xffffffff);

		metaStatus = McPlayUtlAddCaComponent(
			playContextHandle,
			playVerContextHandle,
			CAMETA_READ,
			ecmPid,
			rangeStartPktNum,
			rangeEndPktNum,
			pPlaybackKP,
			numOfKP,
			XTRUE,
			XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/*	AddStreamComponent - for video pid	*/
		metaStatus = McUtlPlayAddStreamComponent(
			xconPlay,
			playVerContextHandle,
			ecmPid,
			videoPid,
			transportType,
			systemType,
			encodingType,
			definitionType,
			XVIDEO_T,
			retValXmwGetFromTag,
			retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)
	{
		/*	AddStreamComponent - for audio pid	*/
		metaStatus = McUtlPlayAddStreamComponent(
			xconPlay,
			playVerContextHandle,
			ecmPid,
			audioPid,
			transportType,
			systemType,
			encodingType,
			definitionType,
			XAUDIO_T,
			retValXmwGetFromTag,
			retValXmwGetStreamComp);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/*	
	Sleep is needed for the prints in the 
	log to be printed in the correct order:
	otherwise, playAddStreamComponent can 
	appear AFTER MetaStopPlaybak 
	*/
	Sleep(100);

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to 0, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		metaStatus = McPlayUtlSetPlaybackPktNum(
												xconPlay,
												playContextHandle,
												playVerContextHandle,
												hopPacket,
												stopLimitPkt,
												&playbackCurrPktNum,
												direction,
												XTRUE,
												NULL,
												0,
												ecmPid,
												rangeStartPktNum,
												rangeEndPktNum,
												NULL,
												XFALSE,
												XFALSE,
												XFALSE,
												XFALSE,
												0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* RecScr KPs:
	0                    1                  2                  3                 4
	|--|---------------|--|---------------|--|---------------|--|---------------|--|---------------
	0  0            15af  171b          43e5  4551         721b  7387         a051  a1bd  
	*/

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that have pecm in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[0].bPreparePecm = XFALSE;
		pPlaybackKP[0].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0);
		XI64SetLong(&rangeEndPktNum, 0, 0x171a);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x100, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x100);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x100);
		metaStatus = McPlayUtlSetPlaybackPktNum(
											xconPlay,
											playContextHandle,
											playVerContextHandle,
											hopPacket,
											stopLimitPkt,
											&playbackCurrPktNum,
											direction,
											XTRUE,
											NULL,
											0,
											ecmPid,
											rangeStartPktNum,
											rangeEndPktNum,
											NULL,
											XFALSE,
											XFALSE,
											XFALSE,
											XFALSE,
											0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[1].bPreparePecm = XFALSE;
		pPlaybackKP[1].bApplyPecm = XTRUE;
		XI64SetLong(&rangeStartPktNum, 0, 0);
		XI64SetLong(&rangeEndPktNum, 0, 0x43e4);

		metaStatus = McUtlPlayCpProcessed(
											playContextHandle,
											playVerContextHandle,
											ecmPid,
											rangeStartPktNum,
											rangeEndPktNum,
											pPlaybackKP,
											numOfKP,
											XTRUE,
											XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x600, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x3000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
												xconPlay,
												playContextHandle,
												playVerContextHandle,
												hopPacket,
												stopLimitPkt,
												&playbackCurrPktNum,
												direction,
												XTRUE,
												NULL,
												0,
												ecmPid,
												rangeStartPktNum,
												rangeEndPktNum,
												NULL,
												XFALSE,
												XFALSE,
												XFALSE,
												XFALSE,
												0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XTRUE;
		pPlaybackKP[0].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[0].bPreparePecm = XFALSE;
		pPlaybackKP[0].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x171b);
		XI64SetLong(&rangeEndPktNum, 0, 0x721a);

		metaStatus = McUtlPlayCpProcessed(
										playContextHandle,
										playVerContextHandle,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										pPlaybackKP,
										numOfKP,
										XTRUE,
										XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x600, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/

		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x6000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
												xconPlay,
												playContextHandle,
												playVerContextHandle,
												hopPacket,
												stopLimitPkt,
												&playbackCurrPktNum,
												direction,
												XTRUE,
												NULL,
												0,
												ecmPid,
												rangeStartPktNum,
												rangeEndPktNum,
												NULL,
												XFALSE,
												XFALSE,
												XFALSE,
												XFALSE,
												0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[3].bPreparePecm = XFALSE;
		pPlaybackKP[3].bApplyPecm = XTRUE;
		pPlaybackKP[1].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[1].bPreparePecm = XFALSE;
		pPlaybackKP[1].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x4551);
		XI64SetLong(&rangeEndPktNum, 0, 0xa050);

		metaStatus = McUtlPlayCpProcessed(
										playContextHandle,
										playVerContextHandle,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										pPlaybackKP,
										numOfKP,
										XTRUE,
										XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x300, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0x9000);
		metaStatus = McPlayUtlSetPlaybackPktNum(
										xconPlay,
										playContextHandle,
										playVerContextHandle,
										hopPacket,
										stopLimitPkt,
										&playbackCurrPktNum,
										direction,
										XTRUE,
										NULL,
										0,
										ecmPid,
										rangeStartPktNum,
										rangeEndPktNum,
										NULL,
										XFALSE,
										XFALSE,
										XFALSE,
										XFALSE,
										0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}


	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[4].bPreparePecm = XFALSE;
		pPlaybackKP[4].bApplyPecm = XTRUE;
		pPlaybackKP[2].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x7387);
		XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	SetPktNum to jumps of 0x300, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x600);
		direction = 1;
		XI64SetLong(&stopLimitPkt, 0, 0xa900);
		metaStatus = McPlayUtlSetPlaybackPktNum(
								xconPlay,
								playContextHandle,
								playVerContextHandle,
								hopPacket,
								stopLimitPkt,
								&playbackCurrPktNum,
								direction,
								XTRUE,
								NULL,
								0,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								NULL,
								XFALSE,
								XFALSE,
								XFALSE,
								XFALSE,
								0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, 0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	/* RecScr KPs:
	0                    1                  2                  3                 4
	|--|---------------|--|---------------|--|---------------|--|---------------|--|---------------
	0  0            15af  171b          43e5  4551         721b  7387         a051  a1bd  
	*/

	/*	Simulating playing in reverse, when calling requestPlayRange.
	There is no verification of range	*/


	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaReportPlaybackSpeed(playContextHandle, -1000);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		metaStatus = McQSetPassiveCallQueueToReadFrom(
								FN_PLAY_RANGE_NOTIFY_QUEUE_TO_READ_FROM,
								XMD_VER_TASK_TEST_QUEUE);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		Sleep(1000);

		/*	SetPktNum to jumps of 0x300, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
		XI64SetLong(&hopPacket, 0, 0x300);
		direction = 0;
		XI64SetLong(&stopLimitPkt, 0, 0x7200);
		XI64SetLong(&rangeStartPktNum, 0x7fffffff, 0xffffffff);
		XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
		metaStatus = McPlayUtlSetPlaybackPktNum(
									xconPlay,
									playContextHandle,
									playVerContextHandle,
									hopPacket,
									stopLimitPkt,
									&playbackCurrPktNum,
									direction,
									XTRUE,
									NULL,
									0,
									ecmPid,
									rangeStartPktNum,
									rangeEndPktNum,
									NULL,
									XTRUE,
									XFALSE,
									XFALSE,
									XFALSE,
									0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
		pPlaybackKP[2].bPreparePecm = XFALSE;
		pPlaybackKP[2].bApplyPecm = XTRUE;
		pPlaybackKP[4].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[4].bPreparePecm = XFALSE;
		pPlaybackKP[4].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x4551);
		XI64SetLong(&rangeEndPktNum, 0, 0xa050);
		//XI64SetLong(&rangeStartPktNum, 0x7fffffff, 0xffffffff);
		//XI64SetLong(&rangeEndPktNum, 0x7fffffff, 0xffffffff);
		

		metaStatus = McUtlPlayCpProcessed(
								playContextHandle,
								playVerContextHandle,
								ecmPid,
								rangeStartPktNum,
								rangeEndPktNum,
								pPlaybackKP,
								numOfKP,
								XTRUE,
								XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

/*
	if (metaStatus == META_SUCCESS)
	{

		/*	SetPktNum to jumps of 0x300, 
		no fnRange, no Prepare/Apply pecm, no fixedDataNotify or PmtNotify	*/
/*		XI64SetLong(&hopPacket, 0, 0x300);
		direction = 0;
		XI64SetLong(&stopLimitPkt, 0, 0x4500);
		metaStatus = McPlayUtlSetPlaybackPktNum(
											xconPlay,
											playContextHandle,
											playVerContextHandle,
											hopPacket,
											stopLimitPkt,
											&playbackCurrPktNum,
											direction,
											XTRUE,
											NULL,
											0,
											ecmPid,
											rangeStartPktNum,
											rangeEndPktNum,
											NULL,
											XFALSE,
											XFALSE,
											XFALSE,
											XFALSE,
											0);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		/*	bPreparePecm is marked as XFALSE
		in order to know for which one of the KP
		that are with pecms in state TEST_PECM_PREPARING,
		CAMETA_ControlPacketProcessed should be sent
		*/
/*		pPlaybackKP[1].bPreparePecm = XFALSE;
		pPlaybackKP[1].bApplyPecm = XTRUE;
		pPlaybackKP[3].pecmStatus = TEST_PECM_PREPARED;
		pPlaybackKP[3].bPreparePecm = XFALSE;
		pPlaybackKP[3].bApplyPecm = XFALSE;
		XI64SetLong(&rangeStartPktNum, 0, 0x171b);
		XI64SetLong(&rangeEndPktNum, 0, 0x721a);

		metaStatus = McUtlPlayCpProcessed(
			playContextHandle,
			playVerContextHandle,
			ecmPid,
			rangeStartPktNum,
			rangeEndPktNum,
			pPlaybackKP,
			numOfKP,
			XTRUE,
			XFALSE);	
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}
*/
	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveStreamComponent(
			playVerContextHandle, 
			audioPid,
			ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveStreamComponent(
			playVerContextHandle, 
			videoPid,
			ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(caStatus == CAMETA_OK)
		)	
	{
		caStatus = CAMETA_RemoveCaComponent(playVerContextHandle, ecmPid);
		CU_ASSERT_EQUAL(caStatus,CAMETA_OK);
	}

	/*	
	Sleep is needed so that MetaStopPlayback will not get called BEFORE all the 
	messages were handled in meta_ver!!

	Sleep is needed for the prints in the 
	log to be printed in the correct order:
	otherwise, playRemStreamComponent / 
	playRemCaComponent, can appear AFTER MetaStopPlaybak 
	*/
	Sleep(10);

	if (bPlaybackStarted == XTRUE)	
	{
		metaStatus = MetaStopPlayback(playContextHandle);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	return (metaStatus);
}
