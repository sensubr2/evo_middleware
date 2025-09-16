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
#define FILE_NAME			"ParsePmtPDL.c"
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
#include "meta_pdl.h"
#include "meta_pmt.h"

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

int ParsePmtPDL(void)
{
	META_STATUS				metaStatus;
	char					directorySpec[100];
	META_CONTEXT			recordContextHandle;
	int						temp;
	META_PDL_PREPARE_INFO	prepareInfo;
	META_PDL_PID_INFO		pidInfoArr[16];
	unsigned int			numOftestsFailed;

	//problematic PMT: "02B0760001CD0000E101F0001BE101F00628044D40203F0FE102F0590A04656E67007C510000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000007A13B77F";
	unsigned char pmt[121] = { 0x02,0xB0,0x76,0x00,0x01,0xCD,0x00,0x00,0xE1,0x01,
		0xF0,0x00,0x1B,0xE1,0x01,0xF0,0x06,0x28,0x04,0x4D,
		0x40,0x20,0x3F,0x0F,0xE1,0x02,0xF0,0x59,0x0A,0x04,
		0x65,0x6E,0x67,0x00,0x7C,0x51,0x00,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x7A,0x13,0xB7,
		0x7F};


	//Working PMT: "02B03F0005C3000E114F0060504435545491BE114F0000FE124F0047902510006E472F00A5908686562100001000606E473F00A59087275731000010006BEE89A5C";
	/*unsigned char pmt[66] = { 0x02,0xB0,0x3F,0x00,0x05,0xC3,0x00,0x0E,0x11,0x4F,
	0x00,0x60,0x50,0x44,0x35,0x54,0x54,0x91,0xBE,0x11,
	0x4F,0x00,0x00,0xFE,0x12,0x4F,0x00,0x47,0x90,0x25,
	0x10,0x00,0x6E,0x47,0x2F,0x00,0xA5,0x90,0x86,0x86,
	0x56,0x21,0x00,0x00,0x10,0x00,0x60,0x6E,0x47,0x3F,
	0x00,0xA5,0x90,0x87,0x27,0x57,0x31,0x00,0x00,0x10,
	0x00,0x6B,0xEE,0x89,0xA5,0xC};*/


	numOftestsFailed = CU_get_number_of_tests_failed();
	if(numOftestsFailed != 0)
	{
		CU_FAIL("ParsePmtPDL - previous test has failed, aborting cunit!");
		metaStatus = META_FAILURE;
	}
	else
	{
		temp = sizeof(PMT_PARSED_PMT);
		prepareInfo.pPidInfoArr = pidInfoArr;

		strcpy(directorySpec, "PdlRec");
		metaStatus = MetaPdlOpenSession(
							(META_FILE_DIR) directorySpec,
							1,
							&recordContextHandle);


		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaPdlPrepare(
								recordContextHandle,
								META_PDL_PMT_FORMAT_DVB,
								121,
								pmt,
								&prepareInfo);
		}
	}
	
	if (metaStatus == META_SUCCESS)
	{
		return(1);
	}
	else
	{
		return(0);
	}
}