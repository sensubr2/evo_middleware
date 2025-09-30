/*
 * fstransaction_test.c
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
#include <slim/private/libamsfs/fstransaction_p.h>
#include <slim/private/libamsfs/fsslimstream_p.h>
#include <slim/private/libamsfs/fsfile_p.h>
#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/private/libamsfs/fstransactedfile_p.h>
#include <slim/private/libamsfs/fstransacteditem_p.h>
#include <slim/private/libamsfs/fsmirroredfile_p.h>
#include <unittest/amsfstest/amsfstest.h>


#define FSTRANSACTION_WORK_PREFIX "FSTransaction"
#define FSTRANSACTION_WORK_FILE_NAME "data.txt"
#define FSTRANSACTION_WORK_FILE_NAME_1 "data1.txt"
#define FSTRANSACTION_WORK_FILE_NAME_2 "data2.txt"
#define FSTRANSACTION_WORK_ITEM_NAME "data.dat"
#define FSTRANSACTION_WORK_ITEM_NAME_1 "data1.dat"
#define FSTRANSACTION_WORK_ITEM_NAME_2 "data2.dat"
#define FSTRANSACTION_WORK_LOCK_FILE_F "LockFile.F"
#define FSTRANSACTION_WORK_LOCK_FILE_B "LockFile.B"
#define FSTRANSACTION_WORK_FILE_1_TXT AMSFS_WORK_DIR_PATH FSTRANSACTION_WORK_PREFIX FSTRANSACTION_WORK_FILE_NAME_1
#define FSTRANSACTION_WORK_FILE_2_TXT AMSFS_WORK_DIR_PATH FSTRANSACTION_WORK_PREFIX FSTRANSACTION_WORK_FILE_NAME_2
#define FSTRANSACTION_WORK_ITEM_1_TXT AMSFS_WORK_DIR_PATH FSTRANSACTION_WORK_PREFIX FSTRANSACTION_WORK_ITEM_NAME_1
#define FSTRANSACTION_WORK_ITEM_2_TXT AMSFS_WORK_DIR_PATH FSTRANSACTION_WORK_PREFIX FSTRANSACTION_WORK_ITEM_NAME_2
#define FSTRANSACTION_WORK_LOCK_FILE_F_TXT AMSFS_WORK_DIR_PATH FSTRANSACTION_WORK_PREFIX FSTRANSACTION_WORK_LOCK_FILE_F
#define FSTRANSACTION_WORK_LOCK_FILE_B_TXT AMSFS_WORK_DIR_PATH FSTRANSACTION_WORK_PREFIX FSTRANSACTION_WORK_LOCK_FILE_B
#define FSTRANSACTION_LOCK_FILE_CHECK_1 "Fdata1.txt\nEND!"
#define FSTRANSACTION_LOCK_FILE_CHECK_2 "Idata1.dat\nEND!"
#define FSTRANSACTION_LOCK_FILE_CHECK_3 "Fdata1.txt\nIdata1.dat\nEND!"
#define FSTRANSACTION_LOCK_FILE_CHECK_4 "Fdata2.txt\nIdata2.dat\nEND!"
#define FSTRANSACTION_LOCK_FILE_CHECK_5 "Idata2.dat\nFdata1.txt\nFdata2.txt\nEND!\nEND!"

#define FSTRANSACTION_WORK_COMP "abcdefghijklmnopqrstuvwxyz"

typedef struct {
	slim_int fFilePeerCallCount;
} TFSTransaction_TestParam;

static void
JUTUtil_FSTransaction_FileCreate(slim_char *in_filename, slim_char *in_content)
{
	slim_int desc, ret, len;
	
	len = slim_strlen(in_content);
	desc = slimFileOpenPeer(in_filename, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE);
	SLIM_ASSERT(desc >= 0);
	ret = slimFileWritePeer(desc, in_content, len);
	SLIM_ASSERT(ret == len);
	slimFileClosePeer(desc);
}

static TFSTransaction
JUTUtil_FSTransaction_CreateTransaction(TFSFile *out_lock_f, TFSFile *out_lock_b)
{
	TFSTransaction tra;
	slim_int ret;
	
	*out_lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
	SLIM_ASSERT(out_lock_f != slim_nil);
	ret = TFSFile_SetFileName(*out_lock_f, FSTRANSACTION_WORK_LOCK_FILE_F);
	SLIM_ASSERT(ret == SLIM_E_OK);
	*out_lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
	SLIM_ASSERT(out_lock_b != slim_nil);
	ret = TFSFile_SetFileName(*out_lock_b, FSTRANSACTION_WORK_LOCK_FILE_B);
	SLIM_ASSERT(ret == SLIM_E_OK);
			
	tra = FSTransaction_New(*out_lock_f, *out_lock_b);
	SLIM_ASSERT(tra != slim_nil);
			
	return tra;
}

static TFSFile
JUTUtil_FSTransaction_CreateTransactedFile(TFSTransaction in_tra)
{
	TFSFile file, tmpf;
	
	tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
	SLIM_ASSERT(tmpf != slim_nil);
	file = tmpf;
	
	tmpf = (TFSFile)FSTransactedFile_New(file, in_tra);
	SLIM_ASSERT(tmpf != slim_nil);

	return tmpf;
}

static TFSTransactedFile
JUTUtil_FSTransaction_CreateTransactedFile2(slim_char *in_filename)
{
	TFSTransactedFile file;
	iTFSTransactedFile *ifile;
	
	file = (TFSTransactedFile)fs_handle_alloc(sizeof(iTFSTransactedFile));
	SLIM_ASSERT(file != slim_nil);
	ifile = TFSTransactedFile_Lock(file);
	ifile->fFileName = String_NewCS(in_filename);
	SLIM_ASSERT(ifile->fFileName != slim_nil);
	TFSTransactedFile_Unlock(file);
	
	return file;
}

static TFSTransactedItem
JUTUtil_FSTransaction_CreateTransactedItem(slim_char *in_itemname)
{
	TFSTransactedItem item;
	iTFSTransactedItem *iitem;
	
	item = (TFSTransactedItem)fs_handle_alloc(sizeof(iTFSTransactedItem));
	SLIM_ASSERT(item != slim_nil);
	iitem = TFSTransactedItem_Lock(item);
	iitem->fItemName = String_NewCS(in_itemname);
	SLIM_ASSERT(iitem->fItemName != slim_nil);
	TFSTransactedItem_Unlock(item);
	
	return item;
}

/* CallBack Functions */
static slim_int
JUTCallBack_ExistProc(slim_opaque in_context, const slim_char *in_itemname)
{
	SLIM_ASSERT(in_context == slim_nil);
	SLIM_ASSERT((slim_strcmp((slim_char *)in_itemname, FSTRANSACTION_WORK_ITEM_NAME_1) == 0) ||
	            (slim_strcmp((slim_char *)in_itemname, FSTRANSACTION_WORK_ITEM_NAME_2) == 0));
	return 0;
}

static slim_int
JUTCallBack_CreateNewItemProc(slim_opaque in_context, const slim_char *in_itemname)
{
	SLIM_ASSERT(in_context == slim_nil);
	SLIM_ASSERT(slim_strcmp((slim_char *)in_itemname, FSTRANSACTION_WORK_ITEM_NAME_1) == 0);
	
	return 0;
}

static slim_int
JUTCallBack_CreateNewItemProcError(slim_opaque in_context, const slim_char *in_itemname)
{
	return -1;
}

static slim_int
JUTCallBack_RollbackProc(slim_opaque in_context, const slim_char *in_itemname)
{
	SLIM_ASSERT(in_context == slim_nil);
	SLIM_ASSERT(slim_strcmp((slim_char *)in_itemname, FSTRANSACTION_WORK_ITEM_NAME_1) == 0);
	slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
	
	return 0;
}

static slim_int
JUTCallBack_RollbackProcError(slim_opaque in_context, const slim_char *in_itemname)
{
	return -1;
}

static slim_int
JUTCallBack_DeleteOldItemProc(slim_opaque in_context, const slim_char *in_itemname)
{
	SLIM_ASSERT(in_context == slim_nil);
	SLIM_ASSERT(slim_strcmp((slim_char *)in_itemname, FSTRANSACTION_WORK_ITEM_NAME_2) == 0);
	slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_2_TXT);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_DeleteOldItemProcError(slim_opaque in_context, const slim_char *in_itemname)
{
	return -1;
}

static slim_int
JUTCallBack_TFSStreamCloseError(TFSStream stream)
{
	iTFSSLIMStream *isteram;
	
	isteram = TFSSLIMStream_Lock(stream);
	FS_slimFileClosePeer(isteram->fDesc);
	TFSSLIMStream_Unlock(stream);
	
	return -1;
}

/* Stub Functions */
static slim_int
JUTStub_FileOpenPeerError(slim_char *in_fname, slim_int in_flag)
{
	return -1;
}

static slim_int
JUTStub_FileReadPeerError(slim_int in_desc, void *out_buf, slim_int in_len)
{
	return -1;
}

static slim_int
JUTStub_FileWritePeer(slim_int in_desc, void *in_buf, slim_int in_len)
{
	slim_int len;
	if (4 < in_len ) {
		len = 4;
	} else {
		len = in_len;
	}
	
	return slimFileWritePeer(in_desc, in_buf, len);
}

static slim_int
JUTStub_FileWritePeerError(slim_int in_desc, void *in_buf, slim_int in_len)
{
	TFSTransaction_TestParam *test_param;
	
	test_param = (TFSTransaction_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount > 0) {
		return slimFileWritePeer(in_desc, in_buf, in_len);
	}
	
	return -1;
}

static slim_int
JUTStub_FileReadPeer(slim_int in_desc, void *out_buf, slim_int in_len)
{
	return slimFileReadPeer(in_desc, out_buf, 3);
}

static slim_int
JUTStub_FileDeletePeerError(slim_char *in_fname)
{
	TFSTransaction_TestParam *test_param;
	
	test_param = (TFSTransaction_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	
	if (test_param->fFilePeerCallCount >= 1) {
		return slimFileDeletePeer(in_fname);
	}
	
	return -1;
	
}

static slim_int
JUTStub_TFSTransactedItem_RollbackProc(slim_opaque in_context, const slim_char *in_itemname, slim_int in_recover_type)
{
	slim_int ret_code;
	
	ret_code = SLIM_E_OK;
	if (in_recover_type == FS_TRANSACTED_ITEM_ROLLFORWARD) {
		slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
	} else if (in_recover_type ==  FS_TRANSACTED_ITEM_ROLLBACK) {
		slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_2_TXT);
	} else {
		ret_code = -1;
	}
	return ret_code;
}

static slim_int
JUTStub_SLIMFileRead(TFSStream stream, void *out_buf, slim_int in_len)
{
	TFSTransaction_TestParam *test_param;
	slim_int desc;
	iTFSSLIMStream *istream;
	
	test_param = (TFSTransaction_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	
	if (test_param->fFilePeerCallCount < 0) {
		istream = TFSSLIMStream_Lock(stream);
		desc = istream->fDesc;
		TFSSLIMStream_Unlock(stream);
		
		return slimFileReadPeer(desc, out_buf, in_len);
	}
	
	return SLIM_E_WOULDBLOCK;
}

static slim_int
JUTStub_FSOpenReeadWB(TFSFile file, slim_int in_mode, TFSStream *out_stream)
{
	iTFSSLIMStream *istream;
	iTFSSLIMFile *ifile;
	slim_int desc;
	
	ifile = TFSSLIMFile_Lock(file);
	SLIM_ASSERT(ifile->fFilepath != slim_nil);
	desc = FS_slimFileOpenPeer(TString_Lock(ifile->fFilepath), SLIM_STREAM_READ);
	SLIM_ASSERT(desc >= 0);
	TString_Unlock(ifile->fFilepath);
	TFSSLIMFile_Unlock(file);
	
	*out_stream = (TFSStream)FSSLIMStream_New(desc, in_mode);
	SLIM_ASSERT(out_stream != slim_nil);
	
	istream = TFSSLIMStream_Lock(*out_stream);
	istream->fBase.fVTable.fRead = JUTStub_SLIMFileRead;
	TFSSLIMStream_Unlock(*out_stream);
	
	return SLIM_E_OK;
}

static slim_int
JUTStub_FSOpenReeadCloseError(TFSFile file, slim_int in_mode, TFSStream *out_stream)
{
	iTFSSLIMStream *istream;
	iTFSSLIMFile *ifile;
	slim_int desc, open_mode;;
	
	if (in_mode == FS_OPENMODE_READ) {
		open_mode = SLIM_STREAM_READ;
	} else {
		open_mode = SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE;
	}
	
	ifile = TFSSLIMFile_Lock(file);
	SLIM_ASSERT(ifile->fFilepath != slim_nil);
	desc = FS_slimFileOpenPeer(TString_Lock(ifile->fFilepath),  open_mode);
	SLIM_ASSERT(desc >= 0);
	TString_Unlock(ifile->fFilepath);
	TFSSLIMFile_Unlock(file);
	
	*out_stream = (TFSStream)FSSLIMStream_New(desc, in_mode);
	SLIM_ASSERT(out_stream != slim_nil);
	
	istream = TFSSLIMStream_Lock(*out_stream);
	istream->fBase.fVTable.fClose = JUTCallBack_TFSStreamCloseError;
	TFSSLIMStream_Unlock(*out_stream);
	
	return SLIM_E_OK;
}


static void
TJUTSuite_FSTransaction_New(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction ins;
			TFSFile lock_f, lock_b;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			
			ins = FSTransaction_New(lock_f, lock_b);
			JLTUNIT_ASSERT(ins != slim_nil);

			TFSTransaction_Delete(ins);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(The argument is illegal（in_lock_file_f=slim_nil) )");
		{
			TFSTransaction ins;
			TFSFile lock_f, lock_b;
			
			lock_f = slim_nil;
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			
			ins = FSTransaction_New(lock_f, lock_b);
			JLTUNIT_ASSERT(ins == slim_nil);
			
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(The argument is illegal（in_lock_file_b=slim_nil) )");
		{
			TFSTransaction ins;
			TFSFile lock_f, lock_b;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			lock_b = slim_nil;
			
			ins = FSTransaction_New(lock_f, lock_b);
			JLTUNIT_ASSERT(ins == slim_nil);
			
			TFSFile_Delete(lock_f);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(Memory shortage（TFSTransaction）)");
		{
			TFSTransaction ins;
			TFSFile lock_f, lock_b;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ins = FSTransaction_New(lock_f, lock_b);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			JLTUNIT_ASSERT(ins == slim_nil);
			
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(manual test)");
		{
			TFSTransaction ins;
			TFSFile lock_f, lock_b;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			
			ins = FSTransaction_New(lock_f, lock_b);

			TFSTransaction_Delete(ins);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_Delete(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction ins;
			TFSFile lock_f, lock_b;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			
			ins = FSTransaction_New(lock_f, lock_b);
			SLIM_ASSERT(ins != slim_nil);

			TFSTransaction_Delete(ins);
			
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction ins;
			iTFSTransaction *iself;
			TFSFile lock_f, lock_b;
			TFSTransactionMember tran_list;
			slim_pix pix;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			
			ins = FSTransaction_New(lock_f, lock_b);
			SLIM_ASSERT(ins != slim_nil);
			iself = TFSTransaction_Lock(ins);
			pix = TSpecList_Append(&iself->fMemberList, &tran_list);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			TFSTransaction_Unlock(ins);
			
			TFSTransaction_Delete(ins);
			
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_ReadBegin(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Transaction Sets TransactedFile)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			iTFSTransactedFile *itrafile;
			TFSFile lock_f, lock_b, file;
			TFSTransactionMember list;
			slim_int ret;
			slim_pix w_pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_READBEGAN);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			itrafile = TFSTransactedFile_Lock(list.u.fTransactedFile);
			JLTUNIT_ASSERT(TString_EqualCS(itrafile->fFileName, FSTRANSACTION_WORK_FILE_NAME) != slim_false);
			TFSTransactedFile_Unlock(list.u.fTransactedFile);
			
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Transaction Sets TransactedItem)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedItem item;
			iTFSTransactedItem *itraitem;
			TFSTransactionMember list;
			TFSFile lock_f, lock_b;
			slim_int ret;
			slim_pix w_pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_READBEGAN);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			itraitem = TFSTransactedItem_Lock(list.u.fTransactedItem);
			JLTUNIT_ASSERT(TString_EqualCS(itraitem->fItemName, FSTRANSACTION_WORK_ITEM_NAME) != slim_false);
			TFSTransactedItem_Unlock(list.u.fTransactedFile);
			TFSTransaction_Unlock(tra);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Transaction Sets TransactedFile and TransactedItem)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			iTFSTransactedFile *itrafile;
			TFSTransactedItem item;
			iTFSTransactedItem *itraitem;
			TFSFile lock_f, lock_b, file;
			TFSTransactionMember list;
			slim_int ret;
			slim_pix w_pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_READBEGAN);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 2);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			while (w_pix != slim_pix_nil) {
				TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
				
				if (list.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
					itrafile = TFSTransactedFile_Lock(list.u.fTransactedFile);
					JLTUNIT_ASSERT(TString_EqualCS(itrafile->fFileName, FSTRANSACTION_WORK_FILE_NAME) != slim_false);
					TFSTransactedFile_Unlock(list.u.fTransactedFile);
				} else {
					SLIM_ASSERT(list.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
					
					itraitem = TFSTransactedItem_Lock(list.u.fTransactedItem);
					JLTUNIT_ASSERT(TString_EqualCS(itraitem->fItemName, FSTRANSACTION_WORK_ITEM_NAME) != slim_false);
					TFSTransactedItem_Unlock(list.u.fTransactedFile);
				}
				w_pix = TSpecList_Next(&itra->fMemberList, w_pix);
			}
			
			TFSTransaction_Unlock(tra);
			TFSTransactedItem_Delete(item);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(TFSTransaction_ReadBegin Two Call )");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_ReadBegin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSTransaction_Begin After it executes it TFSTransaction_ReadBegin )");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(TFSTransaction_Commit After it executes it TFSTransaction_ReadBegin )");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSTransaction_Commit(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(TFSTransactedFile_FileNameFixation Error(Not TFSFile_SetFileName))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(TFSTransactedItem_ItemNameFixation Error(Not TFSTransactedItem_SetExistProc))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem item;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(Lock FileB exist)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(Lock FileF exist)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_ReadBegin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_Begin(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Transaction Sets TransactedFile)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b, file;
			iTFSTransactedFile *itrafile;
			TFSTransactionMember list;
			slim_int ret;
			slim_pix w_pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_BEGAN);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			itrafile = TFSTransactedFile_Lock(list.u.fTransactedFile);
			JLTUNIT_ASSERT(TString_EqualCS(itrafile->fFileName, FSTRANSACTION_WORK_FILE_NAME) != slim_false);
			TFSTransactedFile_Unlock(list.u.fTransactedFile);
			TFSTransaction_Unlock(tra);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) >= 0);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Transaction Sets TransactedItem)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedItem item;
			iTFSTransactedItem *itraitem;
			TFSTransactionMember list;
			TFSFile lock_f, lock_b;
			slim_int ret;
			slim_pix w_pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_BEGAN);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			itraitem = TFSTransactedItem_Lock(list.u.fTransactedItem);
			JLTUNIT_ASSERT(TString_EqualCS(itraitem->fItemName, FSTRANSACTION_WORK_ITEM_NAME) != slim_false);
			TFSTransactedItem_Unlock(list.u.fTransactedFile);
			TFSTransaction_Unlock(tra);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) >= 0);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Transaction Sets TransactedFile and TransactedItem)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			iTFSTransactedFile *itrafile;
			TFSTransactedItem item;
			iTFSTransactedItem *itraitem;
			TFSFile lock_f, lock_b, file;
			TFSTransactionMember list;
			slim_int ret;
			slim_pix w_pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			
			ret = TFSTransaction_ReadBegin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_BEGAN);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 2);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			while (w_pix != slim_pix_nil) {
				TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
				
				if (list.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
					itrafile = TFSTransactedFile_Lock(list.u.fTransactedFile);
					JLTUNIT_ASSERT(TString_EqualCS(itrafile->fFileName, FSTRANSACTION_WORK_FILE_NAME) != slim_false);
					TFSTransactedFile_Unlock(list.u.fTransactedFile);
				} else {
					SLIM_ASSERT(list.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
					itraitem = TFSTransactedItem_Lock(list.u.fTransactedItem);
					JLTUNIT_ASSERT(TString_EqualCS(itraitem->fItemName, FSTRANSACTION_WORK_ITEM_NAME) != slim_false);
					TFSTransactedItem_Unlock(list.u.fTransactedFile);
				}
				w_pix = TSpecList_Next(&itra->fMemberList, w_pix);
			}
			
			TFSTransaction_Unlock(tra);
			TFSTransactedItem_Delete(item);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case4(Transaction Sets TransactedFile and TransactedItem(Not TFSTransaction_ReadBegin))");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			iTFSTransactedFile *itrafile;
			TFSTransactedItem item;
			iTFSTransactedItem *itraitem;
			TFSFile lock_f, lock_b, file;
			TFSTransactionMember list;
			slim_int ret;
			slim_pix w_pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_BEGAN);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 2);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			while (w_pix != slim_pix_nil) {
				TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
				
				if (list.fMembrType == FS_TRANSACTION_TRANSACTEDFILE) {
					itrafile = TFSTransactedFile_Lock(list.u.fTransactedFile);
					JLTUNIT_ASSERT(TString_EqualCS(itrafile->fFileName, FSTRANSACTION_WORK_FILE_NAME) != slim_false);
					TFSTransactedFile_Unlock(list.u.fTransactedFile);
				} else {
					SLIM_ASSERT(list.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
					itraitem = TFSTransactedItem_Lock(list.u.fTransactedItem);
					JLTUNIT_ASSERT(TString_EqualCS(itraitem->fItemName, FSTRANSACTION_WORK_ITEM_NAME) != slim_false);
					TFSTransactedItem_Unlock(list.u.fTransactedFile);
				}
				w_pix = TSpecList_Next(&itra->fMemberList, w_pix);
			}
			
			TFSTransaction_Unlock(tra);
			TFSTransactedItem_Delete(item);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(The file that participates in the transaction is set and the file name is not)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSTransactedItem_ItemNameFixation Error(Not TFSTransactedItem_SetExistProc))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem item;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(Lock File Write Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FileWritePeerError;
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(TFSTransaction_Begin After it executes it TFSTransaction_Begin )");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(TFSTransaction_Commit After it executes it TFSTransaction_Begin )");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSTransaction_Commit(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(Lock FileB exist)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(Lock FileF exist)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8(manual test)");
		{
			TFSTransaction tra;
			TFSTransactedItem item;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			
			ret = TFSTransaction_Begin(tra);
			
			TFSTransactedItem_Delete(item);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
TJUTSuite_TFSTransaction_Commit(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Transaction Sets TransactedFile)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_END);
			TFSTransaction_Unlock(tra);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) > 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) == -1);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TFSFile_Exist(itra->fLockFileF) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Transaction Sets TransactedItem)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedItem item;
			iTFSTransactedItem *itraitem;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProc);
			
			itraitem = TFSTransactedItem_Lock(item);
			SLIM_ASSERT(itraitem->fItemTbl.fExistProc == JUTCallBack_ExistProc);
			SLIM_ASSERT(itraitem->fItemTbl.fDeleteOldItemProc == JUTCallBack_DeleteOldItemProc);
			SLIM_ASSERT(itraitem->fItemTbl.fCreateNewItemProc == JUTCallBack_CreateNewItemProc);
			TFSTransactedItem_Unlock(item);
			
			ret = TFSTransaction_Begin(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_END);
			TFSTransaction_Unlock(tra);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) == -1);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case3(Transaction Sets TransactedFile and TransactedItem)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b, file;
			TFSTransactedItem item;
			iTFSTransactedItem *itraitem;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProc);
			
			itraitem = TFSTransactedItem_Lock(item);
			SLIM_ASSERT(itraitem->fItemTbl.fExistProc == JUTCallBack_ExistProc);
			SLIM_ASSERT(itraitem->fItemTbl.fDeleteOldItemProc == JUTCallBack_DeleteOldItemProc);
			SLIM_ASSERT(itraitem->fItemTbl.fCreateNewItemProc == JUTCallBack_CreateNewItemProc);
			TFSTransactedItem_Unlock(item);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_END);
			TFSTransaction_Unlock(tra);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) > 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) == -1);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) == -1);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TFSFile_Exist(itra->fLockFileF) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(DeleteFile NotFile)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_END);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(DeleteFile's NotFile)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b, file1, file2;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file1 = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file1, FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(ret == SLIM_E_OK);
			file2 = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file2, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_END);
			TFSTransaction_Unlock(tra);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) == -1);
			
			TFSFile_Delete(file1);
			TFSFile_Delete(file2);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(TFSTransaction_New After it executes it TFSTransaction_Commit)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case2(TFSTransaction_ReadBegin After it executes it TFSTransaction_Commit)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			TFSTransaction_ReadBegin(tra);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(TFSTransaction_Commit Call twice)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			TFSTransaction_Begin(tra);
			ret = TFSTransaction_Commit(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case4(LockFileB Write Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FileWritePeerError;
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT) == 0);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case5(LockFileF Delete Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) >= 0);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case6(LockFileB Delete Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			test_param.fFilePeerCallCount = 3;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT) >= 0);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(TFSTransactedFile_OldFileName == slim_nil)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b, file;
			TFSTransactedItem item;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProc);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8(TFSTransactedItem_NewItemName == slim_nil)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem item;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProc);
			
			itra = TFSTransaction_Lock(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlock(tra);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case9(TFSTransactedItem_CreateNewItem Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem item;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProcError);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == -1);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case10(TFSTransactedItem_OldItemName == slim_nil)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem item;
			iTFSTransactedItem *itraitem;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProc);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			itraitem = TFSTransactedItem_Lock(item);
			itraitem->fNewItemName = String_NewCS(FSTRANSACTION_WORK_ITEM_NAME_1);
			SLIM_ASSERT(itraitem->fNewItemName != slim_nil);
			itraitem->fOldItemName = slim_nil;
			TFSTransactedItem_Unlock(item);
			
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case11(TFSTransactedFile_DeleteOldFile Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			TFSTransactedItem item;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProc);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;
			
			TFSFile_Delete(file);
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case12(TFSTransactedItem_DeleteOldItemProc Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem item;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProcError);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProc);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);

			ret = TFSTransaction_Commit(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case13(manual test)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			TFSTransactedItem item;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetDeleteOldItemProc(item, JUTCallBack_DeleteOldItemProc);
			TFSTransactedItem_SetCreateNewItemProc(item, JUTCallBack_CreateNewItemProc);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			
			ret = TFSTransaction_Commit(tra);
			
			TFSFile_Delete(file);
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_Rollback(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Transaction Sets TransactedFile)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_END);
			TFSTransaction_Unlock(tra);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) > 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) == -1);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TFSFile_Exist(itra->fLockFileF) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Transaction Sets TransactedItem)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedItem item;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetRollbackProc(item, JUTCallBack_RollbackProc);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_END);
			TFSTransaction_Unlock(tra);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TFSFile_Exist(itra->fLockFileF) == 0);
			TFSTransaction_Unlock(tra);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) == -1);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Transaction Sets TransactedFile And TransactedItem)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedItem item1, item2;
			TFSFile lock_f, lock_b, file1, file2;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file1 = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file1, FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item1 = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item1 != slim_nil);
			TFSTransactedItem_SetExistProc(item1, JUTCallBack_ExistProc);
			TFSTransactedItem_SetRollbackProc(item1, JUTCallBack_RollbackProc);
			
			file2 = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file2, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			item2 = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item2 != slim_nil);
			TFSTransactedItem_SetExistProc(item2, JUTCallBack_ExistProc);
			TFSTransactedItem_SetRollbackProc(item2, JUTCallBack_RollbackProc);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) > 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) == -1);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) == -1);
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TFSFile_Exist(itra->fLockFileF) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSTransactedItem_Delete(item1);
			TFSTransactedItem_Delete(item2);
			TFSFile_Delete(file1);
			TFSFile_Delete(file2);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(Commit error to Rollback)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FileWritePeerError;
			ret = TFSTransaction_Commit(tra);
			SLIM_ASSERT(ret == SLIM_FS_E_WRITE);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(itra->fTranState == FS_TRANSACTION_END);
			TFSTransaction_Unlock(tra);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) == -1);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT) == -1);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) > 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) == -1);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TFSFile_Exist(itra->fLockFileF) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(TFSTransaction_New After it executes it TFSTransaction_Rollback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSTransaction_ReadBegin After it executes it TFSTransaction_Rollback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_ReadBegin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(TFSTransaction_Rollback After it executes it TFSTransaction_Rollback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Rollback(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(TFSTransaction_Commit After it executes it TFSTransaction_Rollback)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSTransaction_Commit(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(Not Lock FileF)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(New File Delete Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = TFSTransaction_Rollback(tra);
			SLIM_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;

			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			TFSFile_Delete(file);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(New Item Delete Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactedItem item;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetRollbackProc(item, JUTCallBack_RollbackProcError);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8(LockFileB Exist Error)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			ret = TFSFile_SetFileName(lock_f, FSTRANSACTION_WORK_LOCK_FILE_F);
			SLIM_ASSERT(ret == SLIM_E_OK);
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			
			tra = FSTransaction_New(lock_f, lock_b);
			SLIM_ASSERT(tra != slim_nil);

			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_WORK_COMP);

			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
	
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
	
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case9(LockFileB Delete Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_WORK_COMP);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = TFSTransaction_Rollback(tra);
			SLIM_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;

			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			TFSFile_Delete(file);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case10(LockFileF Delete Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransaction_CreateTransactedFile(tra);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(tra);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = TFSTransaction_Rollback(tra);
			SLIM_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;

			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			TFSFile_Delete(file);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case11(TFSTransactedFile_DeleteNewFile == slim_nil)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedItem item;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			item = FSTransactedItem_New(tra, FSTRANSACTION_WORK_ITEM_NAME, slim_nil);
			SLIM_ASSERT(item != slim_nil);
			TFSTransactedItem_SetExistProc(item, JUTCallBack_ExistProc);
			TFSTransactedItem_SetRollbackProc(item, JUTCallBack_RollbackProc);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_WORK_COMP);
			
			ret = TFSTransaction_Rollback(tra);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSTransactedItem_Delete(item);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_LockFileWrite(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(FileName in LockFile)");
		{
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			slim_int ret, desc, num;
			slim_char *buf;
			slim_bool bret;
			slim_pix pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			num = slim_strlen(FSTRANSACTION_LOCK_FILE_CHECK_1);
			desc = slimFileOpenPeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			buf = fs_memory_alloc(num + 1);
			SLIM_ASSERT(buf != slim_nil);
			slim_memset(buf, 0x00, num + 1);
			slimFileReadPeer(desc, buf, num);
			
			JLTUNIT_ASSERT(slim_strcmp(buf, FSTRANSACTION_LOCK_FILE_CHECK_1) == 0);
			
			TString_Delete(recover.fName);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			fs_memory_free(buf);
			slimFileClosePeer(desc);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(ItemName in LockFile)");
		{
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			slim_int ret, desc, num;
			slim_char *buf;
			slim_bool bret;
			slim_pix pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_ITEM_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			num = slim_strlen(FSTRANSACTION_LOCK_FILE_CHECK_2);
			desc = slimFileOpenPeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			buf = fs_memory_alloc(num + 1);
			SLIM_ASSERT(buf != slim_nil);
			slim_memset(buf, 0x00, num + 1);
			slimFileReadPeer(desc, buf, num);
			
			JLTUNIT_ASSERT(slim_strcmp(buf, FSTRANSACTION_LOCK_FILE_CHECK_2) == 0);
			
			TString_Delete(recover.fName);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			fs_memory_free(buf);
			slimFileClosePeer(desc);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(FileName And ItemName in LockFile)");
		{
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			slim_int ret, desc, num;
			slim_char *buf;
			TString file, item;
			slim_bool bret;
			slim_pix pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			file = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(file != slim_nil);
			item = String_NewCS(FSTRANSACTION_WORK_ITEM_NAME_1);
			SLIM_ASSERT(item != slim_nil);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = file;
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			recover.fName = item;
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			num = slim_strlen(FSTRANSACTION_LOCK_FILE_CHECK_3);
			desc = slimFileOpenPeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			buf = fs_memory_alloc(num + 1);
			SLIM_ASSERT(buf != slim_nil);
			slim_memset(buf, 0x00, num + 1);
			slimFileReadPeer(desc, buf, num);
			
			JLTUNIT_ASSERT(slim_strcmp(buf, FSTRANSACTION_LOCK_FILE_CHECK_3) == 0);
			
			TString_Delete(file);
			TString_Delete(item);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			fs_memory_free(buf);
			slimFileClosePeer(desc);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(Division writing)");
		{
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			slim_int ret, desc, num;
			slim_char *buf;
			TString file, item;
			slim_bool bret;
			slim_pix  pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			file = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(file != slim_nil);
			item = String_NewCS(FSTRANSACTION_WORK_ITEM_NAME_1);
			SLIM_ASSERT(item != slim_nil);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = file;
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			recover.fName = item;
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FileWritePeer;
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			num = slim_strlen(FSTRANSACTION_LOCK_FILE_CHECK_3);
			desc = slimFileOpenPeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			buf = fs_memory_alloc(num + 1);
			SLIM_ASSERT(buf != slim_nil);
			slim_memset(buf, 0x00, num + 1);
			slimFileReadPeer(desc, buf, num);
			
			JLTUNIT_ASSERT(slim_strcmp(buf, FSTRANSACTION_LOCK_FILE_CHECK_3) == 0);
			
			TString_Delete(file);
			TString_Delete(item);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			fs_memory_free(buf);
			slimFileClosePeer(desc);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(Lock File Open Err)");
		{
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FileOpenPeerError;
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = slimFileOpenPeer;
			
			TString_Delete(recover.fName);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(Lock File Write Err)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FileWritePeerError;
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			TString_Delete(recover.fName);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(Lock File Terminal identifier Write Err)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FileWritePeerError;
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			TString_Delete(recover.fName);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(Area making failure in buffer)");
		{
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			FSTransaction_FinalizeRecoverList(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case5(Lock file close error)");
		{
			TFSTransaction tra;
			TSpecList list;
			TFSTransactionRecover recover;
			TFSFile lock_f, lock_b;
			iTFSFile *ifile;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ifile = TFSFile_Lock(lock_f);
			ifile->fVTable.fOpen = JUTStub_FSOpenReeadCloseError;
			TFSFile_Unlock(lock_f);
			
			ret = FSTransaction_LockFileWrite(lock_f, &list);
			JLTUNIT_ASSERT(ret == -1);
			
			FSTransaction_FinalizeRecoverList(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_LockFileRead(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(FileName in LockFile)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactionRecover recheck;
			TSpecList list;
			slim_int ret;
			slim_pix w_pix;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_1);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(TSpecList_Length(&list) == 1);
			
			w_pix = TSpecList_First(&list);
			TSpecList_GetItem(&list, w_pix, &recheck);
			JLTUNIT_ASSERT(recheck.fMembrType == FS_TRANSACTION_TRANSACTEDFILE);
			JLTUNIT_ASSERT(TString_EqualCS(recheck.fName, FSTRANSACTION_WORK_FILE_NAME_1) != slim_false);
			
			TString_Delete(recheck.fName);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(ItemName in LockFile)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactionRecover recheck;
			TSpecList list;
			slim_int ret;
			slim_pix w_pix;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_2);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(TSpecList_Length(&list) == 1);
			
			w_pix = TSpecList_First(&list);
			TSpecList_GetItem(&list, w_pix, &recheck);
			JLTUNIT_ASSERT(recheck.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			JLTUNIT_ASSERT(TString_EqualCS(recheck.fName, FSTRANSACTION_WORK_ITEM_NAME_1) != slim_false);
			
			TString_Delete(recheck.fName);
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(FileName And ItemName in LockFile)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactionRecover recheck;
			TSpecList list;
			slim_int ret;
			slim_pix w_pix;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(TSpecList_Length(&list) == 2);
			
			w_pix = TSpecList_First(&list);
			TSpecList_GetItem(&list, w_pix, &recheck);
			JLTUNIT_ASSERT(recheck.fMembrType == FS_TRANSACTION_TRANSACTEDFILE);
			JLTUNIT_ASSERT(TString_EqualCS(recheck.fName, FSTRANSACTION_WORK_FILE_NAME_1) != slim_false);
			TString_Delete(recheck.fName);
			
			w_pix = TSpecList_Next(&list, w_pix);
			TSpecList_GetItem(&list, w_pix, &recheck);
			JLTUNIT_ASSERT(recheck.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			JLTUNIT_ASSERT(TString_EqualCS(recheck.fName, FSTRANSACTION_WORK_ITEM_NAME_1) != slim_false);
			TString_Delete(recheck.fName);
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(Division Reading)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactionRecover recheck;
			TSpecList list;
			slim_int ret;
			slim_pix w_pix;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FileReadPeer;
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
			
			JLTUNIT_ASSERT(TSpecList_Length(&list) == 2);
			
			w_pix = TSpecList_First(&list);
			TSpecList_GetItem(&list, w_pix, &recheck);
			JLTUNIT_ASSERT(recheck.fMembrType == FS_TRANSACTION_TRANSACTEDFILE);
			JLTUNIT_ASSERT(TString_EqualCS(recheck.fName, FSTRANSACTION_WORK_FILE_NAME_1) != slim_false);
			TString_Delete(recheck.fName);
			
			w_pix = TSpecList_Next(&list, w_pix);
			TSpecList_GetItem(&list, w_pix, &recheck);
			JLTUNIT_ASSERT(recheck.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			JLTUNIT_ASSERT(TString_EqualCS(recheck.fName, FSTRANSACTION_WORK_ITEM_NAME_1) != slim_false);
			TString_Delete(recheck.fName);
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(After SLIM_E_WOULDBLOCK, it is normal)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			iTFSFile *ifile;
			TFSTransactionRecover recheck;
			TSpecList list;
			slim_int ret;
			slim_pix w_pix;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ifile = TFSFile_Lock(lock_f);
			ifile->fVTable.fOpen = JUTStub_FSOpenReeadWB;
			TFSFile_Unlock(lock_f);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(TSpecList_Length(&list) == 2);
			
			w_pix = TSpecList_First(&list);
			TSpecList_GetItem(&list, w_pix, &recheck);
			JLTUNIT_ASSERT(recheck.fMembrType == FS_TRANSACTION_TRANSACTEDFILE);
			JLTUNIT_ASSERT(TString_EqualCS(recheck.fName, FSTRANSACTION_WORK_FILE_NAME_1) != slim_false);
			TString_Delete(recheck.fName);
			
			w_pix = TSpecList_Next(&list, w_pix);
			TSpecList_GetItem(&list, w_pix, &recheck);
			JLTUNIT_ASSERT(recheck.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			JLTUNIT_ASSERT(TString_EqualCS(recheck.fName, FSTRANSACTION_WORK_ITEM_NAME_1) != slim_false);
			TString_Delete(recheck.fName);
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(Not END!)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_WORK_FILE_NAME_1);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(Lock File Open Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FileOpenPeerError;
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = slimFileOpenPeer;
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(Lock File Read Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FileReadPeerError;
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(Work area securing failure)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case5(Lock file It is writing it.)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, SLIM_T("abc"));
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case6(Lock file close error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			iTFSFile *ifile;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_1);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ifile = TFSFile_Lock(lock_f);
			ifile->fVTable.fOpen = JUTStub_FSOpenReeadCloseError;
			TFSFile_Unlock(lock_f);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == -1);
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(Lock file exist error)");
		{
			TFSFile lock_f;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TSpecList_Finalize(&list);
			TFSFile_Delete(lock_f);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8(Not identifier)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, SLIM_T("abc\nEND!"));
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);

			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case9(manual test)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			TFSTransactionRecover recheck;
			TSpecList list;
			slim_int ret;
			slim_pix w_pix;
			slim_bool bret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_1);
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			ret = FSTransaction_LockFileRead(lock_f, &list);
			
			w_pix = TSpecList_First(&list);
			TSpecList_GetItem(&list, w_pix, &recheck);
			TString_Delete(recheck.fName);
			
			TSpecList_Finalize(&list);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_AddFile(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedFile trafile;
			iTFSTransactedFile *itrafile;
			TFSTransactionMember list;
			TFSFile lock_f, lock_b;
			slim_pix w_pix;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			trafile = JUTUtil_FSTransaction_CreateTransactedFile2(FSTRANSACTION_WORK_FILE_NAME);
			
			ret = TFSTransaction_AddFile(tra, trafile);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			JLTUNIT_ASSERT(list.fMembrType == FS_TRANSACTION_TRANSACTEDFILE);
			JLTUNIT_ASSERT(list.u.fTransactedFile == trafile);
			
			itrafile = TFSTransactedFile_Lock(list.u.fTransactedFile);
			JLTUNIT_ASSERT(TString_EqualCS(itrafile->fFileName, FSTRANSACTION_WORK_FILE_NAME) != slim_false);
			TFSTransactedFile_Unlock(list.u.fTransactedFile);
			
			TFSTransaction_Unlock(tra);
			
			itrafile = TFSTransactedFile_Lock(trafile);
			TString_Delete(itrafile->fFileName);
			TFSTransactedFile_Unlock(trafile);
			fs_handle_free((slim_handle)(trafile));
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Transaction more registration)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedFile trafile1, trafile2;
			iTFSTransactedFile *itrafile;
			TFSTransactionMember list;
			TFSFile lock_f, lock_b;
			slim_pix w_pix;
			slim_int i, ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			trafile1 = JUTUtil_FSTransaction_CreateTransactedFile2(FSTRANSACTION_WORK_FILE_NAME_1);
			trafile2 = JUTUtil_FSTransaction_CreateTransactedFile2(FSTRANSACTION_WORK_FILE_NAME_2);
			
			ret = TFSTransaction_AddFile(tra, trafile1);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			TFSTransaction_AddFile(tra, trafile2);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 2);
			w_pix = TSpecList_First(&itra->fMemberList);
			
			i = 0;
			while (w_pix != slim_pix_nil) {
				TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
				
				JLTUNIT_ASSERT(list.fMembrType == FS_TRANSACTION_TRANSACTEDFILE);
				itrafile = TFSTransactedFile_Lock(list.u.fTransactedFile);
				if (i == 0) {
					JLTUNIT_ASSERT(list.u.fTransactedFile == trafile1);
					JLTUNIT_ASSERT(TString_EqualCS(itrafile->fFileName, FSTRANSACTION_WORK_FILE_NAME_1) != slim_false);
				} else {
					JLTUNIT_ASSERT(list.u.fTransactedFile == trafile2);
					JLTUNIT_ASSERT(TString_EqualCS(itrafile->fFileName, FSTRANSACTION_WORK_FILE_NAME_2) != slim_false);
				}
				TFSTransactedFile_Unlock(list.u.fTransactedFile);
				w_pix = TSpecList_Next(&itra->fMemberList, w_pix);
				i++;
			}

			TFSTransaction_Unlock(tra);
			
			itrafile = TFSTransactedFile_Lock(trafile1);
			TString_Delete(itrafile->fFileName);
			TFSTransactedFile_Unlock(trafile1);
			itrafile = TFSTransactedFile_Lock(trafile2);
			TString_Delete(itrafile->fFileName);
			TFSTransactedFile_Unlock(trafile2);
			fs_handle_free((slim_handle)(trafile1));
			fs_handle_free((slim_handle)(trafile2));
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(manual test)");
		{
			TFSTransaction tra;
			TFSTransactedFile trafile;
			iTFSTransactedFile *itrafile;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			trafile = JUTUtil_FSTransaction_CreateTransactedFile2(FSTRANSACTION_WORK_FILE_NAME);
			
			ret = TFSTransaction_AddFile(tra, trafile);
			
			itrafile = TFSTransactedFile_Lock(trafile);
			TString_Delete(itrafile->fFileName);
			TFSTransactedFile_Unlock(trafile);
			fs_handle_free((slim_handle)(trafile));
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_AddItem(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedItem traitem;
			iTFSTransactedItem *itraitem;
			TFSTransactionMember list;
			TFSFile lock_f, lock_b;
			slim_pix w_pix;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			traitem = JUTUtil_FSTransaction_CreateTransactedItem(FSTRANSACTION_WORK_ITEM_NAME_1);
			
			ret = TFSTransaction_AddItem(tra, traitem);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			w_pix = TSpecList_First(&itra->fMemberList);
			TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
			
			JLTUNIT_ASSERT(list.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
			JLTUNIT_ASSERT(list.u.fTransactedItem == traitem);
			
			itraitem = TFSTransactedItem_Lock(list.u.fTransactedItem);
			JLTUNIT_ASSERT(TString_EqualCS(itraitem->fItemName, FSTRANSACTION_WORK_ITEM_NAME_1) != slim_false);
			TFSTransactedItem_Unlock(list.u.fTransactedItem);
			
			TFSTransaction_Unlock(tra);
			
			itraitem = TFSTransactedItem_Lock(traitem);
			TString_Delete(itraitem->fItemName);
			TFSTransactedItem_Unlock(traitem);
			fs_handle_free((slim_handle)(traitem));
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Transaction more registration)");
		{
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSTransactedItem traitem1, traitem2;
			iTFSTransactedItem *itraitem;
			TFSTransactionMember list;
			TFSFile lock_f, lock_b;
			slim_pix w_pix;
			slim_int i, ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			traitem1 = JUTUtil_FSTransaction_CreateTransactedItem(FSTRANSACTION_WORK_FILE_NAME_1);
			traitem2 = JUTUtil_FSTransaction_CreateTransactedItem(FSTRANSACTION_WORK_FILE_NAME_2);
			
			ret = TFSTransaction_AddItem(tra, traitem1);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ret = TFSTransaction_AddItem(tra, traitem2);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 2);
			w_pix = TSpecList_First(&itra->fMemberList);
			
			i = 0;
			while (w_pix != slim_pix_nil) {
				TSpecList_GetItem(&itra->fMemberList, w_pix, &list);
				
				JLTUNIT_ASSERT(list.fMembrType == FS_TRANSACTION_TRANSACTEDITEM);
				itraitem = TFSTransactedItem_Lock(list.u.fTransactedItem);
				if (i == 0) {
					JLTUNIT_ASSERT(list.u.fTransactedItem == traitem1);
					JLTUNIT_ASSERT(TString_EqualCS(itraitem->fItemName, FSTRANSACTION_WORK_FILE_NAME_1) != slim_false);
				} else {
					JLTUNIT_ASSERT(list.u.fTransactedItem == traitem2);
					JLTUNIT_ASSERT(TString_EqualCS(itraitem->fItemName, FSTRANSACTION_WORK_FILE_NAME_2) != slim_false);
				}
				TFSTransactedItem_Unlock(list.u.fTransactedItem);
				w_pix = TSpecList_Next(&itra->fMemberList, w_pix);
				i++;
			}

			TFSTransaction_Unlock(tra);
			
			itraitem = TFSTransactedItem_Lock(traitem1);
			TString_Delete(itraitem->fItemName);
			TFSTransactedItem_Unlock(traitem1);
			itraitem = TFSTransactedItem_Lock(traitem2);
			TString_Delete(itraitem->fItemName);
			TFSTransactedItem_Unlock(traitem2);
			fs_handle_free((slim_handle)(traitem1));
			fs_handle_free((slim_handle)(traitem2));
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(manual test)");
		{
			TFSTransaction tra;
			TFSTransactedItem traitem;
			iTFSTransactedItem *itraitem;
			TFSFile lock_f, lock_b;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			traitem = JUTUtil_FSTransaction_CreateTransactedItem(FSTRANSACTION_WORK_ITEM_NAME_1);
			
			ret = TFSTransaction_AddItem(tra, traitem);
			
			itraitem = TFSTransactedItem_Lock(traitem);
			TString_Delete(itraitem->fItemName);
			TFSTransactedItem_Unlock(traitem);
			fs_handle_free((slim_handle)(traitem));
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_State(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Transaction State(FS_TRANSACTION_INITIAL))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int state;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			state = TFSTransaction_State(tra);
			JLTUNIT_ASSERT(state == FS_TRANSACTION_INITIAL);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Transaction State(FS_TRANSACTION_READBEGAN))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int state;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			TFSTransaction_ReadBegin(tra);
			
			state = TFSTransaction_State(tra);
			JLTUNIT_ASSERT(state == FS_TRANSACTION_READBEGAN);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Transaction State(FS_TRANSACTION_BEGAN))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int state;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			TFSTransaction_Begin(tra);
			
			state = TFSTransaction_State(tra);
			JLTUNIT_ASSERT(state == FS_TRANSACTION_BEGAN);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(Transaction State(FS_TRANSACTION_END))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b;
			slim_int state;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			TFSTransaction_Begin(tra);
			
			TFSTransaction_Commit(tra);
			
			state = TFSTransaction_State(tra);
			JLTUNIT_ASSERT(state == FS_TRANSACTION_END);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransaction_RecoverFile(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			slim_int ret;
			TString filename;
			TFSFile file;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			filename = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(filename != slim_nil);
			
			ret = FSTransaction_RecoverFile(file, filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) < 0);
			
			TString_Delete(filename);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case2(When the argument is a normal value(File Not Found))");
		{
			slim_int ret;
			TString filename;
			TFSFile file;
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			filename = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(filename != slim_nil);
			
			ret = FSTransaction_RecoverFile(file, filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			TString_Delete(filename);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
				
		JLTUNIT_TESTCASE_START("illegal case1(Delete File Error)");
		{
			TFSTransaction_TestParam test_param;
			slim_int ret;
			TString filename;
			TFSFile file;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			filename = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(filename != slim_nil);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = FSTransaction_RecoverFile(file, filename);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;
			
			TString_Delete(filename);
			TFSFile_Delete(file);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
				
		JLTUNIT_TESTCASE_START("illegal case2(Memory shortage)");
		{
			slim_int ret;
			TString filename;
			TFSFile file;
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			filename = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(filename != slim_nil);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = FSTransaction_RecoverFile(file, filename);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			TString_Delete(filename);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(The argument is illegal(filename length 0))");
		{
			slim_int ret;
			TString filename;
			TFSFile file;
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			filename = String_NewCS("");
			SLIM_ASSERT(filename != slim_nil);
			
			ret = FSTransaction_RecoverFile(file, filename);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TString_Delete(filename);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_FSTransaction_RecoverWithList(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(File Name Only)");
		{
			TFSTransactionRecover recover;
			TFSFile file;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_RecoverWithList(&list, file, JUTStub_TFSTransactedItem_RollbackProc, 
												slim_nil, FS_TRANSACTED_ITEM_ROLLFORWARD);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) < 0);
			
			TString_Delete(recover.fName);
			TSpecList_Finalize(&list);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Item Name Only)");
		{
			TFSTransactionRecover recover;
			TFSFile file;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_ITEM_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_RecoverWithList(&list, file, JUTStub_TFSTransactedItem_RollbackProc, 
												slim_nil, FS_TRANSACTED_ITEM_ROLLFORWARD);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) < 0);
			
			FSTransaction_FinalizeRecoverList(&list);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(File Name And Item Name)");
		{
			TFSTransactionRecover recover;
			TFSFile file;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_ITEM_NAME_2);
			SLIM_ASSERT(recover.fName != slim_nil);
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_RecoverWithList(&list, file, JUTStub_TFSTransactedItem_RollbackProc, 
												slim_nil, FS_TRANSACTED_ITEM_ROLLBACK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) < 0);
			
			FSTransaction_FinalizeRecoverList(&list);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(TFSTransactedFile_RecoverFile Error)");
		{
			TFSTransactionRecover recover;
			TFSFile file;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = FSTransaction_RecoverWithList(&list, file, JUTStub_TFSTransactedItem_RollbackProc,
												slim_nil, FS_TRANSACTED_ITEM_ROLLBACK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			FSTransaction_FinalizeRecoverList(&list);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSTransactedFile_RecoverFile Error)");
		{
			TFSTransactionRecover recover;
			TFSFile file;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			slim_pix  pix;
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_RecoverWithList(&list, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil, -1);
			JLTUNIT_ASSERT(ret == -1);
			
			FSTransaction_FinalizeRecoverList(&list);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(The argument is illegal(in_base_file = slim_nil))");
		{
			TFSTransactionRecover recover;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			slim_pix pix;
			
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDFILE;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_FILE_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_RecoverWithList(&list, slim_nil, JUTStub_TFSTransactedItem_RollbackProc, slim_nil, FS_TRANSACTED_ITEM_ROLLBACK);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			FSTransaction_FinalizeRecoverList(&list);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(The argument is illegal(in_recover_cb = slim_nil))");
		{
			TFSTransactionRecover recover;
			TFSFile file;
			TSpecList list;
			slim_int ret;
			slim_bool bret;
			slim_pix  pix;
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			bret = TSpecList_Initialize(&list, sizeof(TFSTransactionRecover));
			SLIM_ASSERT(bret != slim_false);
			
			recover.fMembrType = FS_TRANSACTION_TRANSACTEDITEM;
			recover.fName = String_NewCS(FSTRANSACTION_WORK_ITEM_NAME_1);
			SLIM_ASSERT(recover.fName != slim_nil);
			pix = TSpecList_Append(&list, &recover);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			ret = FSTransaction_RecoverWithList(&list, file, slim_nil,  slim_nil, FS_TRANSACTED_ITEM_ROLLFORWARD);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			FSTransaction_FinalizeRecoverList(&list);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransaction_Recover(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(LockFileF not exist LockFileB exist)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) >= 0);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(LockFileF exist LockFileB exist LockFileB writing end)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) >= 0);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(LockFileF exist LockFileB exist LockFileB writing it)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_WORK_FILE_NAME);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) < 0);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(LockFileF exist LockFileB not exist)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) < 0);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(LockFileF exist LockFileB not exist LockFileF writing it)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_WORK_FILE_NAME_2);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) >= 0);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case6(LockFileF And LockFileB not exist)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) >= 0);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case7(LockFileF And LockFileB not exist and Not DeleteFile)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_5);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_1_TXT) >= 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_FILE_2_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTION_WORK_ITEM_2_TXT) < 0);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(LockFileF Acquisition failure)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			ret = TFSFile_SetFileName(lock_b, FSTRANSACTION_WORK_LOCK_FILE_B);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			tra = FSTransaction_New(lock_f, lock_b);
			SLIM_ASSERT(tra != slim_nil);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(LockFileB Acquisition failure)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			lock_f = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_f != slim_nil);
			ret = TFSFile_SetFileName(lock_f, FSTRANSACTION_WORK_LOCK_FILE_F);
			SLIM_ASSERT(ret == SLIM_E_OK);
			lock_b = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(lock_b != slim_nil);
			
			tra = FSTransaction_New(lock_f, lock_b);
			SLIM_ASSERT(tra != slim_nil);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(LockFileF Read Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FileReadPeerError;
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(LockFileB Read Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);

			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FileReadPeerError;
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(LockFileF Delete Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(LockFileB Delete Error)");
		{
			TFSTransaction_TestParam test_param;
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeerError;
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(LockFileF : FSTransaction_RecoverWithList Error(Clone Error))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_LOCK_FILE_B);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8(LockFileB : FSTransaction_RecoverWithList Error(Clone Error))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			ret = TFSFile_SetFileName(file, FSTRANSACTION_WORK_LOCK_FILE_B);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case9(manual test)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransaction_CreateTransaction(&lock_f, &lock_b);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_B_TXT, FSTRANSACTION_LOCK_FILE_CHECK_3);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_LOCK_FILE_F_TXT, FSTRANSACTION_LOCK_FILE_CHECK_4);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_1_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_FILE_2_TXT, FSTRANSACTION_WORK_COMP);
			JUTUtil_FSTransaction_FileCreate(FSTRANSACTION_WORK_ITEM_2_TXT, FSTRANSACTION_WORK_COMP);
			
			file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTION_WORK_PREFIX);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSTransaction_Recover(tra, file, JUTStub_TFSTransactedItem_RollbackProc, slim_nil);

			TFSTransaction_Delete(tra);
			TFSFile_Delete(file);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_1_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_FILE_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_ITEM_2_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_B_TXT);
			slimFileDeletePeer(FSTRANSACTION_WORK_LOCK_FILE_F_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
fstransaction_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "FSTransaction_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransaction_New);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_Delete",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_Delete);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_ReadBegin",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_ReadBegin);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_Begin",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_Begin);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_Commit",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_Commit);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_Rollback",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_Rollback);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_LockFileWrite",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_LockFileWrite);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_LockFileRead",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_LockFileRead);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "FSTransaction_RecoverFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransaction_RecoverFile);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "FSTransaction_RecoverWithList",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransaction_RecoverWithList);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_Recover",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_Recover);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_AddFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_AddFile);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_AddItem",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_AddItem);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransaction", "TFSTransaction_State",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransaction_State);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
