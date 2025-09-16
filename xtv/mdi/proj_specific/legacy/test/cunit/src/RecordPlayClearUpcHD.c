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
#define FILE_NAME			"RecordPlayClearUpcHD.c"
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

int RecordPlayClearUpcHD(void)
{
	META_STATUS				metaStatus;
	unsigned int			numOftestsFailed;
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
	int						i;
	META_TIME				timeOffset;
	CONVERT_PTS_TEST		aConvertPtsTest[MAX_CONVERT_TESTS];

	metaStatus = META_SUCCESS;

	numOftestsFailed = CU_get_number_of_tests_failed();
	if(numOftestsFailed != 0)
	{
		CU_FAIL("RecordPlayClearUpcHD - previous test has failed, aborting cunit!");
		metaStatus = META_FAILURE;
	}
	else
	{
		/*	Initialize all parameters for record */
		xconRecord = 1;
		strcpy(directorySpec, "RecUpcHD");
		XI64SetLong(&packetNum, 0, 0);
		XI64SetLong(&zero64, 0, 0);
		currentTime.time = 1000;
		currentTime.milli = 0;
		transportType = XSTREAM_TRANSPORT_TYPE_MPEG2;
		systemType = XSTREAM_SYSTEM_TYPE_UNDEF;
		encodingType = XSTREAM_ENCODING_TYPE_VIDEO_H264;
		definitionType = XSTREAM_DEFINITION_TYPE_UNDEF;

		strcpy(inputDbName, "a:\\MP4501Db");
		/*	Pid 0x501 - HD recording Stream1 FOSH	

		Service Name	Encoding Type	Video Type	Bit Rate	Video PID	  Audio PID			PCR PID		GOP		PES every	Picture structure
			S501			AVC				HD		 10 Mbps	 0x501	   0x701,0x711,0x721	 0x901	  IBP, 12	  Frame	     Frame, Interlaced
		*/
		videoPid = 0x501;
		audioPid = 0x701;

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

Index file of RecUpcHd:
	Index #  Time   Time Diff   Offset        PTS               Type            FrameLength
	(ms)     (ms)   (packet #)  (value #)
	Hex      Hex      Hex        Hex
	1    0_00000000      0   0_00000000     0_4ed32ca2   IFRAME   APOINT   PTS    509
	2    0_00000348    840   0_00000c4e     0_4ed3d562   IFRAME   APOINT   PTS    522
	3    0_00000690    840   0_000018b2     0_4ed47e22   IFRAME   APOINT   PTS    502
	4    0_000009d8    840   0_00002513     0_4ed526e2   IFRAME   APOINT   PTS    509
	5    0_00000d20    840   0_0000314b     0_4ed5cfa2   IFRAME   APOINT   PTS    504
	6    0_00001068    840   0_00003d88     0_4ed67862   IFRAME   APOINT   PTS    525
	7    0_000013b0    840   0_000049ec     0_4ed72122   IFRAME   APOINT   PTS    531
	8    0_000016f8    840   0_00005634     0_4ed7c9e2   IFRAME   APOINT   PTS    532
	9    0_00001a40    840   0_0000627e     0_4ed872a2   IFRAME   APOINT   PTS    535
	10   0_00001d88    840   0_00006ef8     0_4ed91b62   IFRAME   APOINT   PTS    522
	11   0_000020d0    840   0_00007b48     0_4ed9c422   IFRAME   APOINT   PTS    522
	12   0_00002418    840   0_0000877e     0_4eda6ce2   IFRAME   APOINT   PTS    538
	13   0_00002760    840   0_000093de     0_4edb15a2   IFRAME   APOINT   PTS    526
	14   0_00002aa8    840   0_0000a037     0_4edbbe62   IFRAME   APOINT   PTS    525
	15   0_00002df0    840   0_0000ac7f     0_4edc6722   IFRAME   APOINT   PTS    527
	16   0_00003138    840   0_0000b8c5     0_4edd0fe2   IFRAME   APOINT   PTS    533
	17   0_00003480    840   0_0000c514     0_4eddb8a2   IFRAME   APOINT   PTS    538
	18   0_000037c8    840   0_0000d165     0_4ede6162   IFRAME   APOINT   PTS    534
	19   0_00003b10    840   0_0000ddc4     0_4edf0a22   IFRAME   APOINT   PTS    534
	20   0_00003e58    840   0_0000ea10     0_4edfb2e2   IFRAME   APOINT   PTS    532
	21   0_000041a0    840   0_0000f661     0_4ee05ba2   IFRAME   APOINT   PTS    538
	22   0_000044e8    840   0_000102b0     0_4ee10462   IFRAME   APOINT   PTS    621
	23   0_00004830    840   0_00010f35     0_4ee1ad22   IFRAME   APOINT   PTS    501
	24   0_00004b78    840   0_00011b95     0_4ee255e2   IFRAME   APOINT   PTS    527
	25   0_00004ec0    840   0_000127fc     0_4ee2fea2   IFRAME   APOINT   PTS    510
	26   0_00005208    840   0_0001345a     0_4ee3a762   IFRAME   APOINT   PTS    493
	27   0_00005550    840   0_000140bd     0_4ee45022   IFRAME   APOINT   PTS    490
	28   0_00005898    840   0_00014cf6     0_4ee4f8e2   IFRAME   APOINT   PTS    494
	29   0_00005be0    840   0_0001592c     0_4ee5a1a2   IFRAME   APOINT   PTS    499
	30   0_00005f28    840   0_00016580     0_4ee64a62   IFRAME   APOINT   PTS    541
	31   0_00006270    840   0_000171e3     0_4ee6f322   IFRAME   APOINT   PTS    510
	32   0_000065b8    840   0_00017e63     0_4ee79be2   IFRAME   APOINT   PTS    476
	33   0_00006900    840   0_00018a67     0_4ee844a2   IFRAME   APOINT   PTS    528
	34   0_00006c48    840   0_000196d2     0_4ee8ed62   IFRAME   APOINT   PTS    504
	35   0_00006f90    840   0_0001a352     0_4ee99622   IFRAME   APOINT   PTS    483
	36   0_000072d8    840   0_0001b07f     0_4eea5b02   IFRAME   APOINT   PTS    427
	37   0_00007594      0   0_0001bb42     0_4eeacb82   TIME   PTS      0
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
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4ed32ca2);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x0);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x0);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x0);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x0);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x0);

			i++;
			/*	Test i=2: Requested pts is the 1st entry - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4ed32ca2);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x300);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x0);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x0);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x0);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x0);

			i++;
			/*	Test i=3: Requested pts is before 1st entry pts - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4ed32ca1);
			aConvertPtsTest[i].maxSearchTime = 0x8000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x2000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=4: Requested pts is an existing entry - Find an exact match	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4ed72122);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x5000);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x13b0);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x13b0);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x49ec);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x49ec);

			i++;
			/*	Test i=5: Requested pts is in between two entries - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4edb4000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0xb000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x2760);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x2aa8);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x93de);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0xa037);

			i++;
			/*	Test i=6: Requested pts is after the current injection point (MORE than
				3 iframes ahead) - convert should fail 	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4ee05ba2);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0xc000);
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
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4edf0a22);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0xd000);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x3b10);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x3b10);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0xddc4);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0xddc4);

			i++;
			/*	Test i=8: Requested pts is valid but maxSearchTime is not enough	- convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4edd0fe2);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x10000);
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
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x11000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=10: Requested pts is INVALID value (==7fffffff_ffffffff) - convert should fail	*/
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].requestedPts);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x12000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=11: Requested pts is not a valid pts value (i.e more than 33 bits) - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0x234, 0x75000000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x13000);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedTime);	
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedTime);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].lowConvertedPktNum);
			MetaUtlSetInvalidUI64(&aConvertPtsTest[i].highConvertedPktNum);

			i++;
			/*	Test i=12: Requested pts is after the last iframe and before the last time base entry - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4eea7000);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x1ba00);
			aConvertPtsTest[i].bIsEqual = XFALSE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x72d8);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x7594);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x1b07f);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x1bb42);

			i++;
			/*	Test i=13: Requested pts is at EOF - convert should succeed	*/
			XI64SetLong(&aConvertPtsTest[i].requestedPts, 0, 0x4eeacb82);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x1bb42);
			aConvertPtsTest[i].bIsEqual = XTRUE;
			XI64SetLong(&aConvertPtsTest[i].lowConvertedTime, 0, 0x7594);	
			XI64SetLong(&aConvertPtsTest[i].highConvertedTime, 0, 0x7594);
			XI64SetLong(&aConvertPtsTest[i].lowConvertedPktNum, 0, 0x1bb42);
			XI64SetLong(&aConvertPtsTest[i].highConvertedPktNum, 0, 0x1bb42);

			i++;
			/*	Test i=14: Requested pts is after EOF - convert should fail	*/
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x4eeacb83);
			aConvertPtsTest[i].maxSearchTime = 0x1000;
			XI64SetLong(&aConvertPtsTest[i].playbackCurrPktNum, 0, 0x1bb42);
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
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpcHD\\meta_man.xmd","C:\\tests\\cunit\\RecUpcHD\\meta_man.xmd");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpcHD\\meta_man.xmi","C:\\tests\\cunit\\RecUpcHD\\meta_man.xmi");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpcHD\\meta_man.xma","C:\\tests\\cunit\\RecUpcHD\\meta_man.xma");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecUpcHD\\meta_man.xmv","C:\\tests\\cunit\\RecUpcHD\\meta_man.xmv");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		return(1);
	}
	else
	{
		return(0);
	}
}