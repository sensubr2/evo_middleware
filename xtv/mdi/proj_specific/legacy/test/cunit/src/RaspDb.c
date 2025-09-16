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
#define FILE_NAME			"RaspDb.c"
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
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
//#include "raspDbUtl.h"

#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

int RaspDb(void)
{
	META_STATUS			metaStatus;
	XTVFSSTATUS			xtvfsStatus;
	char				inputDbName[100];
	xtvfsFile			fileHandle;
//	RASP_EVENT_FORMAT	raspEvent;
	unsigned int		numOftestsFailed;
	
	metaStatus = META_SUCCESS;
	numOftestsFailed = CU_get_number_of_tests_failed();
	if(numOftestsFailed != 0)
	{
		CU_FAIL("RaspDb - previous test has failed, aborting cunit!");
		metaStatus = META_FAILURE;
	}
	else
	{
		/*	dir59_pid0x924 = MP2dir59 pid 0x924	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\MP2dir59","a:\\MP2dir59");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG2_NewPeluDb = MP2503Db pid 0x503	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\MP2503Db","a:\\MP2503Db");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG4_NewPid501Db = MP4501Db pid 0x501	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\MP4501Db","a:\\MP4501Db");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	
			MPEG4_NewPid501DbFirstRecPktAtFF = MP4Db_ff pid 0x501, 
			first recorded packet arrives on pid 0xffff
		*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\MP4Db_ff","a:\\MP4Db_ff");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG2_PesPerFieldEventsOnFieldDb = mpeg2Db1	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\mpeg2Db1","a:\\mpeg2Db1");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG2_PesPerFrameEventsOnFieldDb = mpeg2Db2	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\mpeg2Db2","a:\\mpeg2Db2");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG2_PesPerFrameEventsOnFrameDb = mpeg2Db3	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\mpeg2Db3","a:\\mpeg2Db3");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG2_PesPerGopEventsOnFieldDb = mpeg2Db4	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\mpeg2Db4","a:\\mpeg2Db4");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG2_PesPerGopEventsOnFrameDb = mpeg2Db5	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\mpeg2Db5","a:\\mpeg2Db5");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG4_PesPerFieldPid501 = mpeg4Db1	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\mpeg4Db1","a:\\mpeg4Db1");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/*	MPEG4_PesPerFramePid501 = mpeg4Db2	*/
		xtvfsStatus  = ConvertMsFileToXTVFS("C:\\tests\\cunit\\RaspDb\\mpeg4Db2","a:\\mpeg4Db2");
		CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

		/* An example how to read from DB, after it was converted to XTVFS format	*/
/*	
		if(xtvfsStatus == XTVFS_SUCCEED)
		{
			strcpy(inputDbName, "a:\\MPEG2NewPeluDb");
			fileHandle = NULL_XTVFS_FILE_HANDLE;

			metaStatus = openRaspDb((META_FILE_DIR)inputDbName,
									&fileHandle);

			while (metaStatus == META_SUCCESS)
			{
				metaStatus = readEntryFromRaspDb(
												(META_FILE_DIR)inputDbName,
												fileHandle,
												&raspEvent);
				if(metaStatus == META_SUCCESS)
				{
					META_PRINT_6(moduleDebug,
								"picType=%#x, pid=%#x, pktNum=%#x_%#x, pts=%#x_%#x",
								raspEvent.picType,
								raspEvent.pid,
								raspEvent.packetNumHigh,
								raspEvent.packetNumLow,
								raspEvent.ptsHigh,
								raspEvent.ptsLow);
				}
			}

			metaStatus  = closeRaspDb((META_FILE_DIR)inputDbName,
										  &fileHandle);
		}
		else
		{
			metaStatus = META_FAILURE;
		}
*/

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