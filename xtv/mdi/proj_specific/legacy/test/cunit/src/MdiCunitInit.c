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
#define FILE_NAME			"MdiCunitInit.c"
static const char *helloString		= FILE_NAME;
#endif

#include "CUnit.h"
#include "Automated.h"
#include "Basic.h"
#include "Console.h"

#include "ndstypes.h"
#include "ca_meta.h"
#include "raspldi.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_var.h"
#include "meta_sup.h"
#include "meta_srv.h"
#include "meta_rsp.h"
#include "meta_rpl.h"
#include "meta_stb.h"
#include "meta_ind.h"
#include "rasp_low_stub.h"
#include "xtvfsapi.h"
#include "xtvfs_test_support.h"
#include "metaCunit_testQueue.h"
#include "notifyFunc_stub.h"


/*
#define XTVFS_MODES_CREATE	(XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_TRUNCATE)
*/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

int MdiCunitInit(void);

/******************** MODULE-LEVEL DATA ***************************************/
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL			moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL			fullModuleDebug	= META_MESSAGE_ALL;
#endif


int MdiCunitInit(void)
{
	META_STATUS			metaStatus;
	char				directorySpec[30]={""};
	XSTATUS				xStatus;
    XTVFSSTATUS			xtvfsStatus;
	int					handle;

	metaStatus = META_FAILURE;

	xtvfsStatus  = XTVFS_SetEmulationFileDisk("mdi_file_disk",5242880 ,XTVFS_DISK_STAND_PRIMARY, 60, &handle);
	CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

	xtvfsStatus  = XTVFS_Format("A:");
	CU_ASSERT_EQUAL(xtvfsStatus,XTVFS_SUCCEED);

	if (xtvfsStatus == XTVFS_SUCCEED)
	{
		if ((xStatus = RaspLowStubInit(RASP_LOG_TICKS_PER_SEC)) != XSTATUS_OK)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						"RaspLowStubInit status = %d!", 
						xStatus);
			CU_FAIL("RaspLowStubInit() returned FAILURE.");
		}
		CU_ASSERT_EQUAL(xStatus,XSTATUS_OK);
	}
		
	if (	(xtvfsStatus  == XSTATUS_OK)
		&&	(xStatus == XSTATUS_OK)
		)
	{
		if ((metaStatus = MetaInit(META_MESSAGE_DEBUG)) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						"MetaInit status = %d!", 
						metaStatus);
			CU_FAIL("MetaInit() returned FAILURE.");
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(xtvfsStatus  == XSTATUS_OK)
		&&	(xStatus == XSTATUS_OK)
		)
	{
		if ((metaStatus = McQInit()) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						"McQInit status = %d!", 
						metaStatus);
			CU_FAIL("McQInit() returned FAILURE.");
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

	if (	(xtvfsStatus == XSTATUS_OK)
		&&	(metaStatus == META_SUCCESS)
		&&	(xStatus == XSTATUS_OK)
		)
	{
		if ((metaStatus = NotifyStubInit()) != META_SUCCESS)
		{
			META_PRINT_1(META_MESSAGE_ERROR,
						"NotifyStubInit status = %d!", 
						metaStatus);
			CU_FAIL("NotifyStubInit() returned FAILURE.");
		}
		CU_ASSERT_EQUAL(metaStatus,META_SUCCESS);
	}

//	__asm int 3h;

	return(1);
}
