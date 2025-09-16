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
#define FILE_NAME			"RecordPlayClearUPCAudioOnly.c"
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
#include "metaCunit_playbacks.h"
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

int RecordPlayClearUPCAudioOnly(void)
{
	META_STATUS				metaStatus;
	XTVFSSTATUS				xtvfsStatus;
	XCONNECTION				xconRecord;
	XCONNECTION				xconPlay;
	char					directorySpec[100];
	char					inputDbName[100];
	META_PACKET_NUM			packetNum;
	XI64					zero64;
	XTIME					currentTime;
	XSTREAM_TRANSPORT_TYPE	transportType;
	XSTREAM_SYSTEM_TYPE		systemType;
	XSTREAM_ENCODING_TYPE	encodingType;
	XSTREAM_DEFINITION_TYPE	definitionType;
	XUSHORT                 videoPid;
	XUSHORT					audioPid;
	MW_XSTREAM_TYPE			streamType;
	TRIGGER_EXECUTOR		triggerExecuter;
	XUSHORT					eventHighWatermark;
	XUSHORT					timeHighWatermark;
	F_RASP_EV_MASK			pidIndependentEvents;
	F_RASP_EV_MASK			eventMask;
	F_RASP_EV_MASK			payloadMask;
	NDS_BYTE				aFixedData[512];
	int						fixedDataLength;
	NDS_BYTE				aPmtData[20];
	int						pmtDataLength;
	TEST_VAR				aVars[NUM_OF_TEST_VARS];
	XSTATUS					retValRaspReset;
	XSTATUS					retValRaspEventNotifyFunc;
	XSTATUS					retValRaspOverflowFunc;
	XSTATUS					retValRaspCofigure;
	XSTATUS					retValRaspStart;
	XSTATUS					retValRaspSetEventMask;
	XSTATUS					retValRaspGetTimerAndPkt;
	XSTATUS					retValXmwGetCurrent;
	XSTATUS					retValXmwGetFromTag;
	XSTATUS					retValXmwGetStreamComp;
	int						retValGetFixedData;
	unsigned int			numOftestsFailed;
	int						i;
	META_TIME				timeOffset;
	CONVERT_PTS_TEST		aConvertPtsTest[MAX_CONVERT_TESTS];

	metaStatus = META_SUCCESS;

	numOftestsFailed = CU_get_number_of_tests_failed();
	if(numOftestsFailed != 0)
	{
		CU_FAIL("RecordPlayClearUPCAudioOnly - previous test has failed, aborting cunit!");
		metaStatus = META_FAILURE;
	}
	else
	{
		/*	Initialize all parameters for record */
		xconRecord = 1;
		strcpy(directorySpec, "RecUpcA");
		XI64SetLong(&packetNum, 0, 0);
		XI64SetLong(&zero64, 0, 0);
		currentTime.time = 1000;
		currentTime.milli = 0;
		transportType = XSTREAM_TRANSPORT_TYPE_MPEG2;
		systemType = XSTREAM_SYSTEM_TYPE_UNDEF;
		encodingType = XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3;
		definitionType = XSTREAM_DEFINITION_TYPE_UNDEF;

		strcpy(inputDbName, "a:\\MP2503Db");
		/*	Determine by the DB we read from. Currently it is 0x503	*/
		videoPid = 0xFFFF;
		audioPid = 0x503;

		streamType = XVIDEO_T;
		triggerExecuter = F_TRIGGER_BY_EVENT;
		eventHighWatermark = 0;
		timeHighWatermark = 0;
		pidIndependentEvents = 0x01000000;	/* COMMON_FIRST_RECORDED_PACKET */
		
		/*	since it is a clear recording eventMask is zero. It will be updated in McRecUtlStartRecord*/
		eventMask = 0;

		payloadMask = 0;
		strcpy(aFixedData,"FixedData");
		fixedDataLength = strlen(aFixedData)+1;
		strcpy(aPmtData,"PmtData");
		pmtDataLength = strlen(aPmtData)+1;
		/*	
			Even if not all vars are needed for this test,
			the array size still should be NUM_OF_TEST_VARS,
			since the index of a variable is the same as its type.
			Hence, the entire array should still be initialized
			and indices that are "unneeded" should have 
			varType = INVALID_TEST_VAR
		*/
		for(i=0; i<NUM_OF_TEST_VARS; i++)
		{	
			switch(i)
			{
				/*	The first entry is invalid, since array size is bigger
					in 1, then what actually needed - i.e.:
					NUM_OF_TEST_VARS includes also INVALID_TEST_VAR...
				*/
				case INVALID_TEST_VAR:
					aVars[i].varType		= INVALID_TEST_VAR;
					aVars[i].varDataLength	= 0;
					aVars[i].pVarData		= NULL;
					break;
				case PMT_VAR:
					aVars[i].varType		= PMT_VAR;
					aVars[i].varDataLength	= pmtDataLength;
					aVars[i].pVarData		= aPmtData;
					break;
				case FIXED_DATA_VAR:
					aVars[i].varType		= FIXED_DATA_VAR;
					aVars[i].varDataLength	= fixedDataLength;
					aVars[i].pVarData		= aFixedData;
					break;
			}
		}

		retValRaspReset = XSTATUS_OK;
		retValRaspEventNotifyFunc = XSTATUS_OK;
		retValRaspOverflowFunc = XSTATUS_OK;
		retValRaspCofigure = XSTATUS_OK;
		retValRaspStart = XSTATUS_OK;
		retValRaspSetEventMask = XSTATUS_OK;
		retValRaspGetTimerAndPkt = XSTATUS_OK;
		retValXmwGetCurrent = XSTATUS_OK;
		retValXmwGetFromTag = XSTATUS_OK;
		retValXmwGetStreamComp = XSTATUS_OK;
		retValGetFixedData = CAMETA_OK;

		/*	Initialize additional parameters for playback */
		xconPlay = 2;

		metaStatus = McRec_R3000_ClrRec_30Sec(xconRecord,
												directorySpec,
												inputDbName,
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
												aVars,
												retValRaspReset,
												retValRaspEventNotifyFunc,
												retValRaspOverflowFunc,
												retValRaspCofigure,
												retValRaspStart,
												retValRaspSetEventMask,
												retValRaspGetTimerAndPkt,
												retValXmwGetCurrent,
												retValXmwGetFromTag,
												retValXmwGetStreamComp,
												retValGetFixedData);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);

		if (metaStatus == META_SUCCESS)
		{
/*
Since this test is using the same DB every time (and DB doesn't change),
the file below will be the same every run.

Index file of RecUpc:
	Index #  Time   Time Diff  Offset       `PTS           Type       FrameLength
	(ms)     (ms)   (packet #) (value #)
	Hex      Hex      Dec      Hex

	1    0_00000000      0   0_00000000     0_0001241c   TIME   PTS      0
	2    0_000001ea    490   0_00000397     0_0001868c   TIME   PTS      0
	3    0_000003d4    490   0_000005f1     0_0002132c   TIME   PTS      0
	4    0_000005be    490   0_0000091e     0_00024b6c   TIME   PTS      0
	5    0_000007ee    560   0_00000c4f     0_0002e61c   TIME   PTS      0
	6    0_000009d8    490   0_0000105c     0_00031e5c   TIME   PTS      0
	7    0_00000bc2    490   0_00001330     0_000380cc   TIME   PTS      0
	8    0_00000dac    490   0_000015b1     0_00040d6c   TIME   PTS      0
	9    0_00000f96    490   0_000018e7     0_000445ac   TIME   PTS      0
	10   0_00001180    490   0_00001b94     0_0004a81c   TIME   PTS      0
	11   0_0000136a    490   0_00001e8e     0_000534bc   TIME   PTS      0
	12   0_0000159a    560   0_0000225e     0_00057b0c   TIME   PTS      0
	13   0_00001784    490   0_000024c3     0_000607ac   TIME   PTS      0
	14   0_0000196e    490   0_00002856     0_00063fec   TIME   PTS      0
	15   0_00001b58    490   0_00002ad8     0_0006a25c   TIME   PTS      0
	16   0_00001d42    490   0_00002dd7     0_00072efc   TIME   PTS      0
	17   0_00001f2c    490   0_0000317d     0_0007673c   TIME   PTS      0
	18   0_00002116    490   0_000033d3     0_0007c9ac   TIME   PTS      0
	19   0_00002346    560   0_000037ae     0_00083a2c   TIME   PTS      0
	20   0_00002530    490   0_00003a46     0_00089c9c   TIME   PTS      0
	21   0_0000271a    490   0_00003d9d     0_0009293c   TIME   PTS      0
	22   0_00002904    490   0_0000411a     0_0009617c   TIME   PTS      0
	23   0_00002aee    490   0_0000437e     0_0009c3ec   TIME   PTS      0
	24   0_00002cd8    490   0_000046a4     0_000a508c   TIME   PTS      0
	25   0_00002ec2    490   0_0000495e     0_000a88cc   TIME   PTS      0
	26   0_000030f2    560   0_00004cc1     0_000b237c   TIME   PTS      0
	27   0_000032dc    490   0_00005045     0_000b5bbc   TIME   PTS      0
	28   0_000034c6    490   0_0000529d     0_000bbe2c   TIME   PTS      0
	29   0_000036b0    490   0_000055ca     0_000c4acc   TIME   PTS      0
	30   0_0000389a    490   0_0000587a     0_000c830c   TIME   PTS      0
	31   0_00003a84    490   0_00005b9d     0_000ce57c   TIME   PTS      0
	32   0_00003c6e    490   0_00005e0e     0_000d721c   TIME   PTS      0
	33   0_00003e9e    560   0_000061b1     0_000db86c   TIME   PTS      0
	34   0_00004088    490   0_000064e8     0_000e450c   TIME   PTS      0
	35   0_00004272    490   0_00006788     0_000e7d4c   TIME   PTS      0
	36   0_0000445c    490   0_00006ad4     0_000edfbc   TIME   PTS      0
	37   0_00004646    490   0_00006d3e     0_000f6c5c   TIME   PTS      0
	38   0_00004830    490   0_000070d0     0_000fa49c   TIME   PTS      0
	39   0_00004a1a    490   0_00007409     0_0010070c   TIME   PTS      0
	40   0_00004c4a    560   0_00007708     0_0010778c   TIME   PTS      0
	41   0_00004e34    490   0_00007a41     0_0010d9fc   TIME   PTS      0
	42   0_0000501e    490   0_00007cc0     0_0011669c   TIME   PTS      0
	43   0_00005208    490   0_0000800e     0_00119edc   TIME   PTS      0
	44   0_000053f2    490   0_0000833d     0_0012014c   TIME   PTS      0
	45   0_000055dc    490   0_00008592     0_00128dec   TIME   PTS      0
	46   0_000057c6    490   0_000088fe     0_0012c62c   TIME   PTS      0
	47   0_000059f6    560   0_00008bcc     0_001360dc   TIME   PTS      0
	48   0_00005be0    490   0_00008f6a     0_0013991c   TIME   PTS      0
	49   0_00005dca    490   0_000092a4     0_0013fb8c   TIME   PTS      0
	50   0_00005fb4    490   0_00009505     0_0014882c   TIME   PTS      0
	51   0_0000619e    490   0_0000986b     0_0014c06c   TIME   PTS      0
	52   0_00006388    490   0_00009ad2     0_001522dc   TIME   PTS      0
	53   0_00006572    490   0_00009df7     0_0015af7c   TIME   PTS      0
	54   0_000067a2    560   0_0000a1ca     0_0015f5cc   TIME   PTS      0
	55   0_0000698c    490   0_0000a43c     0_0016826c   TIME   PTS      0
	56   0_00006b76    490   0_0000a7b8     0_0016baac   TIME   PTS      0
	57   0_00006d60    490   0_0000aa1a     0_00171d1c   TIME   PTS      0
	58   0_00006f4a    490   0_0000ad56     0_0017a9bc   TIME   PTS      0
	59   0_00007134    490   0_0000b0e1     0_0017e1fc   TIME   PTS      0
	60   0_0000731e    490   0_0000b31a     0_0018446c   TIME   PTS      0
	61   0_0000754e    560   0_0000b711     0_0018b4ec   TIME   PTS      0
	62   0_00007594     70   0_0000b75c     0_0018c2fc   TIME   PTS      0
*/
			XI64SetLong(&timeOffset, 0, 0);

			for(i=0; i < MAX_CONVERT_TESTS; i++)
			{
				MetaUtlSetInvalidUI64(&aConvertPtsTest[i].playbackCurrPktNum);
				aConvertPtsTest[i].origin = META_PLAYBACK_ORIGIN_INJECTION_POSITION;
				aConvertPtsTest[i].pTimeOffset = &timeOffset;
				aConvertPtsTest[i].pPacketOffset = NULL;
				aConvertPtsTest[i].isSearchForward = XFALSE;
			}

			i = 0;
			/*	Test i=0: Last injection is at packet zero and PTS is afterwards - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x50000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x0);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=1: Last injection is at 1st iframe and pts is of 1st iframe
			(at packet zero) - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x1241c);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x0);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x0);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x0);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x0);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x0);

			i++;
			/*	Test i=2: Requested pts is the 1st entry - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x1241c);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x300);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x0);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x0);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x0);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x0);

			i++;
			/*	Test i=3: Requested pts is before 1st entry pts - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x1241b);
			aConvertPtsTest[i].maxSearchTime = 0x8000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x2000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=4: Requested pts is an existing entry - Find an exact match	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0xa508c);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x5000);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x2cd8);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x2cd8);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x46a4);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x46a4);

			i++;
			/*	Test i=5: Requested pts is in between two entries - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0xca000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x5e00);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x389a);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x3a84);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x587a);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x5b9d);

			i++;
			/*	Test i=6: Requested pts is after the current injection point (MORE than
				3 iframes ahead) - convert should fail 	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0xedfbc);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x5e0e);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=7: Requested pts is after the current injection point (LESS than
				3 iframes ahead) - convert should succeed because the workaround we have in
				MetaIndexConvertPtsToTimeAndPacket for MSCQ702783
			*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0xe7d4b);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x61b1);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x4088);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x4272);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x64e8);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x6788);

			i++;
			/*	Test i=8: Requested pts is valid but maxSearchTime is not enough - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0xb237c);
			aConvertPtsTest[i].maxSearchTime = 0x500;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x64e8);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=9: Requested pts is zero - convert should fail	
				(since pts zero doesn't exist in this index file)	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x0);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x6788);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=10: Requested pts is INVALID value (==7fffffff_ffffffff) - convert should fail	*/
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].requestedPts);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x70d0);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=11: Requested pts is not a valid pts value (i.e more than 33 bits) - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0x234, 0x12345678);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x8000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=12: Requested pts is at EOF - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x18c2fc);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0xb75c);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x7594);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x7594);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0xb75c);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0xb75c);

			i++;
			/*	Test i=13: Requested pts is after EOF - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x18c2fd);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0xb75c);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			/*	More tests ideas:	*/
			/*	Test i=: Last injection is at packet zero and pts is of 1st iframe at packet zero - convert should succeed	*/
			/*	SHOULD ADD DISCONTINUITY TESTS!!!	*/

			/*
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x);
			aConvertPtsTest[i].bIsEqual = ;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x);
			*/			

			metaStatus = McPlay_P4000_R3000_ClrUpcRec_ConvertPts(
												xconPlay,
												directorySpec,
												aVars,
												aConvertPtsTest);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpcA\\meta_man.xmd","C:\\tests\\cunit\\RecUpcAudio\\meta_man.xmd");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpcA\\meta_man.xmi","C:\\tests\\cunit\\RecUpcAudio\\meta_man.xmi");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpcA\\meta_man.xma","C:\\tests\\cunit\\RecUpcAudio\\meta_man.xma");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpcA\\meta_man.xmv","C:\\tests\\cunit\\RecUpcAudio\\meta_man.xmv");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		return(1);
	}
	else
	{
		return(0);
	}
}