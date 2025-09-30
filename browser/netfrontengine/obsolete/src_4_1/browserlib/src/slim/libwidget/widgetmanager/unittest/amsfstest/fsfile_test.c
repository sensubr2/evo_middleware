/*
 * fsfile_test.c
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
#include <slim/private/libamsfs/fsfile_p.h>
#include <slim/private/libamsfs/fsstream_p.h>
#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/private/libamsfs/fsslimstream_p.h>

static const slim_char *const gConstFileName1 = SLIM_T("jvctree1.sys");
static const slim_char *const gConstFileName2 = SLIM_T("jvctree2.sys");

/* CallBack for TFSFile_Finalize() */
static void
JUTCallBack_TFSFile_Finalize(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Finalize);
}

/* CallBack for TFSFile_SetFileName() */
static slim_int
JUTCallBack_TFSFile_SetFileName_Normal(TFSFile self, const slim_char *in_filename)
{
	JLTUNIT_ASSERT(in_filename == gConstFileName1);
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_SetFileName_Normal);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_TFSFile_SetFileName_Error(TFSFile self, const slim_char *in_filename)
{
	JLTUNIT_ASSERT(in_filename == gConstFileName2);
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_SetFileName_Error);
	
	return SLIM_E_NOMEM;
}

/* CallBack for TFSFile_Exist() */
static slim_int
JUTCallBack_TFSFile_Exist_Normal(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Exist_Normal);
	
	return 1;
}

static slim_int
JUTCallBack_TFSFile_Exist_Error(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Exist_Error);
	
	return SLIM_FS_E_ILLEGAL_STATE;
}

/* CallBack for TFSFile_Open() */
static slim_int
JUTCallBack_TFSFile_Open_Normal(TFSFile self, slim_int in_mode, TFSStream *out_stream)
{
	JLTUNIT_ASSERT(in_mode == FS_OPENMODE_READ);
	*out_stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Open_Normal);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_TFSFile_Open_Error(TFSFile self, slim_int in_mode, TFSStream *out_stream)
{
	JLTUNIT_ASSERT(in_mode == FS_OPENMODE_WRITE);
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Open_Error);
	
	return SLIM_E_INVAL;
}

/* CallBack for TFSFile_Size() */
static slim_int
JUTCallBack_TFSFile_Size_Normal(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Size_Normal);
	
	return 0x10;
}

static slim_int
JUTCallBack_TFSFile_Size_Error(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Size_Error);
	
	return SLIM_FS_E_ILLEGAL_STATE;
}

/* CallBack for TFSFile_DeleteFile() */
static slim_int
JUTCallBack_TFSFile_DeleteFile_Normal(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_DeleteFile_Normal);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_TFSFile_DeleteFile_Error(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_DeleteFile_Error);
	
	return SLIM_E_NOTFOUND;
}

/* CallBack for TFSFile_Clone() */
static TFSFile
JUTCallBack_TFSFile_Clone_Normal(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Clone_Normal);
	
	return self;
}

static TFSFile
JUTCallBack_TFSFile_Clone_Error(TFSFile self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSFile_Clone_Error);
	
	return slim_nil;
}

/* Test for TFSFile_Finalize() */
static void
JUTSuite_TFSFile_Finalize(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		iTFSSLIMFile *iself;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fFinalize = JUTCallBack_TFSFile_Finalize;
			TFSSLIMFile_Unlock(file);
			TFSFile_Finalize(file);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Finalize);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSFile_SetFileName() */
static void
JUTSuite_TFSFile_SetFileName(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		iTFSSLIMFile *iself;
		slim_int     i_ret;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fSetFileName = JUTCallBack_TFSFile_SetFileName_Normal;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_SetFileName(file, gConstFileName1);
			JLTUNIT_ASSERT(i_ret == SLIM_E_OK);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_SetFileName_Normal);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fSetFileName = JUTCallBack_TFSFile_SetFileName_Error;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_SetFileName(file, gConstFileName2);
			JLTUNIT_ASSERT(i_ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_SetFileName_Error);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSFile_Exist() */
static void
JUTSuite_TFSFile_Exist(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		iTFSSLIMFile *iself;
		slim_int     i_ret;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fExist = JUTCallBack_TFSFile_Exist_Normal;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(i_ret == 1);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Exist_Normal);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fExist = JUTCallBack_TFSFile_Exist_Error;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(i_ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Exist_Error);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSFile_Open() */
static void
JUTSuite_TFSFile_Open(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		iTFSSLIMFile *iself;
		slim_int     i_ret;
		TFSStream    stream;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fOpen = JUTCallBack_TFSFile_Open_Normal;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(i_ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Open_Normal);
			fs_handle_free((slim_handle)stream);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			stream = slim_nil;
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fOpen = JUTCallBack_TFSFile_Open_Error;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(i_ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(stream == slim_nil);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Open_Error);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSFile_Size() */
static void
JUTSuite_TFSFile_Size(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		iTFSSLIMFile *iself;
		slim_int     i_ret;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fSize = JUTCallBack_TFSFile_Size_Normal;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(i_ret == 0x10);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Size_Normal);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fSize = JUTCallBack_TFSFile_Size_Error;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(i_ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Size_Error);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSFile_DeleteFile() */
static void
JUTSuite_TFSFile_DeleteFile(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		iTFSSLIMFile *iself;
		slim_int     i_ret;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fDeleteFile = JUTCallBack_TFSFile_DeleteFile_Normal;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(i_ret == SLIM_E_OK);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_DeleteFile_Normal);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fDeleteFile = JUTCallBack_TFSFile_DeleteFile_Error;
			TFSSLIMFile_Unlock(file);
			i_ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(i_ret == SLIM_E_NOTFOUND);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_DeleteFile_Error);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSFile_Clone() */
static void
JUTSuite_TFSFile_Clone(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		iTFSSLIMFile *iself;
		TFSFile      clone_file;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fClone = JUTCallBack_TFSFile_Clone_Normal;
			TFSSLIMFile_Unlock(file);
			clone_file = TFSFile_Clone(file);
			JLTUNIT_ASSERT(clone_file == file);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Clone_Normal);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fClone = JUTCallBack_TFSFile_Clone_Error;
			TFSSLIMFile_Unlock(file);
			clone_file = TFSFile_Clone(file);
			JLTUNIT_ASSERT(clone_file == slim_nil);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Clone_Error);
			
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSFile_Delete() */
static void
JUTSuite_TFSFile_Delete(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		iTFSSLIMFile *iself;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			file = (TFSFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
			SLIM_ASSERT(file != slim_nil);
			
			iself = TFSSLIMFile_Lock(file);
			iself->fBase.fVTable.fFinalize = JUTCallBack_TFSFile_Finalize;
			TFSSLIMFile_Unlock(file);
			TFSFile_Delete(file);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSFile_Finalize);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
fsfile_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSFile", "TFSFile_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSFile_Finalize);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSFile", "TFSFile_SetFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSFile_SetFileName);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSFile", "TFSFile_Exist",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSFile_Exist);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSFile", "TFSFile_Open",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSFile_Open);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSFile", "TFSFile_Size",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSFile_Size);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSFile", "TFSFile_DeleteFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSFile_DeleteFile);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSFile", "TFSFile_Clone",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSFile_Clone);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSFile", "TFSFile_Delete",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSFile_Delete);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
