/*
 * fsextchecksum_test.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef FS_TEST

#include <slim/private/libamsfs/fsextchecksum_p.h>
#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/private/libamsfs/fsslimstream_p.h>
#include <unittest/amsfstest/amsfstest.h>

#define FSEXTCHECKSUM_WORK_FILE_NAME "checksum.dat"
#define FSEXTCHECKSUM_WORK_PREFIX "FSEXTCHECKSUM"
#define FSEXTCHECKSUM_WORK_FILE_PATH AMSFS_WORK_DIR_PATH FSEXTCHECKSUM_WORK_PREFIX FSEXTCHECKSUM_WORK_FILE_NAME

enum {
	FSEXTCHECKSUM_FILE_DAMAGE1,
	FSEXTCHECKSUM_FILE_DAMAGE2,
	FSEXTCHECKSUM_FILE_DAMAGE3
};
static const slim_char *cfilename[] = {"abcdefg.dat", "hijk.dat", "lmnopqr"};
static const slim_int cname_len[] = {11,8,7};
static const slim_word cchecksum_val[] = {0x1234,0x6789,0x4567};

/* Test Utility Functions */
static TFSExtChecksum
JUTUtil_FSExtChecksum_New()
{
	TFSFile work_file;
	slim_int ret;
	
	work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUM_WORK_PREFIX);
	SLIM_ASSERT(work_file);
	ret = TFSFile_SetFileName(work_file, FSEXTCHECKSUM_WORK_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	return FSExtChecksum_New(work_file);
}
static slim_int
JUTUtil_FSExtChecksum_CreateFile()
{
	slim_int f_desc;
	slim_byte len_byte[4];
	slim_byte checksum_byte[4];
	slim_int i;
	slim_int ret;
	
	f_desc = slimFileOpenPeer(FSEXTCHECKSUM_WORK_FILE_PATH, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	for (i = 0; i < 3; i++) {
		FSExtChecksum_Word2Byte(len_byte, cname_len[i]);
		ret = slimFileWritePeer(f_desc, len_byte, sizeof(slim_word));
		ret = slimFileWritePeer(f_desc, (slim_byte *)cfilename[i], cname_len[i]);
		FSExtChecksum_Word2Byte(checksum_byte, cchecksum_val[i]);
		ret = slimFileWritePeer(f_desc, checksum_byte, sizeof(slim_word));
	}
	slimFileClosePeer(f_desc);
	
	return ret;
}

static slim_int
JUTUtil_FSExtChecksum_CreateIllegalFile(slim_int in_mode)
{
	slim_int f_desc;
	slim_byte len_byte[4];
	slim_byte checksum_byte[4];
	slim_word namelen;
	slim_int ret;
	
	switch (in_mode) {
	case FSEXTCHECKSUM_FILE_DAMAGE1:
		namelen = 8;
		break;
	case FSEXTCHECKSUM_FILE_DAMAGE2:
		namelen = 1000;
		break;
	case FSEXTCHECKSUM_FILE_DAMAGE3:
		break;
	}
	f_desc = slimFileOpenPeer(FSEXTCHECKSUM_WORK_FILE_PATH, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	if (in_mode == FSEXTCHECKSUM_FILE_DAMAGE1 || in_mode == FSEXTCHECKSUM_FILE_DAMAGE2) {
		slim_memcpy(len_byte, (slim_byte *)&namelen, sizeof(slim_word));
		ret = slimFileWritePeer(f_desc, len_byte, sizeof(slim_word));
		ret = slimFileWritePeer(f_desc, (slim_byte *)cfilename[0], cname_len[0]);
		slim_memcpy(checksum_byte, (slim_byte *)&cchecksum_val[0], sizeof(slim_word));
		ret = slimFileWritePeer(f_desc, checksum_byte, sizeof(slim_word));
	} else {
		ret = slimFileWritePeer(f_desc, "a", 1);
	}
	slimFileClosePeer(f_desc);
	
	return ret;
}

static void
JUTUtil_FSExtChecksum_CreateHash(TFSExtChecksum self, slim_int checksum_state)
{
	iTFSExtChecksum *iself;
	TFSExtChecksumHashEntry *checksum_item;
	TString str_filename;
	slim_int hash_val = 0;
	slim_int i;
	slim_pix pix;
	
	iself = TFSExtChecksum_Lock(self);
	for (i = 0; i < 3; i++) {
		str_filename = String_NewCS((slim_char *)cfilename[i]);
		SLIM_ASSERT(str_filename);
		THash_Find1(&iself->fHash.fHashIns, (slim_opaque)str_filename, &hash_val);
		pix = TVarBag_NewItem(&iself->fHash.fBag, sizeof(TFSExtChecksumHashEntry));
		SLIM_ASSERT(pix != slim_pix_nil);
		checksum_item = TVarBag_LockItem(&iself->fHash.fBag, pix);
		SLIM_ASSERT(checksum_item);
		checksum_item->fFileName = String_NewTS(str_filename);
		SLIM_ASSERT(checksum_item->fFileName);
		TString_Delete(str_filename);
		checksum_item->fChecksumVal = cchecksum_val[i];
		checksum_item->fChecksumState = checksum_state;
		checksum_item->fListPix = TSpecList_Append(&iself->fKeyList, &checksum_item->fFileName);
		SLIM_ASSERT(checksum_item->fListPix != slim_pix_nil);
		THash_Insert1(&iself->fHash.fHashIns, (slim_opaque)pix, checksum_item, hash_val);
		TVarBag_UnlockItem(&iself->fHash.fBag, pix);
	}
	TFSExtChecksum_Unlock(self);
}

static void
JUTUtil_FSExtChecksum_DeleteHash_FileName(TFSExtChecksum self)
{
	iTFSExtChecksum *iself;
	slim_pix pix;
	TString filename;
	
	iself = TFSExtChecksum_Lock(self);
	pix = TSpecList_First(&iself->fKeyList);
	while (pix != slim_pix_nil) {
		TSpecList_GetItem(&iself->fKeyList, pix, &filename);
		TString_Delete(filename);
		pix = TSpecList_Next(&iself->fKeyList, pix);
	}
	TFSExtChecksum_Unlock(self);
	return;
}
/* Stub Functions */
slim_int
JUTStub_FSExtChecksum_FileReadPeer_30byte(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	slim_int ret;
	
	ret = slimFileReadPeer(in_desc, out_buf, 30);
	SLIM_ASSERT(ret >= 0);
	return ret;
}
slim_int
JUTStub_FSExtChecksum_FileReadPeer_error(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	return -1;
}
slim_int
JUTStub_FSExtChecksum_FileReadPeer_eof(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	return 0;
}
slim_int
JUTStub_FSExtChecksum_FileOpenPeer_error(slim_char *in_filename, slim_int in_mode)
{
	return -1;
}
slim_int
JUTStub_FSExtChecksum_FileWritePeer_30byte(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	slim_int ret;
	
	ret = slimFileWritePeer(in_desc, in_buf, 30);
	SLIM_ASSERT(ret >= 0);
	return ret;
}
slim_int
JUTStub_FSExtChecksum_FileWritePeer_error(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	return -1;
}
/* Test Suite Functions */
void
JUTSuite_FSExtChecksum_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the size of the file is larger than that of fBlockSize)");
		{
			TFSExtChecksum file;
			TFSFile work_file;
			iTFSExtChecksum *ifile;
			iTFSSLIMFile *itran;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUM_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = slim_nil;
			file = FSExtChecksum_New(work_file);
			
			JLTUNIT_ASSERT(file != slim_nil);
			ifile = TFSExtChecksum_Lock(file);
			JLTUNIT_ASSERT(ifile->fState == FSEXTCHECKSUM_FILE_NOT_OPEN);
			JLTUNIT_ASSERT(ifile->fTransfer == work_file);
			itran = TFSSLIMFile_Lock(ifile->fTransfer);
			JLTUNIT_ASSERT(itran->fBase.fClsID == AMSFS_FILE_ID_FSSLIMFILE);
			
			TFSSLIMFile_Unlock(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the TFSFile instance is slim_nil)");
		{
			TFSExtChecksum file;
			
			file = (TFSExtChecksum)-1;
			file = FSExtChecksum_New(slim_nil);
			
			JLTUNIT_ASSERT(file == slim_nil);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(In case of memory shortage)");
		{
			TFSExtChecksum file;
			TFSFile work_file;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUM_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			file = (TFSExtChecksum)-1;
			file = FSExtChecksum_New(work_file);
			
			JLTUNIT_ASSERT(file == slim_nil);
			
			TFSFile_Delete(work_file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(At the TVarBag_Initialize failure(manual test))");
		{
			TFSExtChecksum file;
			TFSFile work_file;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUM_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = slim_nil;
			file = FSExtChecksum_New(work_file);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(At the TSpecList_Initialize failure(manual test))");
		{
			TFSExtChecksum file;
			TFSFile work_file;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUM_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = slim_nil;
			file = FSExtChecksum_New(work_file);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksum_ItemHashProc(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(It is confirmed to be able to acquire a correct hash value)");
		{
			TFSExtChecksumHashEntry checksum_item;
			slim_int ret;
			slim_int hash;
			
			checksum_item.fFileName = String_NewCS(FSEXTCHECKSUM_WORK_FILE_NAME);
			SLIM_ASSERT(checksum_item.fFileName != slim_nil);
			
			ret = FSExtChecksum_ItemHashProc(slim_nil, (slim_opaque)&checksum_item);
			
			hash = slim_ss_hash(TString_Lock(checksum_item.fFileName), TString_Length(checksum_item.fFileName));
			TString_Unlock(checksum_item.fFileName);
			JLTUNIT_ASSERT(ret == hash);
			TString_Delete(checksum_item.fFileName);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksum_ExtHashProc(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(It is confirmed to be able to acquire a correct hash value)");
		{
			TString ext_key;
			slim_int ret;
			slim_int hash;
			
			ext_key  = String_NewCS(FSEXTCHECKSUM_WORK_FILE_NAME);
			SLIM_ASSERT(ext_key != slim_nil);
			
			ret = FSExtChecksum_ExtHashProc((slim_opaque)ext_key);
			
			hash = slim_ss_hash(TString_Lock(ext_key), TString_Length(ext_key));
			TString_Unlock(ext_key);
			JLTUNIT_ASSERT(ret == hash);
			
			TString_Delete(ext_key);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksum_EqualProc(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When fFileName is corresponding to in_ext_key)");
		{
			TFSExtChecksumHashEntry checksum_item;
			TString ext_key;
			slim_int ret;
			slim_int hash = 0;
			
			checksum_item.fFileName = String_NewCS(FSEXTCHECKSUM_WORK_FILE_NAME);
			SLIM_ASSERT(checksum_item.fFileName != slim_nil);
			ext_key  = String_NewCS(FSEXTCHECKSUM_WORK_FILE_NAME);
			SLIM_ASSERT(ext_key != slim_nil);
			
			ret = FSExtChecksum_EqualProc(slim_nil, (slim_opaque)&checksum_item, (slim_opaque)ext_key, hash);
			
			JLTUNIT_ASSERT(ret != slim_false);
			
			TString_Delete(checksum_item.fFileName);
			TString_Delete(ext_key);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When fFileName is not corresponding to in_ext_key)");
		{
			TFSExtChecksumHashEntry checksum_item;
			TString ext_key;
			slim_int ret;
			slim_int hash = 0;
			
			checksum_item.fFileName = String_NewCS(FSEXTCHECKSUM_WORK_FILE_NAME);
			SLIM_ASSERT(checksum_item.fFileName != slim_nil);
			ext_key  = String_NewCS("aabbccdd.dat");
			SLIM_ASSERT(ext_key != slim_nil);
			
			ret = FSExtChecksum_EqualProc(slim_nil, (slim_opaque)&checksum_item, (slim_opaque)ext_key, hash);
			
			JLTUNIT_ASSERT(ret == slim_false);
			
			TString_Delete(checksum_item.fFileName);
			TString_Delete(ext_key);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSExtChecksum_FindChecksum(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the pertinent file name has registered in the hush)");
		{
			TFSExtChecksum file;
			slim_int ret;
			TString filename;
			slim_word checksum_val;
			slim_int checksum_state;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			filename = String_NewCS((slim_char *)cfilename[1]);
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(checksum_val == cchecksum_val[1]);
			JLTUNIT_ASSERT(checksum_state == FSEXTCHECKSUM_CHECKSUM_FIX);
			
			filename = String_NewCS((slim_char *)cfilename[0]);
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(checksum_val == cchecksum_val[0]);
			JLTUNIT_ASSERT(checksum_state == FSEXTCHECKSUM_CHECKSUM_FIX);
			
			filename = String_NewCS((slim_char *)cfilename[2]);
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(checksum_val == cchecksum_val[2]);
			JLTUNIT_ASSERT(checksum_state == FSEXTCHECKSUM_CHECKSUM_FIX);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(The pertinent file name : to the hush for unregistration)");
		{
			TFSExtChecksum file;
			slim_int ret;
			TString filename;
			slim_word checksum_val;
			slim_int checksum_state;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			filename = String_NewCS(SLIM_T("aabbcc.dat"));
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSExtChecksum_InsertChecksum(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the pertinent file name has registered in the hush)");
		{
			TFSExtChecksum file;
			slim_int ret;
			TString filename;
			slim_word checksum_val;
			slim_int checksum_state;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			filename = String_NewCS((slim_char *)cfilename[2]);
			ret = TFSExtChecksum_InsertChecksum(file, filename, 0xffff, FSEXTCHECKSUM_CHECKSUM_NOT_FIX);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(checksum_val == 0xffff);
			JLTUNIT_ASSERT(checksum_state == FSEXTCHECKSUM_CHECKSUM_NOT_FIX);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(The pertinent file name : to the hush for unregistration)");
		{
			TFSExtChecksum file;
			slim_int ret;
			TString filename;
			slim_word checksum_val;
			slim_int checksum_state;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			filename = String_NewCS((slim_char *)cfilename[1]);
			ret = TFSExtChecksum_InsertChecksum(file, filename, cchecksum_val[1], FSEXTCHECKSUM_CHECKSUM_FIX);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(checksum_val == cchecksum_val[1]);
			JLTUNIT_ASSERT(checksum_state == FSEXTCHECKSUM_CHECKSUM_FIX);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(when in_filename is slim_nil)");
		{
			TFSExtChecksum file;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_InsertChecksum(file, slim_nil, cchecksum_val[1], FSEXTCHECKSUM_CHECKSUM_FIX);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2~4(manual test)");
		{
			TFSExtChecksum file;
			slim_int ret;
			TString filename;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			filename = String_NewCS((slim_char *)cfilename[1]);
			ret = TFSExtChecksum_InsertChecksum(file, filename, cchecksum_val[1], FSEXTCHECKSUM_CHECKSUM_FIX);
			TString_Delete(filename);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSExtChecksum_RemoveChecksum(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the pertinent file name has registered in the hush)");
		{
			TFSExtChecksum file;
			slim_int ret;
			TString filename;
			slim_word checksum_val;
			slim_int checksum_state;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			filename = String_NewCS((slim_char *)cfilename[1]);
			ret = TFSExtChecksum_RemoveChecksum(file, filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			filename = String_NewCS((slim_char *)cfilename[0]);
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(checksum_val == cchecksum_val[0]);
			JLTUNIT_ASSERT(checksum_state == FSEXTCHECKSUM_CHECKSUM_FIX);
			
			filename = String_NewCS((slim_char *)cfilename[2]);
			ret = TFSExtChecksum_FindChecksum(file, filename, &checksum_val, &checksum_state);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(checksum_val == cchecksum_val[2]);
			JLTUNIT_ASSERT(checksum_state == FSEXTCHECKSUM_CHECKSUM_FIX);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(The pertinent file name : to the hush for unregistration)");
		{
			TFSExtChecksum file;
			slim_int ret;
			TString filename;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			filename = String_NewCS(SLIM_T("aabbcc.dat"));
			ret = TFSExtChecksum_RemoveChecksum(file, filename);
			TString_Delete(filename);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSExtChecksum_Load(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When you can read the checksum file by the batch)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			slim_int filesize;
			slim_int i;
			slim_pix pix;
			slim_pix bag_pix;
			TFSExtChecksumHashEntry *checksum_item;
			TString filename;
			slim_int hash_val;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ifile = TFSExtChecksum_Lock(file);
			JLTUNIT_ASSERT(ifile->fState == FSEXTCHECKSUM_FILE_NOT_OPEN);
			filesize = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ifile->fFileSize == filesize);
			
			pix = TSpecList_First(&ifile->fKeyList);
			SLIM_ASSERT(pix != slim_pix_nil);
			i = 0;
			for (i = 0; i < 3; i++) {
				TSpecList_GetItem(&ifile->fKeyList, pix, &filename);
				bag_pix = FSExtChecksum_HashFind(&ifile->fHash.fHashIns, filename, &hash_val);
				checksum_item = TVarBag_LockItem(&ifile->fHash.fBag, bag_pix);
				JLTUNIT_ASSERT(slim_memcmp(TString_Lock(checksum_item->fFileName), (slim_byte *)&cfilename[i], cname_len[i]));
				TString_Unlock(checksum_item->fFileName);
				JLTUNIT_ASSERT(checksum_item->fChecksumVal == cchecksum_val[i]);
				JLTUNIT_ASSERT(checksum_item->fChecksumState == FSEXTCHECKSUM_CHECKSUM_FIX);
				TVarBag_UnlockItem(&ifile->fHash.fBag, bag_pix);
				pix = TSpecList_Next(&ifile->fKeyList, pix);
			}
			
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When you cannot read the checksum file by the batch)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			slim_int filesize;
			slim_int i;
			slim_pix pix;
			slim_pix bag_pix;
			TFSExtChecksumHashEntry *checksum_item;
			TString filename;
			slim_int hash_val;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSExtChecksum_FileReadPeer_30byte;
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			ifile = TFSExtChecksum_Lock(file);
			JLTUNIT_ASSERT(ifile->fState == FSEXTCHECKSUM_FILE_LOAD_OPEN);
			filesize = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ifile->fFileSize == filesize);
			JLTUNIT_ASSERT(ifile->fBuffOffset == 30);
			TFSExtChecksum_Unlock(file);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifile = TFSExtChecksum_Lock(file);
			JLTUNIT_ASSERT(ifile->fState == FSEXTCHECKSUM_FILE_NOT_OPEN);
			filesize = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ifile->fFileSize == filesize);
			
			
			pix = TSpecList_First(&ifile->fKeyList);
			SLIM_ASSERT(pix != slim_pix_nil);
			for (i = 0; i < 3; i++) {
				TSpecList_GetItem(&ifile->fKeyList, pix, &filename);
				bag_pix = FSExtChecksum_HashFind(&ifile->fHash.fHashIns, filename, &hash_val);
				checksum_item = TVarBag_LockItem(&ifile->fHash.fBag, bag_pix);
				JLTUNIT_ASSERT(slim_memcmp(TString_Lock(checksum_item->fFileName), (slim_byte *)&cfilename[i], cname_len[i]));
				TString_Unlock(checksum_item->fFileName);
				JLTUNIT_ASSERT(checksum_item->fChecksumVal == cchecksum_val[i]);
				JLTUNIT_ASSERT(checksum_item->fChecksumState == FSEXTCHECKSUM_CHECKSUM_FIX);
				TVarBag_UnlockItem(&ifile->fHash.fBag, bag_pix);
				pix = TSpecList_Next(&ifile->fKeyList, pix);
			}
			
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(After completing loading, it is a reload)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			slim_int filesize;
			slim_int i;
			slim_pix pix;
			slim_pix bag_pix;
			TFSExtChecksumHashEntry *checksum_item;
			TString filename;
			slim_int hash_val;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ifile = TFSExtChecksum_Lock(file);
			JLTUNIT_ASSERT(ifile->fState == FSEXTCHECKSUM_FILE_NOT_OPEN);
			filesize = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ifile->fFileSize == filesize);
			
			pix = TSpecList_First(&ifile->fKeyList);
			SLIM_ASSERT(pix != slim_pix_nil);
			i = 0;
			for (i = 0; i < 3; i++) {
				TSpecList_GetItem(&ifile->fKeyList, pix, &filename);
				bag_pix = FSExtChecksum_HashFind(&ifile->fHash.fHashIns, filename, &hash_val);
				checksum_item = TVarBag_LockItem(&ifile->fHash.fBag, bag_pix);
				JLTUNIT_ASSERT(slim_memcmp(TString_Lock(checksum_item->fFileName), (slim_byte *)&cfilename[i], cname_len[i]));
				TString_Unlock(checksum_item->fFileName);
				JLTUNIT_ASSERT(checksum_item->fChecksumVal == cchecksum_val[i]);
				JLTUNIT_ASSERT(checksum_item->fChecksumState == FSEXTCHECKSUM_CHECKSUM_FIX);
				TVarBag_UnlockItem(&ifile->fHash.fBag, bag_pix);
				pix = TSpecList_Next(&ifile->fKeyList, pix);
			}
			
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When you call Load in Save)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSExtChecksum_FileWritePeer_30byte;
			ret = TFSExtChecksum_Save(file);
			SLIM_ASSERT(ret == SLIM_E_WOULDBLOCK);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			ret = TFSExtChecksum_Save(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When the checksum file doesn't exist)");
		{
			TFSExtChecksum file;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When TFSFile_Size terminates abnormally)");
		{
			TFSFile work_file;
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUM_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			file = FSExtChecksum_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(When you cannot secure fChecksumBuff)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(When TFSFile_Open terminates abnormally)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSExtChecksum_FileOpenPeer_error;
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = slimFileOpenPeer;
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(When TFSStream_Read terminates abnormally)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSExtChecksum_FileReadPeer_error;
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(When the length of the file name is insufficient for the number of file name bytes)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateIllegalFile(FSEXTCHECKSUM_FILE_DAMAGE1);
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ || ret == SLIM_E_NOMEM);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8(When the length of the file name is exceeds the number of file name bytes)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateIllegalFile(FSEXTCHECKSUM_FILE_DAMAGE2);
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ || ret == SLIM_E_NOMEM);
			
			ifile = TFSExtChecksum_Lock(file);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case9(When the size of the checksum file is less than four bytes)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateIllegalFile(FSEXTCHECKSUM_FILE_DAMAGE3);
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ || ret == SLIM_E_NOMEM);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case10(When the size of a real file and fFileSize are different)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSExtChecksum_FileReadPeer_eof;
			
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case11(When slim_memory_alloc terminates abnormally)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			ret = TFSExtChecksum_Load(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case12~14(manual test)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSExtChecksum_Save(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When you can write the checksum file in the batch)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			TFSStream stream;
			slim_int ret;
			slim_int csfilesize;
			slim_byte filesize[FSEXTCHECKSUM_NAME_BUFF_SIZE];
			slim_int i;
			slim_byte checksum_val[FSEXTCHECKSUM_NAME_BUFF_SIZE];
			slim_byte filename[64];
			
			JUTUtil_FSExtChecksum_CreateIllegalFile(FSEXTCHECKSUM_FILE_DAMAGE1);
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ifile = TFSExtChecksum_Lock(file);
			JLTUNIT_ASSERT(ifile->fState == FSEXTCHECKSUM_FILE_NOT_OPEN);
			csfilesize = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ifile->fFileSize == csfilesize);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			for( i =0; i < 3; i++){
				ret = TFSStream_Read(stream, filesize, sizeof(slim_word));
				SLIM_ASSERT(ret == sizeof(slim_word));
				JLTUNIT_ASSERT(FSExtChecksum_Byte2Word(filesize) == cname_len[i]);
				ret = TFSStream_Read(stream, filename, cname_len[i]);
				SLIM_ASSERT(ret == cname_len[i]);
				JLTUNIT_ASSERT(!slim_memcmp(filename, (slim_byte *)cfilename[i], cname_len[i]));
				ret = TFSStream_Read(stream, (slim_byte *)&checksum_val, sizeof(slim_word));
				SLIM_ASSERT(ret == sizeof(slim_word));
				JLTUNIT_ASSERT(FSExtChecksum_Byte2Word(checksum_val) == cchecksum_val[i]);
			}
			ret = TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When you cannot write the checksum file in the batch)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			TFSStream stream;
			slim_int ret;
			slim_int csfilesize;
			slim_byte filesize[FSEXTCHECKSUM_NAME_BUFF_SIZE];
			slim_int i;
			slim_byte checksum_val[FSEXTCHECKSUM_NAME_BUFF_SIZE];
			slim_byte filename[64];
			
			JUTUtil_FSExtChecksum_CreateIllegalFile(FSEXTCHECKSUM_FILE_DAMAGE1);
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSExtChecksum_FileWritePeer_30byte;
			
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			
			ifile = TFSExtChecksum_Lock(file);
			JLTUNIT_ASSERT(ifile->fState == FSEXTCHECKSUM_FILE_SAVE_OPEN);
			JLTUNIT_ASSERT(ifile->fBuffOffset == 30);
			TFSExtChecksum_Unlock(file);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifile = TFSExtChecksum_Lock(file);
			csfilesize = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ifile->fFileSize == csfilesize);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			for( i =0; i < 3; i++){
				ret = TFSStream_Read(stream, (slim_byte *)&filesize, sizeof(slim_word));
				SLIM_ASSERT(ret == sizeof(slim_word));
				JLTUNIT_ASSERT(FSExtChecksum_Byte2Word(filesize) == cname_len[i]);
				ret = TFSStream_Read(stream, filename, cname_len[i]);
				SLIM_ASSERT(ret == cname_len[i]);
				JLTUNIT_ASSERT(!slim_memcmp(filename, (slim_byte *)cfilename[i], cname_len[i]));
				ret = TFSStream_Read(stream, (slim_byte *)&checksum_val, sizeof(slim_word));
				SLIM_ASSERT(ret == sizeof(slim_word));
				JLTUNIT_ASSERT(FSExtChecksum_Byte2Word(checksum_val) == cchecksum_val[i]);
			}
			ret = TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(When the checksum file doesn't exist)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			TFSStream stream;
			slim_int ret;
			slim_int csfilesize;
			slim_byte filesize[FSEXTCHECKSUM_NAME_BUFF_SIZE];
			slim_int i;
			slim_byte checksum_val[FSEXTCHECKSUM_NAME_BUFF_SIZE];
			slim_byte filename[64];
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ifile = TFSExtChecksum_Lock(file);
			JLTUNIT_ASSERT(ifile->fState == FSEXTCHECKSUM_FILE_NOT_OPEN);
			csfilesize = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ifile->fFileSize == csfilesize);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			for( i =0; i < 3; i++){
				ret = TFSStream_Read(stream, (slim_byte *)&filesize, sizeof(slim_word));
				SLIM_ASSERT(ret == sizeof(slim_word));
				JLTUNIT_ASSERT(FSExtChecksum_Byte2Word(filesize) == cname_len[i]);
				ret = TFSStream_Read(stream, filename, cname_len[i]);
				SLIM_ASSERT(ret == cname_len[i]);
				JLTUNIT_ASSERT(!slim_memcmp(filename, (slim_byte *)cfilename[i], cname_len[i]));
				ret = TFSStream_Read(stream, (slim_byte *)&checksum_val, sizeof(slim_word));
				SLIM_ASSERT(ret == sizeof(slim_word));
				JLTUNIT_ASSERT(FSExtChecksum_Byte2Word(checksum_val) == cchecksum_val[i]);
			}
			ret = TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When you call Save in Load)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSExtChecksum_FileReadPeer_30byte;
			ret = TFSExtChecksum_Load(file);
			SLIM_ASSERT(ret == SLIM_E_WOULDBLOCK);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
			
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			ret = TFSExtChecksum_Load(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(For unregistration checksum)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_NOT_FIX);
			
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When you cannot secure fChecksumBuff)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(When TFSFile_Open terminates abnormally)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSExtChecksum_FileOpenPeer_error;
			
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = slimFileOpenPeer;
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(When TFSFile_Write terminates abnormally)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSExtChecksum_FileWritePeer_error;
			
			ret = TFSExtChecksum_Save(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(manual test)");
		{
			TFSExtChecksum file;
			iTFSExtChecksum *ifile;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			ret = TFSExtChecksum_Save(file);
			
			ifile = TFSExtChecksum_Lock(file);
			ret = TFSFile_DeleteFile(ifile->fTransfer);
			TFSExtChecksum_Unlock(file);
			TFSExtChecksum_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSExtChecksum_Delete(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(For the call after TFSExtChecksum_Load is completed)");
		{
			TFSExtChecksum file;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			ret = TFSExtChecksum_Load(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSExtChecksum_Delete(file);
			slimFileDeletePeer(FSEXTCHECKSUM_WORK_FILE_PATH);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(For the call after TFSExtChecksum_Save is completed)");
		{
			TFSExtChecksum file;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			ret = TFSExtChecksum_Save(file);
			
			TFSExtChecksum_Delete(file);
			slimFileDeletePeer(FSEXTCHECKSUM_WORK_FILE_PATH);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(For the call in TFSExtChecksum_Load)");
		{
			TFSExtChecksum file;
			slim_int ret;
			
			JUTUtil_FSExtChecksum_CreateFile();
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSExtChecksum_FileReadPeer_30byte;
			
			ret = TFSExtChecksum_Load(file);
			SLIM_ASSERT(ret == SLIM_E_WOULDBLOCK);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
			
			TFSExtChecksum_Delete(file);
			slimFileDeletePeer(FSEXTCHECKSUM_WORK_FILE_PATH);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(For the call in TFSExtChecksum_Save)");
		{
			TFSExtChecksum file;
			slim_int ret;
			
			file = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(file);
			
			JUTUtil_FSExtChecksum_CreateHash(file, FSEXTCHECKSUM_CHECKSUM_FIX);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSExtChecksum_FileWritePeer_30byte;
			
			ret = TFSExtChecksum_Save(file);
			SLIM_ASSERT(ret == SLIM_E_WOULDBLOCK);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			TFSExtChecksum_Delete(file);
			slimFileDeletePeer(FSEXTCHECKSUM_WORK_FILE_PATH);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of FSChecksummedFile class */
void
fsextchecksum_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	/* FSChecksummedFile_New() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "FSExtChecksum_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksum_New );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksum_ItemHashProc() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "FSExtChecksum_ItemHashProc",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksum_ItemHashProc );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksum_ExtHashProc() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "FSExtChecksum_ExtHashProc",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksum_ExtHashProc );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksum_EqualProc() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "FSExtChecksum_EqualProc",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksum_EqualProc );
	SLIM_ASSERT(ret);
	
	/* TFSExtChecksum_FindChecksum() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "TFSExtChecksum_FindChecksum",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSExtChecksum_FindChecksum );
	SLIM_ASSERT(ret);
	
	/* TFSExtChecksum_InsertChecksum() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "TFSExtChecksum_InsertChecksum",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSExtChecksum_InsertChecksum );
	SLIM_ASSERT(ret);
	
	/* TFSExtChecksum_RemoveChecksum() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "TFSExtChecksum_RemoveChecksum",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSExtChecksum_RemoveChecksum );
	SLIM_ASSERT(ret);
	
	/* TFSExtChecksum_Load() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "TFSExtChecksum_Load",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSExtChecksum_Load );
	SLIM_ASSERT(ret);
	
	/* TFSExtChecksum_Save() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "TFSExtChecksum_Save",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSExtChecksum_Save );
	SLIM_ASSERT(ret);
	
	/* TFSExtChecksum_Delete() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksum", "TFSExtChecksum_Delete",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSExtChecksum_Delete );
	SLIM_ASSERT(ret);
	
	return;
}

#endif /* FS_TEST */
