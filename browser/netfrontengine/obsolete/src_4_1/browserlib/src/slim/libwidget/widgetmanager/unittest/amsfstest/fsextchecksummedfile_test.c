/*
 * fsextchecksummedfile_test.c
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

#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/private/libamsfs/fsextchecksum_p.h>
#include <slim/private/libamsfs/fsextchecksummedfile_p.h>
#include <slim/package/libamsfs/fsextchecksummedstream.h>
#include <unittest/amsfstest/amsfstest.h>

#define FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME "csfile.dat"
#define FSEXTCHECKSUMMEDFILE_WORK_PREFIX "FSEXTCHECKSUMMEDFILE"
#define FSEXTCHECKSUMMEDFILE_WORK_FILE_PATH AMSFS_WORK_DIR_PATH FSEXTCHECKSUMMEDFILE_WORK_PREFIX FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME
#define FSEXTCHECKSUM_FILE_NAME "checksum.dat"
#define FSEXTCHECKSUM_FILE_PATH AMSFS_WORK_DIR_PATH FSEXTCHECKSUMMEDFILE_WORK_PREFIX FSEXTCHECKSUM_FILE_NAME

static const slim_char *cfilename[] = {"abcdefg.dat", "hijk.dat", "lmnopqr"};
static const slim_int cname_len[] = {11, 8, 7};
static const slim_word cchecksum_val[] = {0x12345678, 0x98765432, 0x13579ACD};

/* Test Utility Functions */
static TFSExtChecksum
JUTUtil_FSExtChecksum_New()
{
	TFSFile work_file;
	slim_int ret;
	
	work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
	SLIM_ASSERT(work_file);
	ret = TFSFile_SetFileName(work_file, FSEXTCHECKSUM_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	return FSExtChecksum_New(work_file);
}
static TFSFile
JUTUtil_FSExtChecksummedFile_New(TFSExtChecksum checksum)
{
	TFSFile file;
	slim_int ret;
	
	file = (TFSFile)FSExtChecksummedFile_New(
		(TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX),
		checksum);
	SLIM_ASSERT(file != slim_nil);
	ret = TFSExtChecksummedFile_SetFileName((TFSFile)file, FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	return file;
}
static void
JUTUtil_FSExtChecksummedFile_CreateFile(slim_char *in_buf, slim_int in_len)
{
	TFSFile file;
	TFSStream stream;
	slim_int ret;
	
	file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
	SLIM_ASSERT(file);
	ret = TFSFile_SetFileName(file, FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	ret = TFSStream_Write(stream, in_buf, in_len);
	SLIM_ASSERT(ret >= 0);
	ret = TFSStream_Close(stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TFSStream_Delete(stream);
	TFSFile_Delete(file);
	
	return;
}
static void
JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_bool regist)
{
	TFSFile file;
	TFSStream stream;
	slim_int ret;
	slim_int i;
	slim_int len;
	slim_byte buf[128];
	slim_byte *buf_offset;
	
	file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
	SLIM_ASSERT(file);
	ret = TFSFile_SetFileName(file, FSEXTCHECKSUM_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	for (i = 0; i < 3; i++) {
		buf_offset = &buf[0];
		
		FSExtChecksum_Word2Byte(buf_offset, cname_len[i]);
		buf_offset += FSEXTCHECKSUM_NAME_BUFF_SIZE;
		
		slim_memcpy(buf_offset, (slim_byte*)cfilename[i], cname_len[i]);
		buf_offset += cname_len[i];
		
		FSExtChecksum_Word2Byte(buf_offset, cchecksum_val[i]);
		
		len = FSEXTCHECKSUM_NAME_BUFF_SIZE + cname_len[i] + AMSFS_CRC32_CHECKSUM_SIZE;
		ret = TFSStream_Write(stream, buf, len);
		SLIM_ASSERT(ret >= 0);
	}
	if (regist != slim_false) {
		buf_offset = &buf[0];
		
		FSExtChecksum_Word2Byte(buf_offset, 10);
		buf_offset += FSEXTCHECKSUM_NAME_BUFF_SIZE;
		
		slim_memcpy(buf_offset, FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME, 10);
		buf_offset += 10;
		
		FSExtChecksum_Word2Byte(buf_offset, 0x45671234);
		
		len = FSEXTCHECKSUM_NAME_BUFF_SIZE + 10 + AMSFS_CRC32_CHECKSUM_SIZE;
		ret = TFSStream_Write(stream, buf, len);
		SLIM_ASSERT(ret >= 0);
	}
	ret = TFSStream_Close(stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TFSStream_Delete(stream);
	TFSFile_Delete(file);
	
	return;
}
static void
JUTUtil_FSExtChecksummedFile_DeleteChecksum()
{
	slim_int ret;
	ret = FS_slimFileDeletePeer(FSEXTCHECKSUM_FILE_PATH);
	SLIM_ASSERT(ret != -1);
	return;
}

/* Stub Functions */

/* Test Suite Functions */
void
JUTSuite_FSExtChecksummedFile_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			TFSExtChecksummedFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			TFSFile work_file;
			iTFSSLIMFile *itran;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = FSExtChecksummedFile_New(work_file, checksum);
			JLTUNIT_ASSERT(file != slim_nil);
			ifile = TFSExtChecksummedFile_Lock(file);
			JLTUNIT_ASSERT(ifile->fTransfer == work_file);
			JLTUNIT_ASSERT(ifile->fChecksum == checksum);
			JLTUNIT_ASSERT(ifile->fBase.fClsID == AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
			itran = TFSSLIMFile_Lock(ifile->fTransfer);
			JLTUNIT_ASSERT(itran->fBase.fClsID == AMSFS_FILE_ID_FSSLIMFILE);
			
			TFSSLIMFile_Unlock(ifile->fTransfer);
			TFSExtChecksummedFile_Unlock(file);
			TFSFile_Delete((TFSFile)file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the TFSFile instance is slim_nil)");
		{
			TFSExtChecksummedFile file;
			TFSExtChecksum checksum;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			
			file = FSExtChecksummedFile_New(slim_nil, checksum);
			JLTUNIT_ASSERT(file == slim_nil);
			
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When the TFSExtChecksum is slim_nill)");
		{
			TFSExtChecksummedFile file;
			TFSFile work_file;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = FSExtChecksummedFile_New(work_file, slim_nil);
			JLTUNIT_ASSERT(file == slim_nil);
			
			TFSFile_Delete(work_file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(In case of memory shortage)");
		{
			TFSExtChecksummedFile file;
			TFSExtChecksum checksum;
			TFSFile work_file;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			file = FSExtChecksummedFile_New(work_file, checksum);
			JLTUNIT_ASSERT(file == slim_nil);
			TFSFile_Delete(work_file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedFile_Finalize(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Before doing SetFileName)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)FSExtChecksummedFile_New(
				(TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX),
				checksum);
			SLIM_ASSERT(file);
			
			TFSExtChecksummedFile_Finalize(file);
			fs_handle_free((slim_handle)file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(After doing SetFileName)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)FSExtChecksummedFile_New(
				(TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX),
				checksum);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSExtChecksummedFile_Finalize(file);
			fs_handle_free((slim_handle)file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedFile_SetFileName(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			TFSExtChecksummedFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			iTFSSLIMFile *itran;
			slim_int ret;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			
			file = FSExtChecksummedFile_New(
				(TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX),
				checksum);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSExtChecksummedFile_SetFileName((TFSFile)file, FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ifile = TFSExtChecksummedFile_Lock(file);
			itran = TFSSLIMFile_Lock(ifile->fTransfer);
			JLTUNIT_ASSERT(TString_EqualCS(itran->fFilepath, FSEXTCHECKSUMMEDFILE_WORK_FILE_PATH) != slim_false);
			TFSSLIMFile_Unlock(ifile->fTransfer);
			JLTUNIT_ASSERT(TString_EqualCS(ifile->fFileName, FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME) != slim_false);
			TFSExtChecksummedFile_Unlock(file);
			TFSFile_Delete((TFSFile)file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the in_filename is slim_nill)");
		{
			TFSExtChecksummedFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			
			file = FSExtChecksummedFile_New(
				(TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX),
				checksum);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSExtChecksummedFile_SetFileName((TFSFile)file, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSFile_Delete((TFSFile)file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(manual test)");
		{
			TFSExtChecksummedFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			
			file = FSExtChecksummedFile_New(
				(TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX),
				checksum);
			SLIM_ASSERT(file != slim_nil);
			
			ret = TFSExtChecksummedFile_SetFileName((TFSFile)file, FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			
			TFSFile_Delete((TFSFile)file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedFile_Exist(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the file exists)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ret = TFSExtChecksummedFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the file doesn't exist)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ret = TFSExtChecksummedFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedFile_Size(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the file exists)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ret = TFSExtChecksummedFile_Size(file);
			JLTUNIT_ASSERT(ret == 7);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the file doesn't exist)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ret = TFSExtChecksummedFile_Size(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedFile_Open(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When opening in the reading mode(Checksum has been registered))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TFSStream stream;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_true);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSExtChecksummedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When opening in the writing mode(Checksum has been registered))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TFSStream stream;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_true);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSExtChecksummedFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(When opening in the writing mode(checksum unregistration))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TFSStream stream;
			TString filename;
			slim_word cs_val;
			slim_int cs_state;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_false);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSExtChecksummedFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			filename = String_NewCS(FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			ret = TFSExtChecksum_FindChecksum(checksum, filename, &cs_val, &cs_state);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(cs_val == 0);
			JLTUNIT_ASSERT(cs_state == FSEXTCHECKSUM_CHECKSUM_NOT_FIX);
			
			TString_Delete(filename);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_mode is illegal)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TFSStream stream;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_true);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = (TFSStream)-1;
			ret = TFSExtChecksummedFile_Open(file, -1, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When opening in the reading mode(checksum unregistration))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TFSStream stream;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_false);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = (TFSStream)-1;
			ret = TFSExtChecksummedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When failing in the generation of TFSExtChecksummedStream)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TFSStream stream;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_true);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			stream = (TFSStream)-1;
			ret = TFSExtChecksummedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(manual test)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TFSStream stream;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_false);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = (TFSStream)-1;
			ret = TFSExtChecksummedFile_Open(file, FS_OPENMODE_WRITE, &stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedFile_DeleteFile(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(The file exists and checksum is already registered to the hash ))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TString filename;
			slim_word cs_val;
			slim_int cs_state;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_true);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			filename = String_NewCS(FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			ret = TFSExtChecksum_FindChecksum(checksum, filename, &cs_val, &cs_state);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TString_Delete(filename);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(The file exists and checksum is not already registered to the hash ))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TString filename;
			slim_word cs_val;
			slim_int cs_state;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_false);
			JUTUtil_FSExtChecksummedFile_CreateFile("abcdefg", 7);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			filename = String_NewCS(FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			ret = TFSExtChecksum_FindChecksum(checksum, filename, &cs_val, &cs_state);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TString_Delete(filename);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(The file doesn't exist and it to the hash for the registration ending))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TString filename;
			slim_word cs_val;
			slim_int cs_state;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_true);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			filename = String_NewCS(FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			ret = TFSExtChecksum_FindChecksum(checksum, filename, &cs_val, &cs_state);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TString_Delete(filename);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(The file doesn't exist and it to the hash for unregistration))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			TString filename;
			slim_word cs_val;
			slim_int cs_state;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_false);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			filename = String_NewCS(FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			ret = TFSExtChecksum_FindChecksum(checksum, filename, &cs_val, &cs_state);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TString_Delete(filename);
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(manual test))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedFile_CreateChecksum(slim_false);
			checksum = JUTUtil_FSExtChecksum_New();
			SLIM_ASSERT(checksum);
			file = (TFSFile)JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedFile_DeleteFile(file);
			
			TFSFile_Delete((TFSFile)file);
			JUTUtil_FSExtChecksummedFile_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedFile_Clone(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile work_file;
			TFSFile file;
			TFSFile clone;
			TFSExtChecksum checksum;
			iTFSExtChecksummedFile *iclone;
			iTFSSLIMFile *itran;
			
			checksum = JUTUtil_FSExtChecksum_New();
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			file = (TFSFile)FSExtChecksummedFile_New(work_file, checksum);
			SLIM_ASSERT(file);
			
			clone = TFSExtChecksummedFile_Clone(file);
			JLTUNIT_ASSERT(clone != slim_nil);
			iclone = TFSExtChecksummedFile_Lock(clone);
			JLTUNIT_ASSERT(iclone->fChecksum == checksum);
			JLTUNIT_ASSERT(iclone->fBase.fClsID == AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
			itran = TFSSLIMFile_Lock(iclone->fTransfer);
			JLTUNIT_ASSERT(itran->fBase.fClsID == AMSFS_FILE_ID_FSSLIMFILE);
			
			TFSSLIMFile_Unlock(iclone->fTransfer);
			TFSExtChecksummedFile_Unlock(clone);
			TFSFile_Delete(clone);
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When TFSFile_Clone terminates abnormally)");
		{
			TFSFile work_file;
			TFSFile file;
			TFSFile clone;
			TFSExtChecksum checksum;
			slim_int ret;
			
			checksum = JUTUtil_FSExtChecksum_New();
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			file = (TFSFile)FSExtChecksummedFile_New(work_file, checksum);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file,FSEXTCHECKSUMMEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			clone = (TFSFile)-1;
			clone = TFSExtChecksummedFile_Clone(file);
			JLTUNIT_ASSERT(clone == slim_nil);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When FSExtChecksummedFile_New terminates abnormally)");
		{
			TFSFile work_file;
			TFSFile file;
			TFSFile clone;
			TFSExtChecksum checksum;
			
			checksum = JUTUtil_FSExtChecksum_New();
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			file = (TFSFile)FSExtChecksummedFile_New(work_file, checksum);
			SLIM_ASSERT(file);
			
			clone = (TFSFile)-1;
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			clone = TFSExtChecksummedFile_Clone(file);
			JLTUNIT_ASSERT(clone == slim_nil);
			
			TFSFile_Delete(file);
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of FSExtChecksummedFile class */
void
fsextchecksummedfile_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	/* FSExtChecksummedFile_New() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedFile", "FSExtChecksummedFile_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedFile_New );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksummedFile_Finalize() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedFile", "FSExtChecksummedFile_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedFile_Finalize );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksummedFile_SetFileName() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedFile", "FSExtChecksummedFile_SetFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedFile_SetFileName );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksummedFile_Exist() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedFile", "FSExtChecksummedFile_Exist",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedFile_Exist );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksummedFile_Size() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedFile", "FSExtChecksummedFile_Size",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedFile_Size );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksummedFile_Open() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedFile", "FSExtChecksummedFile_Open",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedFile_Open );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksummedFile_DeleteFile() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedFile", "FSExtChecksummedFile_DeleteFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedFile_DeleteFile );
	SLIM_ASSERT(ret);
	
	/* FSExtChecksummedFile_Clone() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedFile", "FSExtChecksummedFile_Clone",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedFile_Clone );
	SLIM_ASSERT(ret);
	
	return;
}

#endif /* FS_TEST */
