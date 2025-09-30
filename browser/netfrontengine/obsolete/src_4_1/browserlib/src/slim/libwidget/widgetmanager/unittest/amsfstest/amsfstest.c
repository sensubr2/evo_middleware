/*
 * amsfstest.c
 * Copyright (C) 2006 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef FS_TEST

#include <unittest/jltunittest.h>
#include <unittest/amsfstest/amsfstest.h>
#include <slim/package/libamsfs/amsfs.h>
#include <nmcs/slimctx.h>

extern void* JltUnitTestUtil_SlimHeapInitialize(int *out_size);
extern void JltUnitTestUtil_SlimHeapFinalize(void *in_heap);

/* FSFile Test Items */
extern void fsfile_register_test_items(TJltUnitTest *in_unittest);

/* FSStream Test Items */
extern void fsstream_register_test_items(TJltUnitTest *in_unittest);

/* FSSLIMFile Test Items */
extern void fsslimfile_register_test_items(TJltUnitTest *in_unittest);

/* FSSLIMStream Test Items */
extern void fsslimstream_register_test_items(TJltUnitTest *in_unittest);

/* FSMirroredFile Test Items */
extern void fsmirroredfile_register_test_items(TJltUnitTest *in_unittest);

/* FSMirroredStream Test Items */
extern void fsmirroredstream_register_test_items(TJltUnitTest *in_unittest);

/* FSChecksummedFile Test Items */
extern void fschecksummedfile_register_test_items(TJltUnitTest *in_unittest);

/* FSChecksummedStream Test Items */
extern void fschecksummedstream_register_test_items(TJltUnitTest *in_unittest);

/* FSSerializedStream Test Items */
extern void fsserializedstream_register_test_items(TJltUnitTest *in_unittest);

/* FSExtChecksum Test Items */
extern void fsextchecksum_register_test_items(TJltUnitTest *in_unittest);

/* FSExtChecksummedFile Test Items */
extern void fsextchecksummedfile_register_test_items(TJltUnitTest *in_unittest);

/* FSExtChecksummedStream Test Items */
extern void fsextchecksummedstream_register_test_items(TJltUnitTest *in_unittest);

/* FSTransaction Test Items */
extern void fstransaction_register_test_items(TJltUnitTest *in_unittest);

/* FSTransactedFile Test Items */
extern void fstransactedfile_register_test_items(TJltUnitTest *in_unittest);

/* FSTransactedItem Test Items */
extern void fstransacteditem_register_test_items(TJltUnitTest *in_unittest);

/* NodeFS Test Items */
extern void nodefs_register_test_items(TJltUnitTest *in_unittest);

/* NodeFSNode Test Items */
extern void nodefsnode_register_test_items(TJltUnitTest *in_unittest);

/* NodeFSFolder Test Items */
extern void nodefsfolder_register_test_items(TJltUnitTest *in_unittest);

/* AMSFS Through Test Items */
extern void amsfs_register_test_items(TJltUnitTest *in_unittest);

/* amsfstest Parametor Table */
typedef struct TAmsfsTest_Param_ {
	TJltUnitTestParam fBase;
} TAmsfsTest_Param;

/* TAMSFSPeerFuncTbl Member Default Setting */
extern slim_int slimFileExtGetSizePeer(slim_char *in_fname);

void
amsfs_peer_functbl_default(void)
{
	AMSFS_GetPeerFuncTbl()->fFileOpenPeer       = slimFileOpenPeer;
	AMSFS_GetPeerFuncTbl()->fFileClosePeer      = slimFileClosePeer;
	AMSFS_GetPeerFuncTbl()->fFileDeletePeer     = slimFileDeletePeer;
	AMSFS_GetPeerFuncTbl()->fFileReadPeer       = slimFileReadPeer;
	AMSFS_GetPeerFuncTbl()->fFileSeekPeer       = slimFileSeekPeer;
	AMSFS_GetPeerFuncTbl()->fFileWritePeer      = slimFileWritePeer;
	AMSFS_GetPeerFuncTbl()->fFileExtGetSizePeer = slimFileExtGetSizePeer;
}

static void
amsfstest_register_test_items(TJltUnitTest *in_unittest)
{
	/* FSFile */
	fsfile_register_test_items(in_unittest);
	
	/* FSStream */
	fsstream_register_test_items(in_unittest);
	
	/* FSSLIMFile */
	fsslimfile_register_test_items(in_unittest);
	
	/* FSSLIMStream */
	fsslimstream_register_test_items(in_unittest);
	
	/* FSMirroredFile */
	fsmirroredfile_register_test_items(in_unittest);
	
	/* FSMirroredStream */
	fsmirroredstream_register_test_items(in_unittest);
	
	/* FSChecksummedFile */
	fschecksummedfile_register_test_items(in_unittest);
	
	/* FSChecksummedStream */
	fschecksummedstream_register_test_items(in_unittest);

	/* FSSerializedStream */
	fsserializedstream_register_test_items(in_unittest);
	
	/* FSExtChecksum */
	fsextchecksum_register_test_items(in_unittest);
	
	/* FSExtChecksummedFile */
	fsextchecksummedfile_register_test_items(in_unittest);
	
	/* FSExtChecksummedFile */
	fsextchecksummedstream_register_test_items(in_unittest);
	
	/* FSTransaction */
	fstransaction_register_test_items(in_unittest);

	/* FSTransactedFile */
	fstransactedfile_register_test_items(in_unittest);
	
	/* FSTransactedItem */
	fstransacteditem_register_test_items(in_unittest);
	
	/* NodeFS */
	nodefs_register_test_items(in_unittest);
	
	/* NodeFSNode */
	nodefsnode_register_test_items(in_unittest);
	
	/* NodeFSFolder */
	nodefsfolder_register_test_items(in_unittest);
	
	/* AMSFS Through */
	amsfs_register_test_items(in_unittest);
	
	amsfs_peer_functbl_default();
	
	AMSFSTest_SetupWorkDir();

	/* FSFile is executed */
	TJltUnitTest_Execute(in_unittest, "FSFile", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSStream is executed */
	TJltUnitTest_Execute(in_unittest, "FSStream", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSSLIMFile is executed */
	TJltUnitTest_Execute(in_unittest, "FSSLIMFile", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSSLIMStream is executed */
	TJltUnitTest_Execute(in_unittest, "FSSLIMStream", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSMirroredFile is executed */
	TJltUnitTest_Execute(in_unittest, "FSMirroredFile", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSMirroredStream is executed */
	TJltUnitTest_Execute(in_unittest, "FSMirroredStream", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSChecksummedFile is executed */
	TJltUnitTest_Execute(in_unittest, "FSChecksummedFile", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSChecksummedStream is executed */
	TJltUnitTest_Execute(in_unittest, "FSChecksummedStream", JLTUNIT_TEST_EXECUTION_TYPE_ALL);

	/* FSSerializedStream is executed */
	TJltUnitTest_Execute(in_unittest, "FSSerializedStream", JLTUNIT_TEST_EXECUTION_TYPE_ALL);

	/* FSExtChecksum is executed */
	TJltUnitTest_Execute(in_unittest, "FSExtChecksum", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSExtChecksummedFile is executed */
	TJltUnitTest_Execute(in_unittest, "FSExtChecksummedFile", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSExtChecksummedStream is executed */
	TJltUnitTest_Execute(in_unittest, "FSExtChecksummedStream", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSTransaction is executed */
	TJltUnitTest_Execute(in_unittest, "FSTransaction", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSTransactedFile is executed */
	TJltUnitTest_Execute(in_unittest, "FSTransactedFile", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* FSTransactedItem is executed */
	TJltUnitTest_Execute(in_unittest, "FSTransactedItem", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* NodeFS is executed */
	TJltUnitTest_Execute(in_unittest, "NodeFS", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* NodeFSNode is executed */
	TJltUnitTest_Execute(in_unittest, "NodeFSNode", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* NodeFSFolder is executed */
	TJltUnitTest_Execute(in_unittest, "NodeFSFolder", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
	
	/* AMSFS Through is executed */
	TJltUnitTest_Execute(in_unittest, "AMSFS", JLTUNIT_TEST_EXECUTION_TYPE_ALL);
}

static TAmsfsTest_Param *
amsfstest_get_param(TJltUnitTest *in_unittest)
{
	return (TAmsfsTest_Param *)TJltUnitTest_GetParam(in_unittest);
}

static void
amsfstest_set_param(TJltUnitTest *in_unittest, TAmsfsTest_Param *in_param)
{
	TJltUnitTest_SetParam(in_unittest, in_param);
	return;
}

static slim_bool
amsfstest_initialize(TJltUnitTest *in_unittest)
{
	TAmsfsTest_Param *amsfstest_param = slim_memory_alloc(sizeof(TAmsfsTest_Param));
	slim_bool ret;
	
	/* TJltUnitTest Initialize*/
	ret = TJltUnitTest_Initialize(in_unittest);
	if (!ret) {
		slim_memory_free(amsfstest_param);
		return ret;
	}
	
	/* TAmsfsTest_Param Initialzie */
	amsfstest_set_param(in_unittest, amsfstest_param);
	
	return ret;
}

static void
amsfstest_finalize(TJltUnitTest *in_unittest)
{
	TAmsfsTest_Param *amsfstest_param = amsfstest_get_param(in_unittest);
	
	/* TAmsfsTest_Param Finalize */
	
	/* TJltUnitTest Finalize*/
	TJltUnitTest_Finalize(in_unittest);
	
	slim_memory_free(amsfstest_param);
}

#define NMCS_AMS_HEAP_SIZE				(20*1024 * 1024)
#define NMCS_AMS_TANK_MAX_TOTAL_SIZE		(32 * 1024 * 1024)
#define NMCS_AMS_TANK_MIN_TANK_SIZE		(512 * 1024)
#define NMCS_AMS_TANK_AUTO_EXTEND		slim_true


void
amsfstest_main()
{
	TJltUnitTest *self;
	slim_bool ret;
	TNMCSSlimInitializeInfo slim_info;
	TTankInfo tank_info;
	TNMCSSlimContext *slim_ctx;


	tank_info.fAutoExtend = NMCS_AMS_TANK_AUTO_EXTEND;
	tank_info.fMaxTotalBytes = NMCS_AMS_TANK_MAX_TOTAL_SIZE;
	tank_info.fMinSubTankBytes = NMCS_AMS_TANK_MIN_TANK_SIZE;
	slim_info.fMainHeapSize = NMCS_AMS_HEAP_SIZE;
	slim_info.fTankInfo = &tank_info;

	slim_ctx = NMCSSlimContext_New(SLIM_T("SlimContext[BrowserApp]"), &slim_info);
	if (slim_ctx == slim_nil) {
		return ;
	}

	TNMCSSlimContext_Attach(slim_ctx);
	
		
	self = JltUnitTest_GetInstance();		/* user part */
	ret = amsfstest_initialize(self);
	if (!ret) {
		JLTUNIT_DP(("::::JltUnitTest::::     ##### amsfstest_initialize ERROR #####"));
		SLIM_ASSERT(0);
		return;
	}
	
	/* Test */
	JLTUNIT_TEST_START;
	amsfstest_register_test_items(self);
	JLTUNIT_TEST_END;

#ifdef FS_DAILYTEST
	amsfs_record_test_result(self);
#endif /* FS_DAILYTEST */
	/* Finalize */
	amsfstest_finalize(self);				/* user part */
	

	TNMCSSlimContext_Detach(slim_ctx);
	TNMCSSlimContext_Delete(slim_ctx);
}

#endif /* FS_TEST */
