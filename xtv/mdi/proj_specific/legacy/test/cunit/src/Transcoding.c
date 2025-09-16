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
#define FILE_NAME			"Transcoding.c"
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
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

#define NUM_OF_ASSIGNMENT 10

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

int Transcoding(void)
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
	ASSIGNMENT_DATA			aAssignmentData[NUM_OF_ASSIGNMENT];
	char 					buffer[NUM_OF_ASSIGNMENT][50];

	metaStatus = META_SUCCESS;

	numOftestsFailed = CU_get_number_of_tests_failed();
	if(numOftestsFailed != 0)
	{
		CU_FAIL("Transcoding - previous test has failed, aborting cunit!");
		metaStatus = META_FAILURE;
	}
	else
	{
		/*	Initialize all parameters for record */
		xconRecord = 1;
		strcpy(directorySpec, "RecClr");
		strcpy(inputDbName, "");
		XI64SetLong(&packetNum, 0, 0);
		XI64SetLong(&zero64, 0, 0);
		currentTime.time = 1000;
		currentTime.milli = 0;
		transportType = XSTREAM_TRANSPORT_TYPE_MPEG2;
		systemType = XSTREAM_SYSTEM_TYPE_UNDEF;
		encodingType = XSTREAM_ENCODING_TYPE_VIDEO_H262;
		definitionType = XSTREAM_DEFINITION_TYPE_UNDEF;
		videoPid = 111;
		audioPid = 112;
		streamType = XVIDEO_T;
		triggerExecuter = F_TRIGGER_BY_EVENT;
		eventHighWatermark = 0;
		timeHighWatermark = 0;
		pidIndependentEvents = 0x03000000;	/*	COMMON_FIRST_RECORDED_PACKET | 
												COMMON_INTERNAL_RASP_TICK */
		for (i=0 ; i<NUM_OF_ASSIGNMENT ; i++)
		{
			sprintf(buffer[i],"Assingment %d",i);
			aAssignmentData[i].dataBuffer=buffer[i];
			aAssignmentData[i].dataLength=strlen(buffer[i]);
			XI64SetLong(&(aAssignmentData[i].dataPacketNumber),0,i*(0x1000));
		}
		
		/*	If this is HD mpeg4 recording then - eventMaskwill be updated in McRecUtlStartRecord*/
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

			metaStatus = McPlay_P4000_R3000_ClrRec_30Sec_x1000_start_with_transcoding(
																						xconPlay,
																						directorySpec,
																						aVars,
																						&aAssignmentData,
																						NUM_OF_ASSIGNMENT);
			CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
		}

		metaStatus = McPlay_transcoding(10,"transc",NULL,&aAssignmentData,NUM_OF_ASSIGNMENT);
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (metaStatus == META_SUCCESS)
	{
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecClr\\meta_man.xmd","C:\\tests\\cunit\\RecClr\\meta_man.xmd");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecClr\\meta_man.xmi","C:\\tests\\cunit\\RecClr\\meta_man.xmi");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecClr\\meta_man.xma","C:\\tests\\cunit\\RecClr\\meta_man.xma");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\RecClr\\meta_man.xmv","C:\\tests\\cunit\\RecClr\\meta_man.xmv");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\transc\\meta_man.xmd","C:\\tests\\cunit\\transcode\\meta_man.xmd");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\transc\\meta_man.xmi","C:\\tests\\cunit\\transcode\\meta_man.xmi");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\transc\\meta_man.xma","C:\\tests\\cunit\\transcode\\meta_man.xma");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\transc\\meta_man.xmv","C:\\tests\\cunit\\transcode\\meta_man.xmv");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\trans2\\meta_man.xmd","C:\\tests\\cunit\\transcode2\\meta_man.xmd");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\trans2\\meta_man.xmi","C:\\tests\\cunit\\transcode2\\meta_man.xmi");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\trans2\\meta_man.xma","C:\\tests\\cunit\\transcode2\\meta_man.xma");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		xtvfsStatus  = ConvertXTVFSFileToMS("a:\\trans2\\meta_man.xmv","C:\\tests\\cunit\\transcode2\\meta_man.xmv");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);
		return(1);
	}
	else
	{
		return(0);
	}
}
