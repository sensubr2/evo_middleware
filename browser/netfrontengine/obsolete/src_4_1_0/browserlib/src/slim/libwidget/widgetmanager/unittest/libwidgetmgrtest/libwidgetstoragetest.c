/*
 * libwidgetstoragetest.c
 * Copyright (C) 2006 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef WM_TEST

#include <unittest/jltunittest.h>
#include "stdio.h"
#include <nmcs/slimctx.h>
#include "libwidgetstoragetest.h"
#include "libwidgetstorage_win32.h"
#ifdef FS_TEST
#include <slim/package/libamsfs/amsfs.h>
#endif /* FS_TEST */

#define NMCS_WMSTORAGE_HEAP_SIZE				(20*1024 * 1024)
#define NMCS_WMSTORAGE_TANK_MAX_TOTAL_SIZE		(32 * 1024 * 1024)
#define NMCS_WMSTORAGE_TANK_MIN_TANK_SIZE		(512 * 1024)
#define NMCS_WMSTORAGE_TANK_AUTO_EXTEND		slim_true
/* amsfstest Parametor Table */
typedef struct TWMStorageTest_Param_ {
	TJltUnitTestParam fBase;
} TWMStorageTest_Param;

/* TAMSFSPeerFuncTbl Member Default Setting */
extern slim_int slimFileExtGetSizePeer(slim_char *in_fname);

extern void	wmappdata_register_test_items(TJltUnitTest *in_unittest);
extern void	wmstorage_register_test_items(TJltUnitTest *in_unittest);
extern void	wmglobaldata_register_test_items(TJltUnitTest *in_unittest);
extern void	wmsecurity_register_test_items(TJltUnitTest *in_unittest);
extern void wmvolatileappdata_register_test_items(TJltUnitTest *in_unittest);

void
wmstorage_peer_functbl_default(void)
{
	WM_GetPeerFuncTbl()->fFileOpenPeer       = slimFileOpenPeer;
	WM_GetPeerFuncTbl()->fFileClosePeer      = slimFileClosePeer;
	WM_GetPeerFuncTbl()->fFileDeletePeer     = slimFileDeletePeer;
	WM_GetPeerFuncTbl()->fFileReadPeer       = slimFileReadPeer;
	WM_GetPeerFuncTbl()->fFileSeekPeer       = slimFileSeekPeer;
	WM_GetPeerFuncTbl()->fFileWritePeer      = slimFileWritePeer;
	WM_GetPeerFuncTbl()->fFileExtGetSizePeer = slimFileExtGetSizePeer;
}


static void
wmstoragetest_register_test_items(TJltUnitTest *in_unittest)
{
	wmappdata_register_test_items(in_unittest);
	wmvolatileappdata_register_test_items(in_unittest);
	wmstorage_register_test_items(in_unittest);
	wmglobaldata_register_test_items(in_unittest);
	wmsecurity_register_test_items(in_unittest);
	
#ifdef FS_TEST
	AMSFS_InitializePeerFuncTbl();
#endif /* FS_TEST */
	wmstorage_peer_functbl_default();
	
	TJltUnitTest_Execute(in_unittest, "WMAppData", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	TJltUnitTest_Execute(in_unittest, "WMVolatileAppData", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	TJltUnitTest_Execute(in_unittest, "WMStorage", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	TJltUnitTest_Execute(in_unittest, "WMGlobalData", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	TJltUnitTest_Execute(in_unittest, "WMSecurity", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
}


static TWMStorageTest_Param *
wmstoragetest_get_param(TJltUnitTest *in_unittest)
{
	return (TWMStorageTest_Param *)TJltUnitTest_GetParam(in_unittest);
}

static void
wmstoragetest_set_param(TJltUnitTest *in_unittest, TWMStorageTest_Param *in_param)
{
	TJltUnitTest_SetParam(in_unittest, in_param);
	return;
}

static slim_bool
wmstoragetest_initialize(TJltUnitTest *in_unittest)
{
	TWMStorageTest_Param *wmstoragetest_param = slim_memory_alloc(sizeof(TWMStorageTest_Param));
	slim_bool ret;
	
	/* TJltUnitTest Initialize*/
	ret = TJltUnitTest_Initialize(in_unittest);
	if (!ret) {
		slim_memory_free(wmstoragetest_param);
		return ret;
	}
	
	/* TAmsfsTest_Param Initialzie */
	wmstoragetest_set_param(in_unittest, wmstoragetest_param);
	
	return ret;
}

static void
wmstoragetest_finalize(TJltUnitTest *in_unittest)
{
	TWMStorageTest_Param *wmstoragetest_param = wmstoragetest_get_param(in_unittest);
	
	/* TAmsfsTest_Param Finalize */
	
	/* TJltUnitTest Finalize*/
	TJltUnitTest_Finalize(in_unittest);
	
	slim_memory_free(wmstoragetest_param);
}

void 
libwidgetstoragetest_main()
{
	TJltUnitTest *self;
	slim_bool ret;
	TNMCSSlimInitializeInfo slim_info;
	TTankInfo tank_info;
	TNMCSSlimContext *slim_ctx;
	
	slimFileDeletePeer(".\\unittest.log");

	/*slim part */
	tank_info.fAutoExtend = NMCS_WMSTORAGE_TANK_AUTO_EXTEND;
	tank_info.fMaxTotalBytes = NMCS_WMSTORAGE_TANK_MAX_TOTAL_SIZE;
	tank_info.fMinSubTankBytes = NMCS_WMSTORAGE_TANK_MIN_TANK_SIZE;
	slim_info.fMainHeapSize = NMCS_WMSTORAGE_HEAP_SIZE;
	slim_info.fTankInfo = &tank_info;

	slim_ctx = NMCSSlimContext_New(SLIM_T("SlimContext[wm storage test]"), &slim_info);
	if (slim_ctx == slim_nil) {
		return ;
	}

	TNMCSSlimContext_Attach(slim_ctx);

	/* user part */
	self = JltUnitTest_GetInstance();		
	ret = wmstoragetest_initialize(self);
	if (!ret) {
		JLTUNIT_DP(("::::JltUnitTest::::     ##### amsfstest_initialize ERROR #####"));
		SLIM_ASSERT(0);
		return;
	}
	
	/* Test */
	JLTUNIT_TEST_START;
	wmstoragetest_register_test_items(self);
	JLTUNIT_TEST_END;

#ifdef FS_DAILYTEST
	libwm_record_test_result(self);
#endif /* FS_DAILYTEST */
	/* Finalize */
	wmstoragetest_finalize(self);				
       /* user part */	

	printf("hello world \n");

	/*slim part*/
	TNMCSSlimContext_Detach(slim_ctx);
	TNMCSSlimContext_Delete(slim_ctx);
	return ;
}
#endif
