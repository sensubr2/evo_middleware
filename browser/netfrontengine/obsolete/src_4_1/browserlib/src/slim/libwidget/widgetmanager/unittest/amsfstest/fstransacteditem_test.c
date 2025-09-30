/*
 * fstransacteditem_test.c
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
#include <slim/private/libamsfs/fsslimstream_p.h>
#include <slim/private/libamsfs/fsfile_p.h>
#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/private/libamsfs/fstransacteditem_p.h>
#include <slim/private/libamsfs/fstransaction_p.h>
#include <unittest/amsfstest/amsfstest.h>

#define FSTRANSACTEDITEM_WORK_PREFIX "FSTransactedItem"
#define FSTRANSACTEDITEM_WORK_CONTEXT "ItemConText"
#define FSTRANSACTEDITEM_WORK_ITEM_NAME "test.dat"
#define FSTRANSACTEDITEM_WORK_ITEM_NAME_1 "test1.dat"
#define FSTRANSACTEDITEM_WORK_ITEM_NAME_2 "test2.dat"

typedef struct {
	slim_int fFilePeerCallCount;
} TFSTransactedItem_TestParam;

static TFSTransaction
JUTUtil_FSTransactedItem_Create_Transaction(TFSFile *out_lock_f, TFSFile *out_lock_b)
{
	TFSTransaction tra;
	*out_lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDITEM_WORK_PREFIX);
	SLIM_ASSERT(out_lock_f != slim_nil);
	*out_lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDITEM_WORK_PREFIX);
	SLIM_ASSERT(out_lock_b != slim_nil);
			
	tra = FSTransaction_New(*out_lock_f, *out_lock_b);
	SLIM_ASSERT(tra != slim_nil);
			
	return tra;
}

/* Stub Functions */
static slim_int
JUTStub_FSTransactedItem_ExistProc(slim_opaque in_context, const slim_char *in_itemname)
{
	TFSTransactedItem_TestParam *test_param;
	
	test_param = (TFSTransactedItem_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if ((test_param->fFilePeerCallCount == 0) || 
	    (test_param->fFilePeerCallCount < -2)){
		return 1;
	}
	return 0;
}

static slim_int
JUTStub_FSTransactedItem_ExistProc_Err(slim_opaque in_context, const slim_char *in_itemname)
{
	TFSTransactedItem_TestParam *test_param;
	
	test_param = (TFSTransactedItem_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount == 0) {
		return -1;
	}
	return 0;
}


/* CallBack Functions */
static slim_int
JUTCallBack_ExistProc(slim_opaque in_context, const slim_char *in_itemname)
{
	JLTUNIT_INVOKED(JUTCallBack_ExistProc);
	
	return 1;
}

static slim_int
JUTCallBack_ExistProc_Err(slim_opaque in_context, const slim_char *in_itemname)
{
	return -1;
}

static slim_int
JUTCallBack_CreateNewItemProc(slim_opaque in_context, const slim_char *in_itemname)
{
	JLTUNIT_INVOKED(JUTCallBack_CreateNewItemProc);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_CreateNewItemProc_Err(slim_opaque in_context, const slim_char *in_itemname)
{
	return -1;
}

static slim_int
JUTCallBack_DeleteOldItemProc(slim_opaque in_context, const slim_char *in_itemname)
{
	JLTUNIT_INVOKED(JUTCallBack_DeleteOldItemProc);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_DeleteOldItemProc_Err(slim_opaque in_context, const slim_char *in_itemname)
{
	return -1;
}

static slim_int
JUTCallBack_RollbackProc(slim_opaque in_context, const slim_char *in_itemname)
{
	JLTUNIT_INVOKED(JUTCallBack_RollbackProc);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_RollbackProc_Err(slim_opaque in_context, const slim_char *in_itemname)
{
	return -1;
}


static void
TJUTSuite_FSTransactedItem_New(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value（in_context!=slim_nil）)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, (slim_opaque)(FSTRANSACTEDITEM_WORK_CONTEXT));
			JLTUNIT_ASSERT(ins != slim_nil);
			
			iself = TFSTransactedItem_Lock(ins);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fItemName, FSTRANSACTEDITEM_WORK_ITEM_NAME) != slim_false);
			JLTUNIT_ASSERT(slim_strcmp((slim_char *)(iself->fConText), FSTRANSACTEDITEM_WORK_CONTEXT) == 0);
			JLTUNIT_ASSERT(iself->fOldItemName == slim_nil);
			JLTUNIT_ASSERT(iself->fNewItemName == slim_nil);
			JLTUNIT_ASSERT(iself->fTransaction == tra);
			TFSTransactedItem_Unlock(ins);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			TFSTransaction_Unlock(tra);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the argument is a normal value（in_context==slim_nil）)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			JLTUNIT_ASSERT(ins != slim_nil);
			
			iself = TFSTransactedItem_Lock(ins);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fItemName, FSTRANSACTEDITEM_WORK_ITEM_NAME) != slim_false);
			JLTUNIT_ASSERT(iself->fConText     == slim_nil);
			JLTUNIT_ASSERT(iself->fOldItemName == slim_nil);
			JLTUNIT_ASSERT(iself->fNewItemName == slim_nil);
			JLTUNIT_ASSERT(iself->fTransaction == tra);
			TFSTransactedItem_Unlock(ins);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			TFSTransaction_Unlock(tra);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(The argument is illegal （inout_transaction=slim_nil）)");
		{
			TFSTransactedItem ins;
			
			ins = FSTransactedItem_New(slim_nil, FSTRANSACTEDITEM_WORK_ITEM_NAME, (slim_opaque)(FSTRANSACTEDITEM_WORK_CONTEXT));
			JLTUNIT_ASSERT(ins == slim_nil);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(The argument is illegal （in_itemname=slim_nil）)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			
			ins = FSTransactedItem_New(tra, slim_nil, (slim_opaque)(FSTRANSACTEDITEM_WORK_CONTEXT));
			JLTUNIT_ASSERT(ins == slim_nil);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(The argument is illegal （in_itemname length 0）)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_char *item_name;
			iTFSTransaction *itra;
			
			item_name = SLIM_T("");
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			
			ins = FSTransactedItem_New(tra, item_name, (slim_opaque)(FSTRANSACTEDITEM_WORK_CONTEXT));
			JLTUNIT_ASSERT(ins == slim_nil);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case4(Transaction Stat （FS_TRANSACTION_BEGAN）)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			
			itra = TFSTransaction_Lock(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlock(tra);
			
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, (slim_opaque)(FSTRANSACTEDITEM_WORK_CONTEXT));
			JLTUNIT_ASSERT(ins == slim_nil);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(Transaction Stat （FS_TRANSACTION_END）)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			
			itra = TFSTransaction_Lock(tra);
			itra->fTranState = FS_TRANSACTION_END;
			TFSTransaction_Unlock(tra);
			
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, (slim_opaque)(FSTRANSACTEDITEM_WORK_CONTEXT));
			JLTUNIT_ASSERT(ins == slim_nil);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case6(Instance generation failure)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, (slim_opaque)(FSTRANSACTEDITEM_WORK_CONTEXT));
			JLTUNIT_ASSERT(ins == slim_nil);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;	
		
		JLTUNIT_TESTCASE_START("illegal case7(manual test)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_Delete(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Memory opening)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			iself = TFSTransactedItem_Lock(ins);
			iself->fOldItemName = String_NewCS(FSTRANSACTEDITEM_WORK_ITEM_NAME_2);
			SLIM_ASSERT(iself->fOldItemName != slim_nil);
			iself->fNewItemName = String_NewCS(FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			SLIM_ASSERT(iself->fNewItemName != slim_nil);
			TFSTransactedItem_Unlock(ins);
			
			TFSTransactedItem_Delete(ins);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Memory opening(Not ItemName))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			TFSTransactedItem_Delete(ins);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_SetExistProc(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Callback examination)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			TFSTransactedItem_ExistProc exist_proc;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			TFSTransactedItem_SetExistProc(ins, JUTCallBack_ExistProc);
			
			iself = TFSTransactedItem_Lock(ins);
			exist_proc = iself->fItemTbl.fExistProc;
			exist_proc(iself->fConText, FSTRANSACTEDITEM_WORK_ITEM_NAME);
			TFSTransactedItem_Unlock(ins);
			
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_ExistProc);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_SetCreateNewItemProc(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Callback examination)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			TFSTransactedItem_CreateNewItemProc create_new_item_proc;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			TFSTransactedItem_SetCreateNewItemProc(ins, JUTCallBack_CreateNewItemProc);
			
			iself = TFSTransactedItem_Lock(ins);
			create_new_item_proc = iself->fItemTbl.fCreateNewItemProc;
			create_new_item_proc(iself->fConText, FSTRANSACTEDITEM_WORK_ITEM_NAME);
			TFSTransactedItem_Unlock(ins);
			
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_CreateNewItemProc);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_SetDeleteOldItemProc(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Callback examination)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			TFSTransactedItem_DeleteOldItemProc delete_old_item_proc;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			TFSTransactedItem_SetDeleteOldItemProc(ins, JUTCallBack_DeleteOldItemProc);
			
			iself = TFSTransactedItem_Lock(ins);
			delete_old_item_proc = iself->fItemTbl.fDeleteOldItemProc;
			delete_old_item_proc(iself->fConText, FSTRANSACTEDITEM_WORK_ITEM_NAME);
			TFSTransactedItem_Unlock(ins);
			
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_DeleteOldItemProc);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_SetRollbackProc(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Callback examination)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			TFSTransactedItem_RollbackProc rollback_proc;

			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			TFSTransactedItem_SetRollbackProc(ins, JUTCallBack_RollbackProc);
			
			iself = TFSTransactedItem_Lock(ins);
			rollback_proc = iself->fItemTbl.fRollbackProc;
			rollback_proc(iself->fConText, FSTRANSACTEDITEM_WORK_ITEM_NAME);
			TFSTransactedItem_Unlock(ins);
			
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_RollbackProc);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_Exist(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Normal Callback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTCallBack_ExistProc);
			
			ret = TFSTransactedItem_Exist(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == 1);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_ExistProc);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(Illegal Callback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTCallBack_ExistProc_Err);
			
			ret = TFSTransactedItem_Exist(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == -1);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(Not TFSTransactedItem_SetExistProc)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSTransactedItem_Exist(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_CreateNewItem(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Normal Callback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetCreateNewItemProc(ins, JUTCallBack_CreateNewItemProc);
			
			ret = TFSTransactedItem_CreateNewItem(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_CreateNewItemProc);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(Illegal Callback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetCreateNewItemProc(ins, JUTCallBack_CreateNewItemProc_Err);
			
			ret = TFSTransactedItem_CreateNewItem(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == -1);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(Not TFSTransactedItem_SetCreateNewItemProc)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSTransactedItem_CreateNewItem(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_DeleteOldItem(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Normal Callback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetDeleteOldItemProc(ins, JUTCallBack_DeleteOldItemProc);
			
			ret = TFSTransactedItem_DeleteOldItem(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_DeleteOldItemProc);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(Illegal Callback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetDeleteOldItemProc(ins, JUTCallBack_DeleteOldItemProc_Err);
			
			ret = TFSTransactedItem_DeleteOldItem(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == -1);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(Not TFSTransactedItem_SetCreateNewItemProc)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSTransactedItem_DeleteOldItem(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_Rollback(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Normal Callback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetRollbackProc(ins, JUTCallBack_RollbackProc);
			
			ret = TFSTransactedItem_Rollback(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_RollbackProc);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(Illegal Callback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetRollbackProc(ins, JUTCallBack_RollbackProc_Err);
			
			ret = TFSTransactedItem_Rollback(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == -1);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(Not TFSTransactedItem_SetCreateNewItemProc)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSTransactedItem_Rollback(ins, FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedItem_DetermineItemName(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Item1 not exist Item2 exist)");
		{
			TFSTransactedItem_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTStub_FSTransactedItem_ExistProc);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedItem_Lock(ins);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fNewItemName, FSTRANSACTEDITEM_WORK_ITEM_NAME_1) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fOldItemName, FSTRANSACTEDITEM_WORK_ITEM_NAME_2) != slim_false);
			TFSTransactedItem_Unlock(ins);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Item1 not exist Item2 not exist)");
		{
			TFSTransactedItem_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTStub_FSTransactedItem_ExistProc);
			
			test_param.fFilePeerCallCount = 3;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedItem_Lock(ins);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fNewItemName, FSTRANSACTEDITEM_WORK_ITEM_NAME_1) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fOldItemName, FSTRANSACTEDITEM_WORK_ITEM_NAME_2) != slim_false);
			TFSTransactedItem_Unlock(ins);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Item1 exist Item2 Munot exist)");
		{
			TFSTransactedItem_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTStub_FSTransactedItem_ExistProc);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedItem_Lock(ins);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fNewItemName, FSTRANSACTEDITEM_WORK_ITEM_NAME_2) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fOldItemName, FSTRANSACTEDITEM_WORK_ITEM_NAME_1) != slim_false);
			TFSTransactedItem_Unlock(ins);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(Not TFSTransactedItem_SetExistProc)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(Item1 exist Item2 exist)");
		{
			TFSTransactedItem_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTStub_FSTransactedItem_ExistProc);
			
			test_param.fFilePeerCallCount = -2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_EXIST);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(TFSTransactedItem_DetermineItemName called it)");
		{
			TFSTransactedItem_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTStub_FSTransactedItem_ExistProc);
			
			test_param.fFilePeerCallCount = 10;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(AMSFSUtil_CreateFileNamePair Error)");
		{
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			slim_char *f;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = (TFSTransactedItem)fs_handle_alloc(sizeof(iTFSTransactedItem));
			SLIM_ASSERT(ins != slim_nil);
			iself =  TFSTransactedItem_Lock(ins);
			iself->fNewItemName = slim_nil;
			iself->fOldItemName = slim_nil;
			f = SLIM_T("");
			iself->fItemName = String_NewCS(f);
			TFSTransactedItem_Unlock(ins);
			
			TFSTransaction_AddItem(tra, ins);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(Item1 exist Chek Error)");
		{
			TFSTransactedItem_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTStub_FSTransactedItem_ExistProc_Err);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			SLIM_ASSERT(ret == -1);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(Item2 Exsit Chek Error)");
		{
			TFSTransactedItem_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			TFSTransactedItem_SetExistProc(ins, JUTStub_FSTransactedItem_ExistProc_Err);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			ret = TFSTransactedItem_DetermineItemName(ins);
			SLIM_ASSERT(ret == -1);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_NewItemName(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			TString item_name;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			iself = TFSTransactedItem_Lock(ins);
			iself->fOldItemName = String_NewCS(FSTRANSACTEDITEM_WORK_ITEM_NAME_2);
			SLIM_ASSERT(iself->fOldItemName != slim_nil);
			iself->fNewItemName = String_NewCS(FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			SLIM_ASSERT(iself->fNewItemName != slim_nil);
			TFSTransactedItem_Unlock(ins);
			
			item_name = TFSTransactedItem_NewItemName(ins);
			
			JLTUNIT_ASSERT(TString_EqualCS(item_name, FSTRANSACTEDITEM_WORK_ITEM_NAME_1) != slim_false);
			iself = TFSTransactedItem_Lock(ins);
			JLTUNIT_ASSERT(TString_EqualTS(iself->fNewItemName, item_name) != slim_false);
			TFSTransactedItem_Unlock(ins);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(ItemName Not Found)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			TString item_name;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			item_name = TFSTransactedItem_NewItemName(ins);
			
			JLTUNIT_ASSERT(item_name == slim_nil);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransactedItem_OldItemName(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			iTFSTransactedItem *iself;
			TString item_name;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			iself = TFSTransactedItem_Lock(ins);
			iself->fOldItemName = String_NewCS(FSTRANSACTEDITEM_WORK_ITEM_NAME_2);
			SLIM_ASSERT(iself->fOldItemName != slim_nil);
			iself->fNewItemName = String_NewCS(FSTRANSACTEDITEM_WORK_ITEM_NAME_1);
			SLIM_ASSERT(iself->fNewItemName != slim_nil);
			TFSTransactedItem_Unlock(ins);
			
			item_name = TFSTransactedItem_OldItemName(ins);
			
			JLTUNIT_ASSERT(TString_EqualCS(item_name, FSTRANSACTEDITEM_WORK_ITEM_NAME_2) != slim_false);
			iself = TFSTransactedItem_Lock(ins);
			JLTUNIT_ASSERT(TString_EqualTS(iself->fOldItemName, item_name) != slim_false);
			TFSTransactedItem_Unlock(ins);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(ItemName Not Found)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem ins;
			TString item_name;
			
			tra = JUTUtil_FSTransactedItem_Create_Transaction(&lock_f, &lock_b);
			ins = FSTransactedItem_New(tra, FSTRANSACTEDITEM_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(ins != slim_nil);
			
			item_name = TFSTransactedItem_OldItemName(ins);
			
			JLTUNIT_ASSERT(item_name == slim_nil);
			
			TFSTransactedItem_Delete(ins);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
fstransacteditem_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_New);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_Delete",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_Delete);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_SetExistProc",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_SetExistProc);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_SetCreateNewItemProc",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_SetCreateNewItemProc);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_SetDeleteOldItemProc",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_SetDeleteOldItemProc);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_SetRollbackProc",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_SetRollbackProc);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_Exist",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_Exist);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_CreateNewItem",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_CreateNewItem);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_DeleteOldItem",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_DeleteOldItem);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_Rollback",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_Rollback);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "TFSTransactedItem_DetermineItemName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedItem_DetermineItemName);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_NewItemName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_NewItemName);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedItem", "FSTransactedItem_OldItemName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedItem_OldItemName);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
