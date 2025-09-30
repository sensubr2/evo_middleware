/*
 * fsextchecksummedstream_test.c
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

#include <slim/private/libamsfs/fsslimstream_p.h>
#include <slim/private/libamsfs/fsextchecksum_p.h>
#include <slim/private/libamsfs/fsextchecksummedstream_p.h>
#include <slim/package/libamsfs/fsslimfile.h>
#include <slim/private/libamsfs/fsextchecksummedfile_p.h>
#include <unittest/amsfstest/amsfstest.h>

#define FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME "csfile.dat"
#define FSEXTCHECKSUMMEDSTREAM_WORK_PREFIX "FSEXTCHECKSUMMEDSTREAM"
#define FSEXTCHECKSUMMEDSTREAM_WORK_FILE_PATH AMSFS_WORK_DIR_PATH FSEXTCHECKSUMMEDSTREAM_WORK_PREFIX FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME
#define FSEXTCHECKSUM_FILE_NAME "checksum.dat"
#define FSEXTCHECKSUM_FILE_PATH AMSFS_WORK_DIR_PATH FSEXTCHECKSUMMEDSTREAM_WORK_PREFIX FSEXTCHECKSUM_FILE_NAME

/* Test Utility Functions */
static TFSExtChecksum
JUTUtil_FSExtChecksum_New()
{
	TFSFile work_file;
	slim_int ret;
	
	work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDSTREAM_WORK_PREFIX);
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
		(TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDSTREAM_WORK_PREFIX),
		checksum);
	SLIM_ASSERT(file != slim_nil);
	ret = TFSFile_SetFileName((TFSFile)file, FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	return file;
}
static void
JUTUtil_FSExtChecksummedStream_CreateFile()
{
	TFSFile file;
	TFSStream stream;
	slim_int ret;
	
	file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDSTREAM_WORK_PREFIX);
	SLIM_ASSERT(file);
	ret = TFSFile_SetFileName(file, FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	ret = TFSStream_Write(stream, "abcdefghijklmnopqrstuvwxyz", 26);
	SLIM_ASSERT(ret >= 0);
	ret = TFSStream_Close(stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TFSStream_Delete(stream);
	TFSFile_Delete(file);
	
	return;
}
static void
JUTUtil_FSExtChecksummedStream_CreateEnptyFile()
{
	TFSFile file;
	TFSStream stream;
	slim_int ret;
	
	file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDSTREAM_WORK_PREFIX);
	SLIM_ASSERT(file);
	ret = TFSFile_SetFileName(file, FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	ret = TFSStream_Close(stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TFSStream_Delete(stream);
	TFSFile_Delete(file);
	
	return;
}
static void
JUTUtil_FSExtChecksummedStream_CreateChecksum()
{
	TFSFile file;
	TFSStream stream;
	slim_int ret;
	slim_int len;
	slim_byte buf[128];
	slim_byte *buf_offset;
	
	file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSEXTCHECKSUMMEDSTREAM_WORK_PREFIX);
	SLIM_ASSERT(file);
	ret = TFSFile_SetFileName(file, FSEXTCHECKSUM_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
	ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	buf_offset = &buf[0];
	
	FSExtChecksum_Word2Byte(buf_offset, 10);
	buf_offset += FSEXTCHECKSUM_NAME_BUFF_SIZE;
	
	slim_memcpy(buf_offset, FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME, 10);
	buf_offset += 10;
	
	FSExtChecksum_Word2Byte(buf_offset, 0x77BF9396);
	
	len = FSEXTCHECKSUM_NAME_BUFF_SIZE + 10 + AMSFS_CRC32_CHECKSUM_SIZE;
	ret = TFSStream_Write(stream, buf, len);
	SLIM_ASSERT(ret >= 0);
	ret = TFSStream_Close(stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TFSStream_Delete(stream);
	TFSFile_Delete(file);
	
	return;
}
static void
JUTUtil_FSExtChecksummedStream_DeleteChecksum()
{
	slim_int ret;
	ret = FS_slimFileDeletePeer(FSEXTCHECKSUM_FILE_PATH);
	SLIM_ASSERT(ret != -1);
	return;
}

/* Stub Functions */
slim_int
JUTStub_FSExtChecksummedStream_FileWritePeer_error(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	return -1;
}

/* Test Suite Functions */
void
JUTSuite_FSExtChecksummedStream_ChecksumInitialize(TJltUnitTest *in_unittest)
{
/* Expectation (expected_val) of check sum mentioned in this test cord                     */
/* uses the sample program that I acquired from the following homepages and calculates it. */
/*  http://kone.vis.ne.jp/program/#sample31                                                */
/*  http://oku.edu.mie-u.ac.jp/~okumura/algo/                                              */
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			slim_word checksum_val;
			slim_word expected_val;
			
			checksum_val = 0;
			expected_val = 0x8E9A7706;
			FSExtChecksummedStream_ChecksumInitialize(&checksum_val);
			JLTUNIT_ASSERT(checksum_val == 0xFFFFFFFFUL);
			FSExtChecksummedStream_ChecksumUpdate(&checksum_val, "Hello, world!", 13);
			JLTUNIT_ASSERT(checksum_val == (~expected_val & 0xFFFFFFFFUL));
			FSExtChecksummedStream_ChecksumFinalize(&checksum_val);
			JLTUNIT_ASSERT(checksum_val == expected_val);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC32 = %08X(%s)", checksum_val, "Hello, world!"));
			
			checksum_val = 0;
			expected_val = 0x77BF9396;
			FSExtChecksummedStream_ChecksumInitialize(&checksum_val);
			FSExtChecksummedStream_ChecksumUpdate(&checksum_val, "abcdefghijklmnopqrstuvwxyz", 26);
			FSExtChecksummedStream_ChecksumFinalize(&checksum_val);
			JLTUNIT_ASSERT(checksum_val == expected_val);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC32 = %08X(%s)", checksum_val, "abcdefghijklmnopqrstuvwxyz"));
			
			checksum_val = 0;
			expected_val = 0x267612EF;
			FSExtChecksummedStream_ChecksumInitialize(&checksum_val);
			FSExtChecksummedStream_ChecksumUpdate(&checksum_val, "0123456789ABCDEF", 16);
			FSExtChecksummedStream_ChecksumFinalize(&checksum_val);
			JLTUNIT_ASSERT(checksum_val == expected_val);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC32 = %08X(%s)", checksum_val, "0123456789ABCDEF"));
			
			checksum_val = 0;
			expected_val = 0x77BF9396;
			FSExtChecksummedStream_ChecksumInitialize(&checksum_val);
			FSExtChecksummedStream_ChecksumUpdate(&checksum_val, "abcde", 5);
			FSExtChecksummedStream_ChecksumUpdate(&checksum_val, "fghijklmnop", 11);
			FSExtChecksummedStream_ChecksumUpdate(&checksum_val, "qrstuvwxyz", 10);
			FSExtChecksummedStream_ChecksumFinalize(&checksum_val);
			JLTUNIT_ASSERT(checksum_val == expected_val);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC32 = %08X(%s)", checksum_val, "abcdefghijklmnopqrstuvwxyz"));
			
			checksum_val = 0;
			expected_val = 0x00000000;
			FSExtChecksummedStream_ChecksumInitialize(&checksum_val);
			FSExtChecksummedStream_ChecksumUpdate(&checksum_val, "", 0);
			FSExtChecksummedStream_ChecksumFinalize(&checksum_val);
			JLTUNIT_ASSERT(checksum_val == expected_val);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC32 = %08X(%s)", checksum_val, ""));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedStream_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			TFSFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			TFSStream transfer;
			TFSStream stream;
			iTFSExtChecksummedStream *istream;
			slim_int ret;
			TString filename;
			slim_int filesize;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ifile = TFSExtChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSExtChecksummedFile_Unlock(file);
			filename = String_NewCS(FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(filename);
			filesize = TFSFile_Size(file);
			SLIM_ASSERT(filesize >= 0);
			
			stream = slim_nil;
			stream = (TFSStream)FSExtChecksummedStream_New(transfer, checksum, filename, filesize);
			JLTUNIT_ASSERT(stream != slim_nil);
			istream = TFSExtChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fBase.fClsID == AMSFS_STREAM_ID_FSEXTCHECKSUMMEDSTREAM);
			JLTUNIT_ASSERT(istream->fTransfer == transfer);
			JLTUNIT_ASSERT(istream->fChecksum == checksum);
			JLTUNIT_ASSERT(TString_EqualTS(istream->fFileName,filename) != slim_false);
			JLTUNIT_ASSERT(istream->fFileSize == filesize);
			JLTUNIT_ASSERT(istream->fReadSize == 0);
			TFSExtChecksummedStream_Unlock(stream);
			
			TString_Delete(filename);
			TFSStream_Close(transfer);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the in_stream is slim_nil)");
		{
			TFSExtChecksum checksum;
			TFSStream stream;
			TString filename;
			
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			
			filename = String_NewCS(FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(filename);
			
			stream = (TFSStream)-1;
			stream = (TFSStream)FSExtChecksummedStream_New(slim_nil, checksum, filename, 10);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TString_Delete(filename);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When the in_checksum is slim_nil)");
		{
			TFSFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			TString filename;
			slim_int filesize;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ifile = TFSExtChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSExtChecksummedFile_Unlock(file);
			filename = String_NewCS(FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(filename);
			filesize = TFSFile_Size(file);
			SLIM_ASSERT(filesize >= 0);
			
			stream = (TFSStream)-1;
			stream = (TFSStream)FSExtChecksummedStream_New(transfer, slim_nil, filename, filesize);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TString_Delete(filename);
			TFSStream_Close(transfer);
			TFSStream_Delete(transfer);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When the in_filename is slim_nil)");
		{
			TFSFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			slim_int filesize;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ifile = TFSExtChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSExtChecksummedFile_Unlock(file);
			filesize = TFSFile_Size(file);
			SLIM_ASSERT(filesize >= 0);
			
			stream = (TFSStream)-1;
			stream = (TFSStream)FSExtChecksummedStream_New(transfer, checksum, slim_nil, filesize);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSStream_Close(transfer);
			TFSStream_Delete(transfer);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(When the in_filename is dead letter character)");
		{
			TFSFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			TString filename;
			slim_int filesize;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ifile = TFSExtChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSExtChecksummedFile_Unlock(file);
			filename = String_NewCS("");
			SLIM_ASSERT(filename);
			filesize = TFSFile_Size(file);
			SLIM_ASSERT(filesize >= 0);
			
			stream = (TFSStream)-1;
			stream = (TFSStream)FSExtChecksummedStream_New(transfer, checksum, filename, filesize);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TString_Delete(filename);
			TFSStream_Close(transfer);
			TFSStream_Delete(transfer);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(When the in_filesize is -1)");
		{
			TFSFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			TString filename;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ifile = TFSExtChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSExtChecksummedFile_Unlock(file);
			filename = String_NewCS(FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(filename);
			
			stream = (TFSStream)-1;
			stream = (TFSStream)FSExtChecksummedStream_New(transfer, checksum, filename, -1);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TString_Delete(filename);
			TFSStream_Close(transfer);
			TFSStream_Delete(transfer);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(At the instance generation failure (memory shortage))");
		{
			TFSFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			TString filename;
			slim_int filesize;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ifile = TFSExtChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSExtChecksummedFile_Unlock(file);
			filename = String_NewCS(FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(filename);
			filesize = TFSFile_Size(file);
			SLIM_ASSERT(filesize >= 0);
			
			stream = (TFSStream)-1;
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			stream = (TFSStream)FSExtChecksummedStream_New(transfer, checksum, filename, filesize);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TString_Delete(filename);
			TFSStream_Close(transfer);
			TFSStream_Delete(transfer);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(manual test)");
		{
			TFSFile file;
			iTFSExtChecksummedFile *ifile;
			TFSExtChecksum checksum;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			TString filename;
			slim_int filesize;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			
			ifile = TFSExtChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSExtChecksummedFile_Unlock(file);
			filename = String_NewCS(FSEXTCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(filename);
			filesize = TFSFile_Size(file);
			SLIM_ASSERT(filesize >= 0);
			
			stream = slim_nil;
			stream = (TFSStream)FSExtChecksummedStream_New(transfer, checksum, filename, filesize);
			
			TString_Delete(filename);
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedStream_Close(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(In case of the opening in the read mode)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(In case of the opening in the write mode)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			iTFSExtChecksummedStream *istream;
			slim_int ret;
			slim_word cs_val;
			slim_int cs_state;
			
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			istream = TFSExtChecksummedStream_Lock(stream);
			ret = TFSExtChecksum_FindChecksum(checksum, istream->fFileName, &cs_val, &cs_state);
			TFSExtChecksummedStream_Unlock(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(cs_val == 0x00000000);
			JLTUNIT_ASSERT(cs_state == FSEXTCHECKSUM_CHECKSUM_FIX);
			
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(manual test(openmode is read))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Close(stream);
			
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(manual test(openmode is write))");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Close(stream);
			
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedStream_Finalize(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			iTFSExtChecksummedStream *istream;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			istream = TFSExtChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSExtChecksummedStream_Unlock(stream);
			
			TFSExtChecksummedStream_Finalize(stream);
			
			fs_handle_free((slim_handle)stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedStream_Read(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			iTFSExtChecksummedStream *istream;
			slim_int ret;
			slim_byte buf[64];
			slim_word cs_val;
			slim_int cs_state;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Read(stream, buf, 10);
			JLTUNIT_ASSERT(ret == 10);
			JLTUNIT_ASSERT(slim_memcmp(buf, "abcdefghij", 10) == 0);
			ret = TFSExtChecksummedStream_Read(stream, buf, 10);
			JLTUNIT_ASSERT(ret == 10);
			JLTUNIT_ASSERT(slim_memcmp(buf, "klmnopqrst", 10) == 0);
			ret = TFSExtChecksummedStream_Read(stream, buf, 10);
			JLTUNIT_ASSERT(ret == 6);
			JLTUNIT_ASSERT(slim_memcmp(buf, "uvwxyz", 6) == 0);
			istream = TFSExtChecksummedStream_Lock(stream);
			ret = TFSExtChecksum_FindChecksum(checksum, istream->fFileName, &cs_val, &cs_state);
			SLIM_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(istream->fChecksumVal == cs_val);
			TFSExtChecksummedStream_Unlock(stream);
			ret = TFSExtChecksummedStream_Read(stream, buf, 10);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(In the case of empty file reading)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			slim_int ret;
			slim_byte buf[64];
			
			JUTUtil_FSExtChecksummedStream_CreateEnptyFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Read(stream, buf, 10);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(out_buf is slim_nil)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Read(stream, slim_nil, 50);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(in_len is -1)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			slim_int ret;
			slim_byte buf[64];
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Read(stream, buf, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(For unregistration checksum)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			iTFSExtChecksummedStream *istream;
			slim_int ret;
			slim_byte buf[64];
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			istream = TFSExtChecksummedStream_Lock(stream);
			ret = TFSExtChecksum_RemoveChecksum(checksum, istream->fFileName);
			TFSExtChecksummedStream_Unlock(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Read(stream, buf, 50);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(For injustice the value of checksum)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			iTFSExtChecksummedStream *istream;
			slim_int ret;
			slim_byte buf[64];
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			istream = TFSExtChecksummedStream_Lock(stream);
			ret = TFSExtChecksum_InsertChecksum(checksum, istream->fFileName, 0x12345678, FSEXTCHECKSUM_CHECKSUM_FIX);
			TFSExtChecksummedStream_Unlock(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Read(stream, buf, 50);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedStream_Seek(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedStream_CreateFile();
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Seek(stream, 10, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTSUPPORTED);
			
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSExtChecksummedStream_Write(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			iTFSExtChecksummedStream *istream;
			slim_int ret;
			slim_word cs_val;
			
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(ret == 7);
			FSExtChecksummedStream_ChecksumInitialize(&cs_val);
			FSExtChecksummedStream_ChecksumUpdate(&cs_val, "abcdefg", 7);
			istream = TFSExtChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fChecksumVal == cs_val);
			
			TFSStream_Close(stream);
			FSExtChecksummedStream_ChecksumFinalize(&cs_val);
			JLTUNIT_ASSERT(istream->fChecksumVal == cs_val);
			TFSExtChecksummedStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the write size is 0byte)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			iTFSExtChecksummedStream *istream;
			slim_int ret;
			slim_word cs_val;
			
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSExtChecksummedStream_Write(stream, "", 0);
			JLTUNIT_ASSERT(ret == 0);
			FSExtChecksummedStream_ChecksumInitialize(&cs_val);
			FSExtChecksummedStream_ChecksumUpdate(&cs_val, "", 0);
			istream = TFSExtChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fChecksumVal == cs_val);
			
			TFSStream_Close(stream);
			FSExtChecksummedStream_ChecksumFinalize(&cs_val);
			JLTUNIT_ASSERT(istream->fChecksumVal == cs_val);
			TFSExtChecksummedStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When failing in the real data writing)");
		{
			TFSFile file;
			TFSExtChecksum checksum;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_FSExtChecksummedStream_CreateChecksum();
			checksum = JUTUtil_FSExtChecksum_New();
			file = JUTUtil_FSExtChecksummedFile_New(checksum);
			ret = TFSExtChecksum_Load(checksum);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSExtChecksummedStream_FileWritePeer_error;
			
			ret = TFSExtChecksummedStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			JUTUtil_FSExtChecksummedStream_DeleteChecksum();
			TFSExtChecksum_Delete(checksum);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of FSExtChecksummedStream class */
void
fsextchecksummedstream_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	/* FSChecksummedStream_ChecksumInitialize() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedStream", "FSExtChecksummedStream_ChecksumInitialize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedStream_ChecksumInitialize );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedStream_New() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedStream", "FSExtChecksummedStream_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedStream_New );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedStream_Close() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedStream", "FSExtChecksummedStream_Close",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedStream_Close );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedStream_Finalize() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedStream", "FSExtChecksummedStream_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedStream_Finalize );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedStream_Read() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedStream", "FSExtChecksummedStream_Read",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedStream_Read );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedStream_Seek() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedStream", "FSExtChecksummedStream_Seek",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedStream_Seek );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedStream_Write() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSExtChecksummedStream", "FSExtChecksummedStream_Write",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSExtChecksummedStream_Write );
	SLIM_ASSERT(ret);
	
	return;
}

#endif /* FS_TEST */
