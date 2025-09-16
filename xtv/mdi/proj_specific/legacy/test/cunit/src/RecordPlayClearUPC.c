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
#define FILE_NAME			"RecordPlayClearUPC.c"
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

int RecordPlayClearUPC(void)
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
		CU_FAIL("RecordPlayClearUPC - previous test has failed, aborting cunit!");
		metaStatus = META_FAILURE;
	}
	else
	{
		/*	Initialize all parameters for record */
		xconRecord = 1;
		strcpy(directorySpec, "RecUpc");
		XI64SetLong(&packetNum, 0, 0);
		XI64SetLong(&zero64, 0, 0);
		currentTime.time = 1000;
		currentTime.milli = 0;
		transportType = XSTREAM_TRANSPORT_TYPE_MPEG2;
		systemType = XSTREAM_SYSTEM_TYPE_UNDEF;
		encodingType = XSTREAM_ENCODING_TYPE_VIDEO_H262;
		definitionType = XSTREAM_DEFINITION_TYPE_UNDEF;

		strcpy(inputDbName, "a:\\MP2503Db");
		/*	Determine by the DB we read from. Currently it is 0x503	*/
		videoPid = 0x503;
		audioPid = 0x504;

		streamType = XVIDEO_T;
		triggerExecuter = F_TRIGGER_BY_EVENT;
		eventHighWatermark = 0;
		timeHighWatermark = 0;
		pidIndependentEvents = 0x01000000;	/*	COMMON_FIRST_RECORDED_PACKET */
		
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

Index file of RecUpcAudio:
	Index #  Time   Time Diff  Offset       `PTS                Type              FrameLength
	(ms)     (ms)   (packet #) (value #)
	Hex      Hex      Dec      Hex
	1    0_00000000      0   0_00000000   7fffffff_ffffffff		TIME                 0
	2    0_0000015e      0   0_0000021f     0_0001949c		IFRAME   APOINT   PTS    332
	3    0_000004a6    840   0_00000737     0_00023d5c		IFRAME   APOINT   PTS    331
	4    0_000007ee    840   0_00000c4f     0_0002e61c		IFRAME   APOINT   PTS    331
	5    0_00000b36    840   0_000011dd     0_00038edc		IFRAME   APOINT   PTS    263
	6    0_00000e7e    840   0_000016e7     0_0004379c		IFRAME   APOINT   PTS    278
	7    0_000011c6    840   0_00001bd9     0_0004e05c		IFRAME   APOINT   PTS    301
	8    0_0000150e    840   0_000020da     0_0005891c		IFRAME   APOINT   PTS    320
	9    0_00001856    840   0_000025e8     0_000631dc		IFRAME   APOINT   PTS    317
	10   0_00001b9e    840   0_00002b27     0_0006da9c		IFRAME   APOINT   PTS    288
	11   0_00001ee6    840   0_00003044     0_0007835c		IFRAME   APOINT   PTS    313
	12   0_0000222e    840   0_00003545     0_00082c1c		IFRAME   APOINT   PTS    338
	13   0_00002576    840   0_00003a91     0_0008d4dc		IFRAME   APOINT   PTS    341
	14   0_000028be    840   0_00003fce     0_00097d9c		IFRAME   APOINT   PTS    332
	15   0_00002c06    840   0_000044db     0_000a265c		IFRAME   APOINT   PTS    336
	16   0_00002f4e    840   0_000049e3     0_000acf1c		IFRAME   APOINT   PTS    337
	17   0_00003296    840   0_00004eef     0_000b77dc		IFRAME   APOINT   PTS    342
	18   0_000035de    840   0_000053f8     0_000c209c		IFRAME   APOINT   PTS    336
	19   0_00003926    840   0_00005903     0_000cc95c		IFRAME   APOINT   PTS    339
	20   0_00003c6e    840   0_00005e0e     0_000d721c		IFRAME   APOINT   PTS    338
	21   0_00003fb6    840   0_00006314     0_000e1adc		IFRAME   APOINT   PTS    341
	22   0_000042fe    840   0_0000681a     0_000ec39c		IFRAME   APOINT   PTS    354
	23   0_00004646    840   0_00006d3e     0_000f6c5c		IFRAME   APOINT   PTS    359
	24   0_0000498e    840   0_0000726d     0_0010151c		IFRAME   APOINT   PTS    342
	25   0_00004cd6    840   0_000077a0     0_0010bddc		IFRAME   APOINT   PTS    327
	26   0_0000501e    840   0_00007cc0     0_0011669c		IFRAME   APOINT   PTS    315
	27   0_00005366    840   0_000081b9     0_00120f5c		IFRAME   APOINT   PTS    328
	28   0_000056ae    840   0_000086b5     0_0012b81c		IFRAME   APOINT   PTS    338
	29   0_000059f6    840   0_00008bcc     0_001360dc		IFRAME   APOINT   PTS    353
	30   0_00005d3e    840   0_00009112     0_0014099c		IFRAME   APOINT   PTS    333
	31   0_00006086    840   0_00009623     0_0014b25c		IFRAME   APOINT   PTS    326
	32   0_000063ce    840   0_00009b21     0_00155b1c		IFRAME   APOINT   PTS    334
	33   0_00006716    840   0_0000a02a     0_001603dc		IFRAME   APOINT   PTS    347
	34   0_00006a5e    840   0_0000a53c     0_0016ac9c		IFRAME   APOINT   PTS    362
	35   0_00006da6    840   0_0000aa61     0_0017555c		IFRAME   APOINT   PTS    364
	36   0_000070ee    840   0_0000af65     0_0017fe1c		IFRAME   APOINT   PTS    380
	37   0_00007436    840   0_0000b479     0_0018a6dc		IFRAME   APOINT   PTS    398
	38   0_00007594  30100   0_0000b75c     0_0018d10c			TIME   PTS			 0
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
			/*	Test i=1: Requested pts is the 1st entry - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x1949c);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x300);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x15e);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x15e);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x21f);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x21f);

			i++;
			/*	Test i=2: Last injection is at 1st iframe and pts is of 1st iframe
				(not at packet zero) - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x1949c);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x21f);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x15e);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x15e);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x21f);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x21f);
			
			i++;
			/*	Test i=3: Requested pts is before 1st entry pts - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x1949b);
			aConvertPtsTest[i].maxSearchTime = 0x8000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x2000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=4: Requested pts is an existing entry - Find an exact match	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x631dc);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x2600);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x1856);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x1856);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x25e8);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x25e8);

			i++;
			/*	Test i=5: Requested pts is in between two entries - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x70000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x3000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x1b9e);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x1ee6);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x2b27);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x3044);

			i++;
			/*	Test i=6: Requested pts is after the current injection point (MORE than
				3 iframes ahead) - convert should fail 	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0xb0000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x3500);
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
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0xb5000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x4000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x2f4e);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x3296);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x49e3);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x4eef);

			i++;
			/*	Test i=8: Requested pts is valid but maxSearchTime is not enough - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0xb8000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x7000);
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
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x7500);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=10: Requested pts is INVALID value (==7fffffff_ffffffff) - convert should fail	*/
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].requestedPts);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x75000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=11: Requested pts is not a valid pts value (i.e more than 33 bits) - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0x234, 0x75000000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x75000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=12: Requested pts is after the last iframe and before the last time base entry - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x18b000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0xb500);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x7436);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x7594);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0xb479);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0xb75c);

			i++;
			/*	Test i=13: Requested pts is at EOF - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x18d10c);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0xb75c);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x7594);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x7594);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0xb75c);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0xb75c);

			i++;
			/*	Test i=14: Requested pts is after EOF - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x18d10d);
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
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpc\\meta_man.xmd","C:\\tests\\cunit\\RecUpc\\meta_man.xmd");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpc\\meta_man.xmi","C:\\tests\\cunit\\RecUpc\\meta_man.xmi");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpc\\meta_man.xma","C:\\tests\\cunit\\RecUpc\\meta_man.xma");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpc\\meta_man.xmv","C:\\tests\\cunit\\RecUpc\\meta_man.xmv");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		return(1);
	}
	else
	{
		return(0);
	}
}