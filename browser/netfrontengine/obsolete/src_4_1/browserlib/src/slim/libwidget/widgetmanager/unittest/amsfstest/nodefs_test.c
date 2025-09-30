/*
 * nodefs_test.c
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
#include <slim/private/libamsfs/fstransaction_p.h>

#define NODEFS_PREFIX           "NodeFS"
#define NODEFS_TREE_FILE_NAME   "tree"
#define NODEFS_FOLDER_FILE_NAME "name"
#define NODEFS_TREE_FILE_PATH   AMSFS_WORK_DIR_PATH NODEFS_PREFIX NODEFS_TREE_FILE_NAME
#define NODEFS_NAME_FILE_PATH   AMSFS_WORK_DIR_PATH NODEFS_PREFIX NODEFS_FOLDER_FILE_NAME

#define FSTRANSACTEDFILE_PREFIX   "FSTransaction"
#define FSTRANSACTION_LOCK_FILE_F "LockFile.F"
#define FSTRANSACTION_LOCK_FILE_B "LockFile.B"

#define NODEFS_WORK_TREE_FILEA1_PATH NODEFS_TREE_FILE_PATH "a1" 
#define NODEFS_WORK_TREE_FILEB1_PATH NODEFS_TREE_FILE_PATH "b1"
#define NODEFS_WORK_NAME_FILEA1_PATH NODEFS_NAME_FILE_PATH "a1"
#define NODEFS_WORK_NAME_FILEB1_PATH NODEFS_NAME_FILE_PATH "b1"

#define NODEFS_USER_TYPE1       1
#define NODEFS_CREATE_FOLDER_NAME "NodeFSFolder_Folder"
#define NODEFS_LONG_FOLDER_NAME SLIM_T("0123456789012345678901234567890123456789012345678901234567\
890123456789012345678901234567890123456789")

#define AppIdx(iself, id)    iTNodeFS_AppID2TableIdx(iself, id)
#define FolderIdx(iself, id) iTNodeFS_FolderID2TableIdx(iself, id)

typedef struct TNodeContext_ {
	int fNum;
} TNodeContext;

typedef struct TNodeUserData_ {
	TString fMsg;
} TNodeUserData;

typedef struct {
	slim_int fFilePeerCallCount;
} TNodeFS_TestParam;

static slim_int
JUTStub_NodeFS_FileReadPeer(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	TNodeFS_TestParam *test_param;
	
	test_param = (TNodeFS_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount < 0) {
		return -1;
	}
	return slimFileReadPeer(in_desc, out_buf, in_len);
}

static slim_int
JUTStub_NodeFS_FileWritePeer(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	TNodeFS_TestParam *test_param;
	
	test_param = (TNodeFS_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount < 0) {
		return -1;
	}
	return slimFileWritePeer(in_desc, in_buf, in_len);
}

static void
JUTStub_NodeFS_FinalizeProc(slim_opaque in_context, TNodeFSNode in_node)
{
	return;
}

static void
JUTStub_NodeFS_FinalizeCustomProc(slim_opaque in_context, TNodeFSNode in_node)
{
	iTNodeFSNode  *inode;
	TNodeContext  *context;
	TNodeUserData *userdata;
	
	SLIM_ASSERT(in_context);
	SLIM_ASSERT(in_node);
	
	context = (TNodeContext *)in_context;
	JLTUNIT_ASSERT(context->fNum == 1234);
	
	inode = TNodeFSNode_Lock(in_node);
	userdata = (TNodeUserData *)inode->fUserData;
	if (userdata) {
		TString_Delete(userdata->fMsg);
	}
	TNodeFSNode_Unlock(in_node);
	
	return;
}

static void
JUTUtil_NodeFS_SetDefaultConfig(TNodeFSConfig *in_config)
{
	in_config->fBaseDir = fs_memory_alloc(256);
	SLIM_ASSERT(in_config->fBaseDir);
	
	in_config->fBasePrefix = fs_memory_alloc(256);
	SLIM_ASSERT(in_config->fBasePrefix);
	
	in_config->fTreeFileName = fs_memory_alloc(256);
	SLIM_ASSERT(in_config->fTreeFileName);
	
	in_config->fNameFileName = fs_memory_alloc(256);
	SLIM_ASSERT(in_config->fNameFileName);
	
	slim_memset(in_config->fBaseDir, 0x00, 256);
	slim_memset(in_config->fBasePrefix, 0x00, 256);
	slim_memset(in_config->fTreeFileName, 0x00, 256);
	slim_memset(in_config->fNameFileName, 0x00, 256);
	
	slim_strcpy(in_config->fBaseDir, AMSFS_WORK_DIR_PATH);
	slim_strcpy(in_config->fBasePrefix, NODEFS_PREFIX);
	slim_strcpy(in_config->fTreeFileName, NODEFS_TREE_FILE_NAME);
	slim_strcpy(in_config->fNameFileName, NODEFS_FOLDER_FILE_NAME);
	
	in_config->fMaxAppCount             = 100;
	in_config->fMaxFolderCount          = 100;
	in_config->fMaxFolderNameLen        = 16;
	in_config->fProgressBlockSize       = 16;
	in_config->fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeProc;
	in_config->fNodeFinalizeProcContext = slim_nil;
}

static void
JUTUtil_NodeFS_ClearConfig(TNodeFSConfig *in_config)
{
	fs_memory_free(in_config->fBaseDir);
	fs_memory_free(in_config->fBasePrefix);
	fs_memory_free(in_config->fTreeFileName);
	fs_memory_free(in_config->fNameFileName);
}

static TFSTransaction
JUTUtil_FSTransaction_Create_Transaction(TFSFile *out_lokf, TFSFile *out_lokb)
{
	TFSTransaction tra;
	slim_int ret;
	
	*out_lokf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_PREFIX);
	SLIM_ASSERT(out_lokf != slim_nil);
	ret = TFSFile_SetFileName(*out_lokf, FSTRANSACTION_LOCK_FILE_F);
	SLIM_ASSERT(ret == SLIM_E_OK);
	*out_lokb = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_PREFIX);
	SLIM_ASSERT(out_lokb != slim_nil);
	ret = TFSFile_SetFileName(*out_lokb, FSTRANSACTION_LOCK_FILE_B);
	SLIM_ASSERT(ret == SLIM_E_OK);
			
	tra = FSTransaction_New(*out_lokf, *out_lokb);
	SLIM_ASSERT(tra != slim_nil);
			
	return tra;
}

/* Test for NodeFS_New() */
static void
JUTSuite_NodeFS_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TNodeFS       self;
		TNodeFSConfig config;
		iTNodeFS      *iself;
		TNodeContext  *context;
		slim_int      length;
		
		JLTUNIT_TESTCASE_START("normal case_01(succeeds in create of instance)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self != slim_nil);
			
			iself = TNodeFS_Lock(self);
			
			JLTUNIT_ASSERT(TNodeFS_RootFolder(self) == iself->fRoot);
			
			JLTUNIT_ASSERT(slim_strcmp(iself->fConfig.fBaseDir, config.fBaseDir) == 0);
			
			JLTUNIT_ASSERT(slim_strcmp(iself->fConfig.fBasePrefix, config.fBasePrefix) == 0);
			
			JLTUNIT_ASSERT(slim_strcmp(iself->fConfig.fTreeFileName, config.fTreeFileName) == 0);
			
			JLTUNIT_ASSERT(slim_strcmp(iself->fConfig.fNameFileName, config.fNameFileName) == 0);
			
			JLTUNIT_ASSERT(iself->fConfig.fMaxAppCount == 100);
			JLTUNIT_ASSERT(iself->fConfig.fMaxFolderCount == 100);
			JLTUNIT_ASSERT(iself->fConfig.fMaxFolderNameLen == 16);
			JLTUNIT_ASSERT(iself->fConfig.fProgressBlockSize == 16);
			JLTUNIT_ASSERT(iself->fConfig.fNodeFinalizeProc == JUTStub_NodeFS_FinalizeProc);
			context = (TNodeContext *)iself->fConfig.fNodeFinalizeProcContext;
			JLTUNIT_ASSERT(context->fNum == 1234);
			
			JLTUNIT_ASSERT(iself->fOrgNodeTbl.fTbl != slim_nil);
			JLTUNIT_ASSERT(iself->fOrgNodeTbl.fSize == iself->fConfig.fMaxAppCount + iself->fConfig.fMaxFolderCount + 1);
			JLTUNIT_ASSERT(iself->fBakNodeTbl.fTbl == slim_nil);
			JLTUNIT_ASSERT(iself->fBakNodeTbl.fSize == 0);
			
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fBakAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fBakFolderCount == 0);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fEditingFlg == slim_false);
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
			fs_memory_free(context);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(config string is no character)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			config.fBaseDir[0]      = '\0';
			config.fBasePrefix[0]   = '\0';
			config.fTreeFileName[0] = '\0';
			config.fNameFileName[0] = '\0';
			
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			iself = TNodeFS_Lock(self);
			
			length = slim_strlen(iself->fConfig.fBaseDir);
			JLTUNIT_ASSERT(length == 0);
			
			length = slim_strlen(iself->fConfig.fBasePrefix);
			JLTUNIT_ASSERT(length == 0);
			
			length = slim_strlen(iself->fConfig.fTreeFileName);
			JLTUNIT_ASSERT(length == 0);
			
			length = slim_strlen(iself->fConfig.fNameFileName);
			JLTUNIT_ASSERT(length == 0);
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(config string is slim_nil)");
		{
			config.fMaxAppCount             = 100;
			config.fMaxFolderCount          = 100;
			config.fMaxFolderNameLen        = 16;
			config.fProgressBlockSize       = 16;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeProc;
			config.fNodeFinalizeProcContext = slim_nil;
			config.fBaseDir                 = slim_nil;
			config.fBasePrefix              = slim_nil;
			config.fTreeFileName            = slim_nil;
			config.fNameFileName            = slim_nil;
			
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self != slim_nil);
			
			iself = TNodeFS_Lock(self);
			
			length = slim_strlen(iself->fConfig.fBaseDir);
			JLTUNIT_ASSERT(length == 0);
			
			length = slim_strlen(iself->fConfig.fBasePrefix);
			JLTUNIT_ASSERT(length == 0);
			
			length = slim_strlen(iself->fConfig.fTreeFileName);
			JLTUNIT_ASSERT(length == 0);
			
			length = slim_strlen(iself->fConfig.fNameFileName);
			JLTUNIT_ASSERT(length == 0);
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01([config data error] fMaxAppCount <= 0)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			config.fMaxAppCount = 0;
			
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02([config data error] fMaxFolderCount <= 0)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			config.fMaxFolderCount = 0;
			
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03([config data error] fMaxFolderNameLen < 0)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			config.fMaxFolderNameLen = -1;
			
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04([config data error] fProgressBlockSize <= 0)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			config.fProgressBlockSize = 0;
			
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(fails in create of instance)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_06(fails in create of fBaseDir)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_07(fails in create of fBasePrefix)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(2);
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_08(fails in create of fTreeFileName)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(3);
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_09(fails in create of fNameFileName)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(4);
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_10(fails in initialize of node table)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(5);
			self = NodeFS_New(&config);
			JLTUNIT_ASSERT(self == slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TNodeFS_CreateRootFolder() */
static void
JUTSuite_TNodeFS_CreateRootFolder(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TNodeFS        self;
		TNodeFSConfig  config;
		TNodeFSNode    node;
		TNodeFSNode    work_node;
		TNodeFSNode    *node_tbl;
		iTNodeFS       *iself;
		iTNodeFSFolder *iroot;
		slim_int       ret;
		slim_pix       pix;
		slim_bool      bool_flg;
		
		JLTUNIT_TESTCASE_START("normal case_01(succeeds in making the root folder)");
		{
			TNodeContext  *context;
			TNodeUserData userdata;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			userdata.fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			iself = TNodeFS_Lock(self);
			
			iself->fEditingFlg = slim_true;
			bool_flg = TOpaqueList_Initialize(&iself->fAddNodeList);
			SLIM_ASSERT(bool_flg);
			
			ret = TNodeFS_CreateRootFolder(self);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(iself->fRoot != NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fFolderCount == 1);
			
			iroot = TNodeFSFolder_Lock(iself->fRoot);
			
			iroot->fBase.fUserData = (slim_opaque)&userdata;
			
			JLTUNIT_ASSERT(iroot->fBase.fID == -1);
			JLTUNIT_ASSERT(iroot->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(iroot->fBase.fUserType == 0);
			JLTUNIT_ASSERT(iroot->fBase.fParent == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iroot->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(iroot->fBase.fUserData == (slim_opaque)&userdata);
			
			node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			pix = TOpaqueList_Append(&iroot->fChildList, (slim_opaque)node);
			SLIM_ASSERT(pix != slim_pix_nil);
			pix = TOpaqueList_First(&iroot->fChildList);
			work_node = (TNodeFSNode)TOpaqueList_GetItem(&iroot->fChildList, pix);
			JLTUNIT_ASSERT(node == work_node);
			fs_handle_free((slim_handle)node);
			
			pix = TOpaqueList_First(&iself->fAddNodeList);
			work_node = (TNodeFSNode)TOpaqueList_GetItem(&iself->fAddNodeList, pix);
			JLTUNIT_ASSERT((TNodeFSFolder)work_node == iself->fRoot);
			JLTUNIT_ASSERT(TString_EqualCS(iroot->fFolderName, SLIM_T("")));
			
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, iroot->fBase.fID)] ==
				(TNodeFSNode)iself->fRoot);
			node_tbl[FolderIdx(iself, iroot->fBase.fID)] = NODEFS_NODE_NIL;
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			
			TNodeFSFolder_Unlock(iself->fRoot);
			
			TNodeFS_FinalizeNodeList(self, &iself->fAddNodeList);
			TOpaqueList_Finalize(&iself->fAddNodeList);
			iself->fEditingFlg = slim_false;
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(fails in making the root folder because editing not started)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFS_Lock(self);
			
			iself->fEditingFlg = slim_false;
			bool_flg = TOpaqueList_Initialize(&iself->fAddNodeList);
			SLIM_ASSERT(bool_flg);
			
			ret = TNodeFS_CreateRootFolder(self);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			JUTUtil_NodeFS_ClearConfig(&config);
			
			TOpaqueList_Finalize(&iself->fAddNodeList);
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(fails in making the root folder because loading incomplete ends)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			iself = TNodeFS_Lock(self);
			
			iself->fEditingFlg      = slim_true;
			iself->fLoadCompleteFlg = slim_true;
			bool_flg = TOpaqueList_Initialize(&iself->fAddNodeList);
			SLIM_ASSERT(bool_flg);
			
			ret = TNodeFS_CreateRootFolder(self);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TOpaqueList_Finalize(&iself->fAddNodeList);
			iself->fEditingFlg = slim_false;
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(fails in making the root folder because It has already been made)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			iself = TNodeFS_Lock(self);
			
			iself->fEditingFlg = slim_true;
			bool_flg = TOpaqueList_Initialize(&iself->fAddNodeList);
			SLIM_ASSERT(bool_flg);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TOpaqueList_Finalize(&iself->fAddNodeList);
			iself->fEditingFlg = slim_false;
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(fails in making the root folder because memory shortage)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			iself = TNodeFS_Lock(self);
			
			iself->fEditingFlg = slim_true;
			bool_flg = TOpaqueList_Initialize(&iself->fAddNodeList);
			SLIM_ASSERT(bool_flg);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TNodeFS_CreateRootFolder(self);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			TOpaqueList_Finalize(&iself->fAddNodeList);
			iself->fEditingFlg = slim_false;
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
#ifdef FS_TEST_MANUAL
		JLTUNIT_TESTCASE_START("manual test_01");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			iself = TNodeFS_Lock(self);
			
			iself->fEditingFlg = slim_true;
			bool_flg = TOpaqueList_Initialize(&iself->fAddNodeList);
			SLIM_ASSERT(bool_flg);
			
			ret = TNodeFS_CreateRootFolder(self);
			
			TOpaqueList_Finalize(&iself->fAddNodeList);
			iself->fEditingFlg = slim_false;
			
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
#endif /* FS_TEST_MANUAL */
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for NodeFS_ID2Name() */
static void
JUTSuite_NodeFS_ID2Name(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		slim_char buf[NODEFS_ID2NAME_BUFSIZE];
		
		JLTUNIT_TESTCASE_START("normal case_01(creates it with the ID by a positive number of one digits)");
		{
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, 1, SLIM_T(".jam")), SLIM_T("0001.jam")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("0001.jam")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(creates it with the ID by a positive number of three digits)");
		{
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, 111, SLIM_T(".jam")), SLIM_T("0111.jam")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("0111.jam")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(creates it with the ID by a positive number of four digits)");
		{
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, 1111, SLIM_T(".jam")), SLIM_T("1111.jam")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("1111.jam")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_04(creates it with the ID by a negative number of one digits)");
		{
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, -1, SLIM_T(".jam")), SLIM_T("0001.jam")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("0001.jam")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_05(creates it with the ID by a negative number of three digits)");
		{
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, -111, SLIM_T(".jam")), SLIM_T("0111.jam")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("0111.jam")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_06(creates it with the ID by a negative number of four digits)");
		{
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, -1111, SLIM_T(".jam")), SLIM_T("1111.jam")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("1111.jam")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_07(creates it with the no extension)");
		{
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, 1, SLIM_T("")), SLIM_T("0001")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("0001")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_08(creates it with the extension by number of one digits)");
		{
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, 1, SLIM_T(".")), SLIM_T("0001.")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("0001.")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(It fails because the input id exceeds five digits)");
		{
			buf[0] = '\0'; 
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, 11111, SLIM_T(".jam")), SLIM_T("")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("")) == 0);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(It fails because the input extension exceeds five digits)");
		{
			buf[0] = '\0'; 
			JLTUNIT_ASSERT(slim_strcmp(NodeFS_ID2Name(buf, 1, SLIM_T(".jamz")), SLIM_T("")) == 0);
			JLTUNIT_ASSERT(slim_strcmp(buf, SLIM_T("")) == 0);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
JUTSuite_TNodeFS_DeleteNode(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case_01(Node List From Delete (Set fAddNodeList))");
		{
			TNodeFSNode   node, dummy, *node_tbl;
			TNodeFS       self;
			TNodeFSFolder folder;
			iTNodeFSNode   *i_node;
			iTNodeFS       *iself;
			iTNodeFSFolder *i_folder;
			slim_pix w_pix;
			slim_int ret;
			
			dummy = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy != slim_nil);
			node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(node != slim_nil);
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			iself = TNodeFS_Lock(self);
			iself->fConfig.fNodeFinalizeProc = slim_nil;
			iself->fEditingFlg = slim_true;
			iself->fAppCount = 2;
			iself->fOrgNodeTbl.fSize     = 10 + 10 + 1;
			iself->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * iself->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy;
			node_tbl[AppIdx(iself, 2)] = node;
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&iself->fAddNodeList);
			w_pix = TOpaqueList_Append(&iself->fAddNodeList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			w_pix = TOpaqueList_Append(&iself->fAddNodeList,  (slim_opaque)(node));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFS_Unlock(self);
			
			i_folder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&i_folder->fChildList);
			w_pix = TOpaqueList_Append(&i_folder->fChildList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			w_pix = TOpaqueList_Append(&i_folder->fChildList,  (slim_opaque)(node));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);

			i_node = TNodeFSNode_Lock(node);
			i_node->fType = AMSFS_TREE_NODE_TYPE_APP;
			i_node->fID = 2;
			i_node->fFileSystem = self;
			i_node->fParent = folder;
			TNodeFSNode_Unlock(node);

			ret = TNodeFS_DeleteNode(self, node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fAppCount == 1);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] == dummy);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == NODEFS_NODE_NIL);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TObjectList_Length(&iself->fAddNodeList) == 1);
			w_pix = TObjectList_First(&iself->fAddNodeList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&iself->fAddNodeList, w_pix) == dummy);
			TNodeFS_Unlock(self);

			i_folder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(TObjectList_Length(&i_folder->fChildList) == 1);
			w_pix = TObjectList_First(&i_folder->fChildList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&i_folder->fChildList, w_pix) == dummy);
			TNodeFSFolder_Unlock(folder);

			i_folder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&i_folder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			iself = TNodeFS_Lock(self);
			TOpaqueList_Finalize(&iself->fAddNodeList);
			fs_handle_free(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(folder));
			fs_handle_free((slim_handle)(dummy));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(Node List From Delete (Not Set fAddNodeList))");
		{
			TNodeFSNode   node, dummy, *node_tbl;
			TNodeFS       self;
			TNodeFSFolder folder;
			iTNodeFSNode   *i_node;
			iTNodeFS       *iself;
			iTNodeFSFolder *i_folder;
			slim_pix w_pix;
			slim_int ret;
			
			dummy = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy != slim_nil);
			node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(node != slim_nil);
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			iself = TNodeFS_Lock(self);
			iself->fConfig.fNodeFinalizeProc = slim_nil;
			iself->fEditingFlg = slim_true;
			iself->fAppCount = 2;
			iself->fOrgNodeTbl.fSize     = 10 + 10 + 1;
			iself->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * iself->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy;
			node_tbl[AppIdx(iself, 2)] = node;
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&iself->fAddNodeList);
			TOpaqueList_Initialize(&iself->fDelNodeList);
			w_pix = TOpaqueList_Append(&iself->fAddNodeList,  (slim_opaque)(dummy));
			TNodeFS_Unlock(self);
			
			i_folder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&i_folder->fChildList);
			w_pix = TOpaqueList_Append(&i_folder->fChildList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			w_pix = TOpaqueList_Append(&i_folder->fChildList,  (slim_opaque)(node));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);

			i_node = TNodeFSNode_Lock(node);
			i_node->fType = AMSFS_TREE_NODE_TYPE_APP;
			i_node->fID = 2;
			i_node->fFileSystem = self;
			i_node->fParent = folder;
			TNodeFSNode_Unlock(node);

			ret = TNodeFS_DeleteNode(self, node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fAppCount == 1);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] == dummy);
			i_node = TNodeFSNode_Lock(node);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i_node->fID)] == NODEFS_NODE_NIL);
			TNodeFSNode_Unlock(node);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TObjectList_Length(&iself->fAddNodeList) == 1);
			w_pix = TObjectList_First(&iself->fAddNodeList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&iself->fAddNodeList, w_pix) == dummy);
			JLTUNIT_ASSERT(TObjectList_Length(&iself->fDelNodeList) == 1);
			w_pix = TObjectList_First(&iself->fDelNodeList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&iself->fDelNodeList, w_pix) == node);
			TNodeFSFolder_Unlock(self);

			i_folder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(TObjectList_Length(&i_folder->fChildList) == 1);
			w_pix = TObjectList_First(&i_folder->fChildList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&i_folder->fChildList, w_pix) == dummy);
			TNodeFSFolder_Unlock(folder);

			i_folder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&i_folder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			iself = TNodeFS_Lock(self);
			TOpaqueList_Finalize(&iself->fAddNodeList);
			TOpaqueList_Finalize(&iself->fDelNodeList);
			fs_handle_free(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(folder));
			fs_handle_free((slim_handle)(node));
			fs_handle_free((slim_handle)(dummy));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(fEditingFlg == slim_false)");
		{
			TNodeFSNode   node, dummy;
			TNodeFS       self;
			iTNodeFSNode   *i_node;
			iTNodeFS       *iself;
			slim_int ret;
			
			dummy = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy != slim_nil);
			node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(node != slim_nil);
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFS_Lock(self);
			iself->fEditingFlg = slim_false;
			TNodeFS_Unlock(self);
			
			i_node = TNodeFSNode_Lock(node);
			i_node->fFileSystem = self;
			TNodeFSNode_Unlock(node);

			ret = TNodeFS_DeleteNode(self, node);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(node));
			fs_handle_free((slim_handle)(dummy));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(Node Type at Folder)");
		{
			TNodeFSNode   node, dummy;
			TNodeFS       self;
			iTNodeFSNode   *i_node;
			iTNodeFS       *iself;
			slim_int ret;
			
			dummy = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy != slim_nil);
			node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(node != slim_nil);
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFS_Lock(self);
			iself->fEditingFlg = slim_true;
			TNodeFS_Unlock(self);
			
			i_node = TNodeFSNode_Lock(node);
			i_node->fType = AMSFS_TREE_NODE_TYPE_FOLDER;
			i_node->fFileSystem = self;
			TNodeFSNode_Unlock(node);

			ret = TNodeFS_DeleteNode(self, node);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(node));
			fs_handle_free((slim_handle)(dummy));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
JUTSuite_TNodeFS_DeleteFolder(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case_01(Node List From Delete (Set fAddNodeList))");
		{
			TNodeFSNode    *node_tbl;
			TNodeFS         self;
			TNodeFSFolder   folder, dummy, root;
			iTNodeFS       *iself;
			iTNodeFSFolder *i_folder, *iroot;
			slim_pix        w_pix;
			slim_int        ret;
			
			/* Instance generation */
			dummy = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy != slim_nil);
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			root = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(root != slim_nil);
			
			/* TFSNode Initilize  */
			iself = TNodeFS_Lock(self);
			iself->fConfig.fNodeFinalizeProc = slim_nil;
			iself->fEditingFlg             = slim_true;
			iself->fFolderCount            = 2;
			iself->fConfig.fMaxAppCount    = 10;
			iself->fConfig.fMaxFolderCount = 10;
			iself->fOrgNodeTbl.fSize       = iself->fConfig.fMaxAppCount + iself->fConfig.fMaxFolderCount + 1;
			iself->fOrgNodeTbl.fTbl        = fs_handle_alloc(sizeof(TNodeFSNode) * iself->fOrgNodeTbl.fSize);
			
			node_tbl                       = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			node_tbl[FolderIdx(iself, -2)] = (TNodeFSNode)dummy;
			node_tbl[FolderIdx(iself, -3)] = (TNodeFSNode)folder;
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&iself->fAddNodeList);
			iself->fRoot = root;
			w_pix = TOpaqueList_Append(&iself->fAddNodeList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			w_pix = TOpaqueList_Append(&iself->fAddNodeList,  (slim_opaque)(folder));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFS_Unlock(self);
			
			/* TFSNodeFolder Initilize(root) */
			iroot = TNodeFSFolder_Lock(root);
			TOpaqueList_Initialize(&iroot->fChildList);
			w_pix = TOpaqueList_Append(&iroot->fChildList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			w_pix = TOpaqueList_Append(&iroot->fChildList,  (slim_opaque)(folder));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFSFolder_Unlock(root);

			/* TFSNodeFolder Initilize */
			i_folder = TNodeFSFolder_Lock(folder);
			i_folder->fBase.fType = AMSFS_TREE_NODE_TYPE_FOLDER;
			i_folder->fBase.fID = -3;
			i_folder->fBase.fFileSystem = self;
			i_folder->fBase.fParent = root;
			TOpaqueList_Initialize(&i_folder->fChildList);
			i_folder->fFolderName = String_NewCS(SLIM_T("Node"));
			TNodeFSFolder_Unlock(folder);
			
			
			ret = TNodeFS_DeleteFolder(self, folder);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* TFSNode Check */
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fFolderCount == 1);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -2)] == (TNodeFSNode)dummy);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -3)] == NODEFS_NODE_NIL);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TObjectList_Length(&iself->fAddNodeList) == 1);
			w_pix = TObjectList_First(&iself->fAddNodeList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&iself->fAddNodeList, w_pix) == dummy);
			TNodeFS_Unlock(self);

			/* TFSNodeFolder Check(root) */
			iroot = TNodeFSFolder_Lock(root);
			JLTUNIT_ASSERT(TObjectList_Length(&iroot->fChildList) == 1);
			w_pix = TObjectList_First(&iroot->fChildList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&iroot->fChildList, w_pix) == dummy);
			TNodeFSFolder_Unlock(root);

			iroot = TNodeFSFolder_Lock(root);
			TOpaqueList_Finalize(&iroot->fChildList);
			TNodeFSFolder_Unlock(root);
			
			iself = TNodeFS_Lock(self);
			TOpaqueList_Finalize(&iself->fAddNodeList);
			fs_handle_free(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(dummy));
			fs_handle_free((slim_handle)(root));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(Node List From Delete (Not Set fAddNodeList))");
		{
			TNodeFSNode    *node_tbl;
			TNodeFS         self;
			TNodeFSFolder   folder, dummy, root;
			iTNodeFS       *iself;
			iTNodeFSFolder *i_folder, *iroot;
			slim_pix        w_pix;
			slim_int        ret;
			
			/* Instance generation */
			dummy = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy != slim_nil);
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			root = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(root != slim_nil);
			
			/* TFSNode Initilize  */
			iself = TNodeFS_Lock(self);
			iself->fConfig.fNodeFinalizeProc = slim_nil;
			iself->fEditingFlg             = slim_true;
			iself->fFolderCount            = 2;
			iself->fConfig.fMaxAppCount    = 10;
			iself->fConfig.fMaxFolderCount = 10;
			iself->fOrgNodeTbl.fSize       = iself->fConfig.fMaxAppCount + iself->fConfig.fMaxFolderCount + 1;
			iself->fOrgNodeTbl.fTbl        = fs_handle_alloc(sizeof(TNodeFSNode) * iself->fOrgNodeTbl.fSize);
			
			node_tbl                       = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			node_tbl[FolderIdx(iself, -2)] = (TNodeFSNode)dummy;
			node_tbl[FolderIdx(iself, -3)] = (TNodeFSNode)folder;
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&iself->fAddNodeList);
			TOpaqueList_Initialize(&iself->fDelNodeList);
			iself->fRoot = root;
			w_pix = TOpaqueList_Append(&iself->fAddNodeList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFS_Unlock(self);
			
			/* TFSNodeFolder Initilize(root) */
			iroot = TNodeFSFolder_Lock(root);
			TOpaqueList_Initialize(&iroot->fChildList);
			w_pix = TOpaqueList_Append(&iroot->fChildList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			w_pix = TOpaqueList_Append(&iroot->fChildList,  (slim_opaque)(folder));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFSFolder_Unlock(root);

			/* TFSNodeFolder Initilize */
			i_folder = TNodeFSFolder_Lock(folder);
			i_folder->fBase.fType = AMSFS_TREE_NODE_TYPE_FOLDER;
			i_folder->fBase.fID = -3;
			i_folder->fBase.fFileSystem = self;
			i_folder->fBase.fParent = root;
			TOpaqueList_Initialize(&i_folder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			
			ret = TNodeFS_DeleteFolder(self, folder);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* TFSNode Check */
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fFolderCount == 1);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -2)] == (TNodeFSNode)dummy);
			i_folder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i_folder->fBase.fID)] == NODEFS_NODE_NIL);
			TNodeFSFolder_Unlock(folder);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TObjectList_Length(&iself->fAddNodeList) == 1);
			w_pix = TObjectList_First(&iself->fAddNodeList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&iself->fAddNodeList, w_pix) == dummy);
			JLTUNIT_ASSERT(TObjectList_Length(&iself->fDelNodeList) == 1);
			w_pix = TObjectList_First(&iself->fDelNodeList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&iself->fDelNodeList, w_pix) == folder);
			TNodeFS_Unlock(self);

			/* TFSNodeFolder Check(root) */
			iroot = TNodeFSFolder_Lock(root);
			JLTUNIT_ASSERT(TObjectList_Length(&iroot->fChildList) == 1);
			w_pix = TObjectList_First(&iroot->fChildList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&iroot->fChildList, w_pix) == dummy);
			TNodeFSFolder_Unlock(root);

			i_folder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&i_folder->fChildList);
			TNodeFSFolder_Unlock(folder);

			iroot = TNodeFSFolder_Lock(root);
			TOpaqueList_Finalize(&iroot->fChildList);
			TNodeFSFolder_Unlock(root);
			
			iself = TNodeFS_Lock(self);
			TOpaqueList_Finalize(&iself->fAddNodeList);
			TOpaqueList_Finalize(&iself->fDelNodeList);
			fs_handle_free(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(folder));
			fs_handle_free((slim_handle)(dummy));
			fs_handle_free((slim_handle)(root));
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case_01(fEditingFlg == slim_false)");
		{
			TNodeFS         self;
			TNodeFSFolder   folder;
			iTNodeFS       *iself;
			slim_int        ret;
			
			/* Instance generation */
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			/* TFSNode Initilize  */
			iself = TNodeFS_Lock(self);
			iself->fEditingFlg             = slim_false;
			TNodeFS_Unlock(self);
			
			ret = TNodeFS_DeleteFolder(self, folder);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(folder));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(Folder type root)");
		{
			TNodeFS         self;
			TNodeFSFolder   root;
			iTNodeFS       *iself;
			slim_int        ret;
			
			/* Instance generation */
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			root = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(root != slim_nil);
			
			/* TFSNode Initilize  */
			iself = TNodeFS_Lock(self);
			iself->fEditingFlg             = slim_true;
			iself->fRoot = root;
			TNodeFS_Unlock(self);
			
			ret = TNodeFS_DeleteFolder(self, root);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(root));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(Not fChildList Length 0)");
		{
			TNodeFSNode    *node_tbl;
			TNodeFS         self;
			TNodeFSFolder   folder, dummy, root;
			iTNodeFS       *iself;
			iTNodeFSFolder *i_folder, *iroot;
			slim_int        ret;
			slim_pix        pix;
			
			/* Instance generation */
			dummy = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy != slim_nil);
			self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(self != slim_nil);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			root = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(root != slim_nil);
			
			/* TFSNode Initilize  */
			iself = TNodeFS_Lock(self);
			iself->fEditingFlg             = slim_true;
			iself->fFolderCount            = 2;
			iself->fConfig.fMaxAppCount    = 10;
			iself->fConfig.fMaxFolderCount = 10;
			iself->fOrgNodeTbl.fSize       = iself->fConfig.fMaxAppCount + iself->fConfig.fMaxFolderCount + 1;
			iself->fOrgNodeTbl.fTbl        = fs_handle_alloc(sizeof(TNodeFSNode) * iself->fOrgNodeTbl.fSize);
			
			node_tbl                       = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			node_tbl[FolderIdx(iself, -2)] = (TNodeFSNode)dummy;
			node_tbl[FolderIdx(iself, -3)] = (TNodeFSNode)folder;
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&iself->fAddNodeList);
			iself->fRoot = root;
			pix = TOpaqueList_Append(&iself->fAddNodeList,  (slim_opaque)(dummy));
			SLIM_ASSERT(pix != slim_pix_nil);
			pix = TOpaqueList_Append(&iself->fAddNodeList,  (slim_opaque)(folder));
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFS_Unlock(self);
			
			/* TFSNodeFolder Initilize(root) */
			iroot = TNodeFSFolder_Lock(root);
			TOpaqueList_Initialize(&iroot->fChildList);
			pix = TOpaqueList_Append(&iroot->fChildList,  (slim_opaque)(dummy));
			SLIM_ASSERT(pix != slim_pix_nil);
			pix = TOpaqueList_Append(&iroot->fChildList,  (slim_opaque)(folder));
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(root);

			/* TFSNodeFolder Initilize */
			i_folder = TNodeFSFolder_Lock(folder);
			i_folder->fBase.fType = AMSFS_TREE_NODE_TYPE_FOLDER;
			i_folder->fBase.fID = -3;
			i_folder->fBase.fFileSystem = self;
			i_folder->fBase.fParent = root;
			TOpaqueList_Initialize(&i_folder->fChildList);
			pix = TOpaqueList_Append(&i_folder->fChildList,  (slim_opaque)(dummy));
			SLIM_ASSERT(pix != slim_pix_nil);
			pix = TOpaqueList_Append(&i_folder->fChildList,  (slim_opaque)(folder));
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			
			
			ret = TNodeFS_DeleteFolder(self, folder);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_EXIST);
			
			i_folder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&i_folder->fChildList);
			TNodeFSFolder_Unlock(folder);

			iroot = TNodeFSFolder_Lock(root);
			TOpaqueList_Finalize(&iroot->fChildList);
			TNodeFSFolder_Unlock(root);
			
			iself = TNodeFS_Lock(self);
			TOpaqueList_Finalize(&iself->fAddNodeList);
			fs_handle_free(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(folder));
			fs_handle_free((slim_handle)(dummy));
			fs_handle_free((slim_handle)(root));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TNodeFS_Load() */
static void
JUTSuite_TNodeFS_Load(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TNodeFS        self;
		iTNodeFS       *iself;
		TNodeFSConfig  config;
		TNodeFSNode    *node_tbl;
		TNodeFSNode    cmp_node;
		iTNodeFSNode   *inode;
		iTNodeFSFolder *ifolder;
		iTNodeFSNode   *icmp_node;
		slim_int       ret;
		slim_pix       pix;
		slim_char      *folder_name;
		slim_int       count;
		slim_int       i;
		
		JLTUNIT_TESTCASE_START("normal case_01(Load succeeds: many hierarchies & reload)");
		{
			TNodeContext  *context;
			TNodeUserData userdata[7];
			slim_int      user_idx;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[AppIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[FolderIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[AppIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[FolderIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_true);
			JLTUNIT_ASSERT(iself->fFolderCount == 4);
			JLTUNIT_ASSERT(iself->fAppCount == 3);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			
			JLTUNIT_ASSERT(iself->fRoot == (TNodeFSFolder)node_tbl[FolderIdx(iself, -1)]);
			JLTUNIT_ASSERT(TNodeFS_RootFolder(self) == iself->fRoot);
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -1)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -1);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[3]);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -2)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			folder_name = TString_Lock(ifolder->fFolderName);
			JLTUNIT_ASSERT(slim_strcmp(folder_name, "Folder_001") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -1)]);
			
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 1)]);
			JLTUNIT_ASSERT(inode->fID == 1);
			JLTUNIT_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inode->fUserType == 0x7F);
			JLTUNIT_ASSERT(inode->fParent == (TNodeFSFolder)node_tbl[FolderIdx(iself, -1)]);
			JLTUNIT_ASSERT(inode->fFileSystem == self);
			JLTUNIT_ASSERT(inode->fUserData == (slim_opaque)&userdata[0]);
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 1)]);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -2)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -2);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, -1)]);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[4]);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, 3)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 3)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			folder_name = TString_Lock(ifolder->fFolderName);
			JLTUNIT_ASSERT(slim_strcmp(folder_name, "Folder_002") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, 2)]);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, 3)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -3);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, 2)]);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[5]);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, 4)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			folder_name = TString_Lock(ifolder->fFolderName);
			JLTUNIT_ASSERT(slim_strcmp(folder_name, "Folder_003") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, 3)]);
			
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 2)]);
			JLTUNIT_ASSERT(inode->fID == 2);
			JLTUNIT_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inode->fUserType == 0x7F);
			JLTUNIT_ASSERT(inode->fParent == (TNodeFSFolder)node_tbl[FolderIdx(iself, 3)]);
			JLTUNIT_ASSERT(inode->fFileSystem == self);
			JLTUNIT_ASSERT(inode->fUserData == (slim_opaque)&userdata[1]);
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 2)]);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, 4)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -4);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, 3)]);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[6]);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			folder_name = TString_Lock(ifolder->fFolderName);
			JLTUNIT_ASSERT(slim_strcmp(folder_name, "Folder_004") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, 4)]);
			
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 3)]);
			JLTUNIT_ASSERT(inode->fID == 3);
			JLTUNIT_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inode->fUserType == 0x7F);
			JLTUNIT_ASSERT(inode->fParent == (TNodeFSFolder)node_tbl[FolderIdx(iself, 2)]);
			JLTUNIT_ASSERT(inode->fFileSystem == self);
			JLTUNIT_ASSERT(inode->fUserData == (slim_opaque)&userdata[2]);
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 3)]);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(Folder1+APP100(Folder has 100 APP))");
		{
			TNodeContext  *context;
			TNodeUserData userdata[102];
			slim_int      user_idx;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP02");
			slim_strcat(config.fNameFileName, "NP02");
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[AppIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[FolderIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_true);
			JLTUNIT_ASSERT(iself->fFolderCount == 2);
			JLTUNIT_ASSERT(iself->fAppCount == 100);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, 2)]);
			
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fParent == iself->fRoot);
			
			count = TOpaqueList_Length(&ifolder->fChildList);
			JLTUNIT_ASSERT(count == 100);
			pix = TOpaqueList_Last(&ifolder->fChildList);
			while (pix != slim_pix_nil) {
				cmp_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
				JLTUNIT_ASSERT(cmp_node == node_tbl[AppIdx(iself, count)]);
				icmp_node = TNodeFSNode_Lock(cmp_node);
				JLTUNIT_ASSERT(icmp_node->fType == AMSFS_TREE_NODE_TYPE_APP);
				TNodeFSNode_Unlock(cmp_node);
				pix = TOpaqueList_Prev(&ifolder->fChildList, pix);
				count--;
			}
			JLTUNIT_ASSERT(count == 0);
			
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, 2)]);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(Folder99+APP100(APP100 in the Folder99))");
		{
			TNodeContext  *context;
			TNodeUserData userdata[200];
			slim_int      user_idx;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP03");
			slim_strcat(config.fNameFileName, "NP03");
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[AppIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[FolderIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_true);
			JLTUNIT_ASSERT(iself->fFolderCount == 100);
			JLTUNIT_ASSERT(iself->fAppCount == 100);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			
			for (i = -1; i > -iself->fFolderCount; i--) {
				inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, i)]);
				ifolder = (iTNodeFSFolder *)inode;
				
				count = TOpaqueList_Length(&ifolder->fChildList);
				JLTUNIT_ASSERT(count == 1);
				
				pix = TOpaqueList_First(&ifolder->fChildList);
				cmp_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
				JLTUNIT_ASSERT(cmp_node == node_tbl[FolderIdx(iself, i - 1)]);
				icmp_node = TNodeFSNode_Lock(cmp_node);
				JLTUNIT_ASSERT(icmp_node->fParent == (TNodeFSFolder)node_tbl[FolderIdx(iself, i)]);
				TNodeFSNode_Unlock(cmp_node);
				TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, i)]);
			}
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -iself->fFolderCount)]);
			ifolder = (iTNodeFSFolder *)inode;
			count = TOpaqueList_Length(&ifolder->fChildList);
			JLTUNIT_ASSERT(count == 100);
			pix = TOpaqueList_First(&ifolder->fChildList);
			for (i = 1; i <= iself->fAppCount; i++) {
				cmp_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
				JLTUNIT_ASSERT(cmp_node == node_tbl[AppIdx(iself, i)]);
				icmp_node = TNodeFSNode_Lock(cmp_node);
				JLTUNIT_ASSERT(icmp_node->fParent ==
					(TNodeFSFolder)node_tbl[FolderIdx(iself, -iself->fFolderCount)]);
				TNodeFSNode_Unlock(cmp_node);
				pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			}
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -iself->fFolderCount)]);
			
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_04(Cancel loading)");
		{
			TNodeContext  *context;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			ret = TNodeFS_Load(self);
			SLIM_ASSERT(ret == SLIM_E_WOULDBLOCK);
			
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(fails in FSSLIMFile create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(fails in FSTransactedFile create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(fails in FSChecksummedFile_New create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(3);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(fails in FSMirroredFile_New create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(4);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(fails in set file name)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcpy(config.fTreeFileName, "");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_06(fails in get file size)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "garbage");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_07(fails in node buffer create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(13);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_08(fails in file open)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(14);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_09(fails in name file create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(21);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_10(fails in name file initialize)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(34);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_11(fails in tree file read)");
		{
			TNodeFS_TestParam test_param;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_NodeFS_FileReadPeer;
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			amsfs_peer_functbl_default();
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_12(fails in name file read)");
		{
			TNodeFS_TestParam test_param;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			test_param.fFilePeerCallCount = 8;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_NodeFS_FileReadPeer;
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			amsfs_peer_functbl_default();
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_13(fails in entry folder create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(42);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_14(fails in entry app create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(43);
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_15(entry folder id not equal read buffer id)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "IP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fRoot == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			JLTUNIT_ASSERT(iself->fFolderCount == 0);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_false);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1; i < iself->fConfig.fMaxAppCount; i++) {
				JLTUNIT_ASSERT(node_tbl[AppIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			for (i = -1; i >= -iself->fConfig.fMaxFolderCount; i--) {
				JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, i)] == NODEFS_NODE_NIL);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_16(edit mode)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			iself = TNodeFS_Locate(self);
			iself->fEditingFlg = slim_true;
			TNodeFS_Unlocate(self);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			iself = TNodeFS_Locate(self);
			iself->fEditingFlg = slim_false;
			TNodeFS_Unlocate(self);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
#ifdef FS_TEST_MANUAL
		JLTUNIT_TESTCASE_START("manual test_01");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
#endif /* FS_TEST_MANUAL */
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TNodeFS_EditStart() */
static void
JUTSuite_TNodeFS_EditStart(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSTransaction transaction;
		TNodeFS        self;
		TNodeFSConfig  config;
		TFSFile        lok_f;
		TFSFile        lok_b;
		TNodeFSNode    *org_node_tbl;
		TNodeFSNode    *bak_node_tbl;
		iTNodeFSFolder *iorg_folder;
		iTNodeFSFolder *ibak_folder;
		iTNodeFSNode   *iorg_node;
		iTNodeFSNode   *ibak_node;
		iTNodeFS       *iself;
		slim_int       ret;
		slim_int       i;
		slim_pix       org_pix;
		slim_pix       bak_pix;
		
		JLTUNIT_TESTCASE_START("normal case_01(succeeds in the edit starting)");
		{
			TNodeContext  *context;
			TNodeUserData userdata[7];
			slim_int      user_idx;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			org_node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				iorg_node = TNodeFSNode_Locate(org_node_tbl[AppIdx(iself, i)]);
				iorg_node->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(org_node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				iorg_node = TNodeFSNode_Locate(org_node_tbl[FolderIdx(iself, i)]);
				iorg_node->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(org_node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(TOpaqueList_Length(&iself->fAddNodeList) == 0);
			JLTUNIT_ASSERT(TOpaqueList_Length(&iself->fDelNodeList) == 0);
			JLTUNIT_ASSERT(iself->fTreeFileData.fFile != slim_nil);
			JLTUNIT_ASSERT(iself->fNameFileData.fFile != slim_nil);
			
			JLTUNIT_ASSERT(iself->fOrgNodeTbl.fSize == iself->fBakNodeTbl.fSize);
			org_node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			bak_node_tbl = fs_handle_lock(iself->fBakNodeTbl.fTbl);
			for (i = 1; i < iself->fOrgNodeTbl.fSize; i++) {
				if (org_node_tbl[i] == NODEFS_NODE_NIL) {
					JLTUNIT_ASSERT(bak_node_tbl[i] == NODEFS_NODE_NIL);
					continue;
				}
				iorg_node = TNodeFSNode_Lock(org_node_tbl[i]);
				ibak_node = TNodeFSNode_Lock(bak_node_tbl[i]);
				JLTUNIT_ASSERT(iorg_node->fID == ibak_node->fID);
				JLTUNIT_ASSERT(iorg_node->fType == ibak_node->fType);
				JLTUNIT_ASSERT(iorg_node->fUserType == ibak_node->fUserType);
				JLTUNIT_ASSERT(iorg_node->fParent == ibak_node->fParent);
				JLTUNIT_ASSERT(iorg_node->fFileSystem == ibak_node->fFileSystem);
				JLTUNIT_ASSERT(iorg_node->fUserData == ibak_node->fUserData);
				if (iorg_node->fType == AMSFS_TREE_NODE_TYPE_FOLDER) {
					iorg_folder = (iTNodeFSFolder *)iorg_node;
					ibak_folder = (iTNodeFSFolder *)ibak_node;
					JLTUNIT_ASSERT(TOpaqueList_Length(&iorg_folder->fChildList) ==
						TOpaqueList_Length(&ibak_folder->fChildList));
					org_pix = TOpaqueList_First(&iorg_folder->fChildList);
					bak_pix = TOpaqueList_First(&ibak_folder->fChildList);
					while (org_pix != slim_pix_nil) {
						JLTUNIT_ASSERT((TNodeFSNode)TOpaqueList_GetItem(&iorg_folder->fChildList, org_pix) ==
							(TNodeFSNode)TOpaqueList_GetItem(&iorg_folder->fChildList, bak_pix));
						org_pix = TOpaqueList_Next(&iorg_folder->fChildList, org_pix);
						bak_pix = TOpaqueList_Next(&ibak_folder->fChildList, bak_pix);
					}
					JLTUNIT_ASSERT(TString_EqualTS(ibak_folder->fFolderName, iorg_folder->fFolderName) == slim_true);
				}
				TNodeFSNode_Unlock(bak_node_tbl[i]);
				TNodeFSNode_Unlock(org_node_tbl[i]);
			}
			fs_handle_unlock(iself->fBakNodeTbl.fTbl);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			
			JLTUNIT_ASSERT(iself->fEditingFlg == slim_true);
			JLTUNIT_ASSERT(iself->fProgressState == AMSFS_NODE_PROGRESS_NEUTRAL);
			TNodeFS_Unlock(self);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(already edit mode)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_EditStart(self, transaction);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TNodeFS_Delete(self);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(fails in tree file create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TNodeFS_EditStart(self, transaction);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			TNodeFS_Delete(self);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(fails in name file create)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			JLTUNIT_SET_CAN_ALLOC_COUNT(9);
			ret = TNodeFS_EditStart(self, transaction);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			TNodeFS_Delete(self);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(fails in node table initialize)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			JLTUNIT_SET_CAN_ALLOC_COUNT(18);
			ret = TNodeFS_EditStart(self, transaction);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			TNodeFS_Delete(self);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(fails in backup app node)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			JLTUNIT_SET_CAN_ALLOC_COUNT(19);
			ret = TNodeFS_EditStart(self, transaction);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			TNodeFS_Delete(self);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(fails in backup app folder)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			JLTUNIT_SET_CAN_ALLOC_COUNT(22);
			ret = TNodeFS_EditStart(self, transaction);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			TNodeFS_Delete(self);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
		}
		JLTUNIT_TESTCASE_END;
#ifdef FS_TEST_MANUAL
		JLTUNIT_TESTCASE_START("manual test_01");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			
			TNodeFS_Delete(self);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
		}
		JLTUNIT_TESTCASE_END;
#endif /* FS_TEST_MANUAL */
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TNodeFS_EditWrite() */
/* TNodeFS_End() is included */
static void
JUTSuite_TNodeFS_EditWrite(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSTransaction transaction;
		TNodeFS        self;
		TNodeFSConfig  config;
		TNodeFSFolder  root;
		TNodeFSFolder  entry_folder;
		TNodeFSNode    entry_node;
		TNodeFSNode    *node_tbl;
		TString        str;
		iTNodeFSNode   *ientry_node;
		iTNodeFSFolder *ifolder;
		iTNodeFSNode   *inode;
		iTNodeFS       *iself;
		TFSFile        lok_f;
		TFSFile        lok_b;
		slim_pix       pix;
		slim_int       ret;
		slim_char      *folder_name;
		slim_int       i;
		slim_int       child_count;
		
		JLTUNIT_TESTCASE_START("normal case_01(succeeds in the edit writing after added and deleted node)");
		{
			TNodeContext  *context;
			TNodeUserData userdata[2];
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			userdata[0].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
			iself = TNodeFS_Locate(self);
			ifolder = TNodeFSFolder_Locate(iself->fRoot);
			ifolder->fBase.fUserData = (slim_opaque)&userdata[0];
			TNodeFSFolder_Unlocate(iself->fRoot);
			TNodeFS_Unlocate(self);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_EditEnd(self);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			userdata[1].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
			entry_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(entry_node);
			iself = TNodeFS_Lock(self);
			ientry_node = TNodeFSNode_Lock(entry_node);
			ientry_node->fID         = 1;
			ientry_node->fType       = AMSFS_TREE_NODE_TYPE_APP;
			ientry_node->fUserType   = 0x10;
			ientry_node->fParent     = iself->fRoot;
			ientry_node->fFileSystem = self;
			ientry_node->fUserData   = (slim_opaque)&userdata[1];
			ifolder = TNodeFSFolder_Lock(ientry_node->fParent);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)entry_node);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(ientry_node->fParent);
			node_tbl = fs_handle_locate(iself->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, ientry_node->fID)] = entry_node;
			fs_handle_unlocate(iself->fOrgNodeTbl.fTbl);
			TNodeFSNode_Unlock(entry_node);
			iself->fAppCount++;
			SLIM_ASSERT(iself->fFolderCount == 1 && iself->fAppCount == 1);
			TNodeFS_Unlock(self);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_EditEnd(self);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			userdata[0].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
			userdata[1].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fFolderCount == 1);
			JLTUNIT_ASSERT(iself->fAppCount == 1);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT((TNodeFSFolder)node_tbl[FolderIdx(iself, -1)] == iself->fRoot);
			ifolder = TNodeFSFolder_Lock(iself->fRoot);
			JLTUNIT_ASSERT(ifolder->fBase.fID == -1);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0);
			JLTUNIT_ASSERT(ifolder->fBase.fParent == NODEFS_NODE_NIL);
			ifolder->fBase.fUserData = (slim_opaque)&userdata[0];
			TNodeFSFolder_Unlock(iself->fRoot);
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 1)]);
			JLTUNIT_ASSERT(inode->fID == 1);
			JLTUNIT_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inode->fUserType == 0x10);
			JLTUNIT_ASSERT(inode->fParent == iself->fRoot);
			inode->fUserData = (slim_opaque)&userdata[1];
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 1)]);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			ret = TNodeFS_DeleteNode(self, node_tbl[AppIdx(iself, 1)]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			SLIM_ASSERT(iself->fFolderCount == 1 && iself->fAppCount == 0);
			TNodeFS_Unlock(self);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_EditEnd(self);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			userdata[0].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fFolderCount == 1);
			JLTUNIT_ASSERT(iself->fAppCount == 0);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT((TNodeFSFolder)node_tbl[FolderIdx(iself, -1)] == iself->fRoot);
			ifolder = TNodeFSFolder_Lock(iself->fRoot);
			ifolder->fBase.fUserData = (slim_opaque)&userdata[0];
			JLTUNIT_ASSERT(ifolder->fBase.fID == -1);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0);
			JLTUNIT_ASSERT(ifolder->fBase.fParent == NODEFS_NODE_NIL);
			ifolder->fBase.fUserData = (slim_opaque)&userdata[0];
			TNodeFSFolder_Unlock(iself->fRoot);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			TNodeFS_Delete(self);
			fs_memory_free(context);
			
			slimFileDeletePeer(NODEFS_WORK_TREE_FILEA1_PATH);
			slimFileDeletePeer(NODEFS_WORK_TREE_FILEB1_PATH);
			slimFileDeletePeer(NODEFS_WORK_NAME_FILEA1_PATH);
			slimFileDeletePeer(NODEFS_WORK_NAME_FILEB1_PATH);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(succeeds in the edit ending after load)");
		{
			TNodeContext  *context;
			TNodeUserData userdata[7];
			slim_int      user_idx;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[AppIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[FolderIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_EditEnd(self);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[AppIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[FolderIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fLoadCompleteFlg == slim_true);
			JLTUNIT_ASSERT(iself->fFolderCount == 4);
			JLTUNIT_ASSERT(iself->fAppCount == 3);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			
			JLTUNIT_ASSERT(iself->fRoot ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, -1)]);
			JLTUNIT_ASSERT(TNodeFS_RootFolder(self) == iself->fRoot);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -1)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -1);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[3]);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -2)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			folder_name = TString_Lock(ifolder->fFolderName);
			JLTUNIT_ASSERT(slim_strcmp(folder_name, "Folder_001") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -1)]);
			
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 1)]);
			JLTUNIT_ASSERT(inode->fID == 1);
			JLTUNIT_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inode->fUserType == 0x7F);
			JLTUNIT_ASSERT(inode->fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, -1)]);
			JLTUNIT_ASSERT(inode->fFileSystem == self);
			JLTUNIT_ASSERT(inode->fUserData == (slim_opaque)&userdata[0]);
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 1)]);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -2)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -2);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, -1)]);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[4]);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -3)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 3)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			folder_name = TString_Lock(ifolder->fFolderName);
			JLTUNIT_ASSERT(slim_strcmp(folder_name, "Folder_002") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -2)]);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -3)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -3);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, -2)]);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[5]);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -4)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			folder_name = TString_Lock(ifolder->fFolderName);
			JLTUNIT_ASSERT(slim_strcmp(folder_name, "Folder_003") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -3)]);
			
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 2)]);
			JLTUNIT_ASSERT(inode->fID == 2);
			JLTUNIT_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inode->fUserType == 0x7F);
			JLTUNIT_ASSERT(inode->fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, -3)]);
			JLTUNIT_ASSERT(inode->fFileSystem == self);
			JLTUNIT_ASSERT(inode->fUserData == (slim_opaque)&userdata[1]);
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 2)]);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -4)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -4);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, -3)]);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[6]);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			folder_name = TString_Lock(ifolder->fFolderName);
			JLTUNIT_ASSERT(slim_strcmp(folder_name, "Folder_004") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -4)]);
			
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 3)]);
			JLTUNIT_ASSERT(inode->fID == 3);
			JLTUNIT_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inode->fUserType == 0x7F);
			JLTUNIT_ASSERT(inode->fParent ==
				(TNodeFSFolder)node_tbl[FolderIdx(iself, -2)]);
			JLTUNIT_ASSERT(inode->fFileSystem == self);
			JLTUNIT_ASSERT(inode->fUserData == (slim_opaque)&userdata[2]);
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 3)]);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_EditEnd(self);
			
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(succeeds in realloc to the write tree buffer)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			root = TNodeFS_RootFolder(self);
			for (i = 0; i < 64; i++) {
				ret =
					TNodeFS_CreateAppNode(self, root, NODEFS_USER_TYPE1, NODEFS_NODE_NIL,
						&entry_node);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_EditEnd(self);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			root        = TNodeFS_RootFolder(self);
			child_count = TNodeFSFolder_ChildrenCount(root);
			JLTUNIT_ASSERT(child_count == 64);
			
			TNodeFS_Delete(self);
			
			slimFileDeletePeer(NODEFS_WORK_TREE_FILEA1_PATH);
			slimFileDeletePeer(NODEFS_WORK_TREE_FILEB1_PATH);
			slimFileDeletePeer(NODEFS_WORK_NAME_FILEA1_PATH);
			slimFileDeletePeer(NODEFS_WORK_NAME_FILEB1_PATH);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(succeeds in realloc to the write name buffer)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			config.fMaxFolderNameLen = 100;
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			root = TNodeFS_RootFolder(self);
			for (i = 0; i < 20; i++) {
				ret =
					TNodeFS_CreateFolder(self, root, NODEFS_LONG_FOLDER_NAME, 100,
						NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &entry_folder);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Commit(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_EditEnd(self);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = -2, child_count = 0; i >= -iself->fFolderCount; i--, child_count++) {
				str = TNodeFSFolder_Name((TNodeFSFolder)node_tbl[FolderIdx(iself, i)]);
				JLTUNIT_ASSERT(TString_EqualCS(str, NODEFS_LONG_FOLDER_NAME) == slim_true);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			root = TNodeFS_RootFolder(self);
			JLTUNIT_ASSERT(child_count == TNodeFSFolder_ChildrenCount(root));
			
			TNodeFS_Delete(self);
			
			slimFileDeletePeer(NODEFS_WORK_TREE_FILEA1_PATH);
			slimFileDeletePeer(NODEFS_WORK_TREE_FILEB1_PATH);
			slimFileDeletePeer(NODEFS_WORK_NAME_FILEA1_PATH);
			slimFileDeletePeer(NODEFS_WORK_NAME_FILEB1_PATH);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(fails because it is not an edit mode)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(fails in initialize of the tree file)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(fails in initialize of the name file)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(8);
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(node doesn't exist)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(fails in write of the tree file)");
		{
			TNodeFS_TestParam test_param;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_NodeFS_FileWritePeer;
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
			
			amsfs_peer_functbl_default();
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_06(fails in write of the name file)");
		{
			TNodeFS_TestParam test_param;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 4;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_NodeFS_FileWritePeer;
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
			
			amsfs_peer_functbl_default();
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_07(fails in realloc to the write tree buffer)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			root = TNodeFS_RootFolder(self);
			for (i = 0; i < 64; i++) {
				ret =
					TNodeFS_CreateAppNode(self, root, NODEFS_USER_TYPE1, NODEFS_NODE_NIL,
						&entry_node);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(8);
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_08(fails in realloc to the write name buffer)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			config.fMaxFolderNameLen = 100;
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			JUTUtil_NodeFS_ClearConfig(&config);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateRootFolder(self);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			root = TNodeFS_RootFolder(self);
			for (i = 0; i < 20; i++) {
				ret =
					TNodeFS_CreateFolder(self, root, NODEFS_LONG_FOLDER_NAME, 100,
							NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &entry_folder);
				SLIM_ASSERT(ret == SLIM_E_OK);
			}
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(16);
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
#ifdef FS_TEST_MANUAL
		JLTUNIT_TESTCASE_START("manual test_01");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			ret = TNodeFS_DeleteNode(self, node_tbl[AppIdx(iself, 2)]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TNodeFS_DeleteFolder(self, (TNodeFSFolder)node_tbl[FolderIdx(iself, -4)]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_NodeFS_ClearConfig(&config);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
#endif /* FS_TEST_MANUAL */
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TNodeFS_EditCancel() */
static void
JUTSuite_TNodeFS_EditCancel(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSTransaction transaction;
		TNodeFS        self;
		TNodeFSConfig  config;
		TNodeFSNode    *node_tbl;
		TNodeFSNode    node;
		TNodeFSFolder  folder;
		iTNodeFSNode   *inode;
		iTNodeFSFolder *ifolder;
		iTNodeFSFolder *iparent;
		iTNodeFS       *iself;
		TFSFile        lok_f;
		TFSFile        lok_b;
		slim_char      *folder_name;
		slim_pix       pix;
		slim_int       i;
		slim_int       ret;
		slim_bool      bool_flg;
		
		JLTUNIT_TESTCASE_START("normal case_01(succeeds in recovery the deleted nodes)");
		{
			TNodeContext  *context;
			TNodeUserData userdata[7];
			slim_int      user_idx;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[AppIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[FolderIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			SLIM_ASSERT(iself->fFolderCount == 4 && iself->fAppCount == 3);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -3)]);
			ifolder = (iTNodeFSFolder *)inode;
			pix = TOpaqueList_First(&ifolder->fChildList);
			SLIM_ASSERT(node_tbl[AppIdx(iself, 2)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			SLIM_ASSERT(node_tbl[FolderIdx(iself, -4)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			SLIM_ASSERT(pix == slim_pix_nil);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -3)]);
			
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 2)]);
			SLIM_ASSERT(inode->fID == 2);
			SLIM_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			SLIM_ASSERT(inode->fUserType == 0x7F);
			SLIM_ASSERT(inode->fParent == (TNodeFSFolder)node_tbl[FolderIdx(iself, -3)]);
			SLIM_ASSERT(inode->fFileSystem == self);
			SLIM_ASSERT(inode->fUserData == (slim_opaque)&userdata[1]);
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 2)]);
			ret = TNodeFS_DeleteNode(self, node_tbl[AppIdx(iself, 2)]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -4)]);
			ifolder = (iTNodeFSFolder *)inode;
			SLIM_ASSERT(ifolder->fBase.fID == -4);
			SLIM_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			SLIM_ASSERT(ifolder->fBase.fUserType == 0xFF);
			SLIM_ASSERT(ifolder->fBase.fParent == (TNodeFSFolder)node_tbl[FolderIdx(iself, -3)]);
			SLIM_ASSERT(ifolder->fBase.fFileSystem == self);
			SLIM_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[6]);
			SLIM_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 0);
			folder_name = TString_Lock(ifolder->fFolderName);
			SLIM_ASSERT(slim_strcmp(folder_name, "Folder_004") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -4)]);
			ret = TNodeFS_DeleteFolder(self, (TNodeFSFolder)node_tbl[FolderIdx(iself, -4)]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -3)]);
			ifolder = (iTNodeFSFolder *)inode;
			SLIM_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 0);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -3)]);
			
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			SLIM_ASSERT(iself->fFolderCount == 3 && iself->fAppCount == 2);
			TNodeFS_Unlock(self);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TNodeFS_EditCancel(self);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fFolderCount == 4 && iself->fAppCount == 3);
			JLTUNIT_ASSERT(iself->fBakFolderCount == 4 && iself->fBakAppCount == 3);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -3)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 2);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -4)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -3)]);
			
			inode = TNodeFSNode_Lock(node_tbl[AppIdx(iself, 2)]);
			JLTUNIT_ASSERT(inode->fID == 2);
			JLTUNIT_ASSERT(inode->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inode->fUserType == 0x7F);
			JLTUNIT_ASSERT(inode->fParent == (TNodeFSFolder)node_tbl[FolderIdx(iself, -3)]);
			JLTUNIT_ASSERT(inode->fFileSystem == self);
			JLTUNIT_ASSERT(inode->fUserData == (slim_opaque)&userdata[1]);
			TNodeFSNode_Unlock(node_tbl[AppIdx(iself, 2)]);
			
			inode = TNodeFSNode_Lock(node_tbl[FolderIdx(iself, -4)]);
			ifolder = (iTNodeFSFolder *)inode;
			JLTUNIT_ASSERT(ifolder->fBase.fID == -4);
			JLTUNIT_ASSERT(ifolder->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(ifolder->fBase.fUserType == 0xFF);
			JLTUNIT_ASSERT(ifolder->fBase.fParent == (TNodeFSFolder)node_tbl[FolderIdx(iself, -3)]);
			JLTUNIT_ASSERT(ifolder->fBase.fFileSystem == self);
			JLTUNIT_ASSERT(ifolder->fBase.fUserData == (slim_opaque)&userdata[6]);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 0);
			folder_name = TString_Lock(ifolder->fFolderName);
			SLIM_ASSERT(slim_strcmp(folder_name, "Folder_004") == 0);
			TString_Unlock(ifolder->fFolderName);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -4)]);
			
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			JUTUtil_NodeFS_ClearConfig(&config);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(succeeds in recovery the added nodes)");
		{
			TNodeContext  *context;
			TNodeUserData userdata[9];
			slim_int      user_idx;
			
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			context = fs_memory_alloc(sizeof(TNodeContext));
			context->fNum = 1234;
			config.fNodeFinalizeProc        = JUTStub_NodeFS_FinalizeCustomProc;
			config.fNodeFinalizeProcContext = (slim_opaque)context;
			
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			for (i = 1, user_idx = 0; i <= iself->fAppCount; i++) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[AppIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[AppIdx(iself, i)]);
			}
			for (i = -1; i >= -iself->fFolderCount; i--) {
				userdata[user_idx].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
				inode = TNodeFSNode_Locate(node_tbl[FolderIdx(iself, i)]);
				inode->fUserData = (slim_opaque)&userdata[user_idx];
				user_idx++;
				TNodeFSNode_Unlocate(node_tbl[FolderIdx(iself, i)]);
			}
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			SLIM_ASSERT(iself->fFolderCount == 4 && iself->fAppCount == 3);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			
			ifolder = TNodeFSFolder_Lock(node_tbl[FolderIdx(iself, -4)]);
			SLIM_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 0);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -4)]);
			
			userdata[7].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
			node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			inode = TNodeFSNode_Lock(node);
			inode->fID = 2;
			inode->fType = AMSFS_TREE_NODE_TYPE_APP;
			inode->fUserType = 0x7F;
			inode->fParent = (TNodeFSFolder)node_tbl[FolderIdx(iself, -4)];
			iparent = TNodeFSFolder_Lock(inode->fParent);
			
			pix = TOpaqueList_Append(&iparent->fChildList, (slim_opaque)node);
			SLIM_ASSERT(pix != slim_pix_nil);
			
			TNodeFSFolder_Unlock(inode->fParent);
			TNodeFSNode_Unlock(node);
			inode->fFileSystem = self;
			inode->fUserData   = (slim_opaque)&userdata[7];
			pix = TOpaqueList_Append(&iself->fAddNodeList, (slim_opaque)node);
			SLIM_ASSERT(pix != slim_pix_nil);
			node_tbl[AppIdx(iself, 4)] = node;
			iself->fAppCount++;
			
			userdata[8].fMsg = String_NewCS(SLIM_T("Welcome to the AMSFS"));
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			ifolder = TNodeFSFolder_Lock(folder);
			ifolder->fBase.fID = -5;
			ifolder->fBase.fType = AMSFS_TREE_NODE_TYPE_FOLDER;
			ifolder->fBase.fUserType = 0xFF;
			ifolder->fBase.fParent = (TNodeFSFolder)node_tbl[FolderIdx(iself, -4)];
			iparent = TNodeFSFolder_Lock(ifolder->fBase.fParent);
			pix = TOpaqueList_Append(&iparent->fChildList, (slim_opaque)folder);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(ifolder->fBase.fParent);
			ifolder->fBase.fFileSystem = self;
			ifolder->fBase.fUserData   = (slim_opaque)&userdata[8];
			bool_flg = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bool_flg);
			ifolder->fFolderName = String_NewCS(SLIM_T("Folder_005"));
			pix = TOpaqueList_Append(&iself->fAddNodeList, (slim_opaque)folder);
			SLIM_ASSERT(pix != slim_pix_nil);
			node_tbl[FolderIdx(iself, -5)] = (TNodeFSNode)folder;
			iself->fFolderCount++;
			TNodeFSFolder_Unlock(folder);
			
			ifolder = TNodeFSFolder_Lock(node_tbl[FolderIdx(iself, -4)]);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 2);
			pix = TOpaqueList_First(&ifolder->fChildList);
			
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 4)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(node_tbl[FolderIdx(iself, -5)] ==
				(TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix));
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(node_tbl[FolderIdx(iself, -4)]);
			
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			SLIM_ASSERT(iself->fFolderCount == 5 && iself->fAppCount == 4);
			TNodeFS_Unlock(self);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TNodeFS_EditCancel(self);
			
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fFolderCount == 4 && iself->fAppCount == 3);
			JLTUNIT_ASSERT(iself->fBakFolderCount == 4 && iself->fBakAppCount == 3);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			
			ifolder = TNodeFSFolder_Lock(node_tbl[FolderIdx(iself, -4)]);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 0);
			TNodeFSNode_Unlock(node_tbl[FolderIdx(iself, -4)]);
			
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			JUTUtil_NodeFS_ClearConfig(&config);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
			fs_memory_free(context);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(not an edit mode yet)");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TNodeFS_EditCancel(self);
			
			JUTUtil_NodeFS_ClearConfig(&config);
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
		
#ifdef FS_TEST_MANUAL
		JLTUNIT_TESTCASE_START("manual test_01");
		{
			JUTUtil_NodeFS_SetDefaultConfig(&config);
			slim_strcat(config.fTreeFileName, "NP01");
			slim_strcat(config.fNameFileName, "NP01");
			self = NodeFS_New(&config);
			SLIM_ASSERT(self != slim_nil);
			
			do {
				ret = TNodeFS_Load(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			transaction = JUTUtil_FSTransaction_Create_Transaction(&lok_f, &lok_b);
			ret = TNodeFS_EditStart(self, transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Begin(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TNodeFS_Lock(self);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			ret = TNodeFS_DeleteNode(self, node_tbl[AppIdx(iself, 2)]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TNodeFS_DeleteFolder(self, (TNodeFSFolder)node_tbl[FolderIdx(iself, -4)]);
			SLIM_ASSERT(ret == SLIM_E_OK);
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			do {
				ret = TNodeFS_EditWrite(self);
			} while (ret == SLIM_E_WOULDBLOCK);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransaction_Rollback(transaction);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TNodeFS_EditCancel(self);
			
			JUTUtil_NodeFS_ClearConfig(&config);
			TFSTransaction_Delete(transaction);
			TFSFile_Delete(lok_f);
			TFSFile_Delete(lok_b);
			TNodeFS_Delete(self);
		}
		JLTUNIT_TESTCASE_END;
#endif /* FS_TEST_MANUAL */
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFS_CreateAppNode(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case_01(when in_base_pos is NODOEFS_NODE_NIL)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFSNode new_node;
			TNodeFSNode res_node;
			iTNodeFSNode *inew_node;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 3)] = dummy2;
			node_tbl[AppIdx(iself, 4)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(new_node != NODEFS_NODE_NIL);
			inew_node = TNodeFSNode_Lock(new_node);
			JLTUNIT_ASSERT(inew_node->fID == 2);
			JLTUNIT_ASSERT(inew_node->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inew_node->fUserType == NODEFS_USER_TYPE1);
			JLTUNIT_ASSERT(inew_node->fParent == folder);
			JLTUNIT_ASSERT(inew_node->fFileSystem == filesystem);
			TNodeFSNode_Unlock(new_node);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_Last(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fAppCount == 3);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == new_node);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 1);
			pix = TOpaqueList_Last(&ifilesystem->fAddNodeList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifilesystem->fAddNodeList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)new_node);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(When there is in_base_pos in fChildList)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFSNode new_node;
			TNodeFSNode res_node;
			iTNodeFSNode *inew_node;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix  != slim_pix_nil);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy2);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 3)] = dummy2;
			node_tbl[AppIdx(iself, 4)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, dummy2, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(new_node != NODEFS_NODE_NIL);
			inew_node = TNodeFSNode_Lock(new_node);
			JLTUNIT_ASSERT(inew_node->fID == 2);
			JLTUNIT_ASSERT(inew_node->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inew_node->fUserType == NODEFS_USER_TYPE1);
			JLTUNIT_ASSERT(inew_node->fParent == folder);
			JLTUNIT_ASSERT(inew_node->fFileSystem == filesystem);
			TNodeFSNode_Unlock(new_node);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fAppCount == 3);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == new_node);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 1);
			pix = TOpaqueList_Last(&ifilesystem->fAddNodeList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifilesystem->fAddNodeList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)new_node);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(TNodeFSNode_DeleteNode after it TNodeFS_CreateAppNode it)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFSNode new_node;
			TNodeFSNode res_node;
			iTNodeFSNode *inew_node;
			iTNodeFSNode *inode;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			inode = TNodeFSNode_Lock(dummy1);
			inode->fType = AMSFS_TREE_NODE_TYPE_APP;
			inode->fID = 1;
			inode->fFileSystem = filesystem;
			inode->fParent = folder;
			TNodeFSNode_Unlock(dummy1);
			
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			pix = TOpaqueList_Append(&ifolder->fChildList,  (slim_opaque)(dummy1));
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 3)] = dummy2;
			node_tbl[AppIdx(iself, 4)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			
			ret = TNodeFSNode_DeleteNode(dummy1);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(new_node != NODEFS_NODE_NIL);
			inew_node = TNodeFSNode_Lock(new_node);
			JLTUNIT_ASSERT(inew_node->fID == 2);
			JLTUNIT_ASSERT(inew_node->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inew_node->fUserType == NODEFS_USER_TYPE1);
			JLTUNIT_ASSERT(inew_node->fParent == folder);
			JLTUNIT_ASSERT(inew_node->fFileSystem == filesystem);
			TNodeFSNode_Unlock(new_node);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_Last(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fAppCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == new_node);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 1);
			pix = TOpaqueList_Last(&ifilesystem->fAddNodeList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifilesystem->fAddNodeList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)new_node);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(When out_node is NODEFS_NODE_NIL)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 3)] = dummy2;
			node_tbl[AppIdx(iself, 4)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, NODEFS_NODE_NIL, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fAppCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] == dummy1);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 3)] == dummy2);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(When fEditingFlg is slim_faalse)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSNode new_node;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_false;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 3)] = dummy2;
			node_tbl[AppIdx(iself, 4)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fAppCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] == dummy1);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 3)] == dummy2);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(fAppCount is a case more than fMaxAppCount)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSNode new_node;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 2;
			ifilesystem->fOrgNodeTbl.fSize = 8;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = dummy2;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_TOOMANY);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fAppCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] == dummy1);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == dummy2);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(When I failed in generation of out_node)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSNode new_node;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 3)] = dummy2;
			node_tbl[AppIdx(iself, 4)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fAppCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] == dummy1);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 3)] == dummy2);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(When fChildList does not have in_base_pos)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSNode new_node;
			TNodeFSNode res_node;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 3)] = dummy2;
			node_tbl[AppIdx(iself, 4)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, dummy2, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 1);
			pix = TOpaqueList_First(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == dummy1);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fAppCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 1)] == dummy1);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 2)] == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 3)] == dummy2);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_06~08(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSNode new_node;
			slim_pix pix;
			slim_int ret;
			
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 1)] = dummy1;
			node_tbl[AppIdx(iself, 2)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 3)] = dummy2;
			node_tbl[AppIdx(iself, 4)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateAppNode(filesystem, folder, NODEFS_USER_TYPE1, dummy1, &new_node);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
			if (new_node != NODEFS_NODE_NIL) {
				fs_handle_free((slim_handle)new_node);
			}
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFS_CreateFolder(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case_01(when in_base_pos is NODOEFS_NODE_NIL)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFSFolder new_node;
			TNodeFSFolder res_node;
			iTNodeFSFolder *inew_node;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(new_node != NODEFS_NODE_NIL);
			inew_node = TNodeFSFolder_Lock(new_node);
			JLTUNIT_ASSERT(TString_EqualCS(inew_node->fFolderName, NODEFS_CREATE_FOLDER_NAME) != slim_false);
			JLTUNIT_ASSERT(inew_node->fBase.fID == -2);
			JLTUNIT_ASSERT(inew_node->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(inew_node->fBase.fUserType == NODEFS_USER_TYPE1);
			JLTUNIT_ASSERT(inew_node->fBase.fParent == folder);
			JLTUNIT_ASSERT(inew_node->fBase.fFileSystem == filesystem);
			TNodeFSFolder_Unlock(new_node);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_Last(&ifolder->fChildList);
			res_node = (TNodeFSFolder)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 3);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 7)] == (TNodeFSNode)new_node);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 1);
			pix = TOpaqueList_Last(&ifilesystem->fAddNodeList);
			res_node = (TNodeFSFolder)TOpaqueList_GetItem(&ifilesystem->fAddNodeList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifolder = TNodeFSFolder_Lock(new_node);
			TString_Delete(ifolder->fFolderName);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(new_node);
			fs_handle_free((slim_handle)new_node);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(When there is in_base_pos in fChildList)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFSFolder new_node;
			TNodeFSFolder res_node;
			iTNodeFSFolder *inew_node;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix != slim_pix_nil);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy2);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, (TNodeFSNode)dummy2, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(new_node != NODEFS_NODE_NIL);
			inew_node = TNodeFSFolder_Lock(new_node);
			JLTUNIT_ASSERT(TString_EqualCS(inew_node->fFolderName, NODEFS_CREATE_FOLDER_NAME) != slim_false);
			JLTUNIT_ASSERT(inew_node->fBase.fID == -2);
			JLTUNIT_ASSERT(inew_node->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(inew_node->fBase.fUserType == NODEFS_USER_TYPE1);
			JLTUNIT_ASSERT(inew_node->fBase.fParent == folder);
			JLTUNIT_ASSERT(inew_node->fBase.fFileSystem == filesystem);
			TNodeFSFolder_Unlock(new_node);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			res_node = (TNodeFSFolder)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 3);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 7)] == (TNodeFSNode)new_node);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 1);
			pix = TOpaqueList_Last(&ifilesystem->fAddNodeList);
			res_node = (TNodeFSFolder)TOpaqueList_GetItem(&ifilesystem->fAddNodeList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			inew_node = TNodeFSFolder_Lock(new_node);
			TString_Delete(inew_node->fFolderName);
			TOpaqueList_Finalize(&inew_node->fChildList);
			TNodeFSFolder_Unlock(new_node);
			fs_handle_free((slim_handle)new_node);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(TNodeFSNode_DeleteFolder after it TNodeFS_CreateFolder it)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFSFolder new_node;
			TNodeFSFolder res_node;
			iTNodeFSFolder *inew_node;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			iTNodeFSFolder *i_folder;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			pix = TOpaqueList_Append(&ifolder->fChildList,  (slim_opaque)(dummy1));
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			i_folder = TNodeFSFolder_Lock(dummy1);
			i_folder->fBase.fType = AMSFS_TREE_NODE_TYPE_FOLDER;
			i_folder->fBase.fID = -1;
			i_folder->fBase.fFileSystem = filesystem;
			i_folder->fBase.fParent = folder;
			TOpaqueList_Initialize(&i_folder->fChildList);
			TNodeFSFolder_Unlock(dummy1);
			
			ret = TNodeFSFolder_DeleteFolder(dummy1);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(new_node != NODEFS_NODE_NIL);
			inew_node = TNodeFSFolder_Lock(new_node);
			JLTUNIT_ASSERT(TString_EqualCS(inew_node->fFolderName, NODEFS_CREATE_FOLDER_NAME) != slim_false);
			JLTUNIT_ASSERT(inew_node->fBase.fID == -2);
			JLTUNIT_ASSERT(inew_node->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(inew_node->fBase.fUserType == NODEFS_USER_TYPE1);
			JLTUNIT_ASSERT(inew_node->fBase.fParent == folder);
			JLTUNIT_ASSERT(inew_node->fBase.fFileSystem == filesystem);
			TNodeFSFolder_Unlock(new_node);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_Last(&ifolder->fChildList);
			res_node = (TNodeFSFolder)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 7)] == (TNodeFSNode)new_node);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 1);
			pix = TOpaqueList_Last(&ifilesystem->fAddNodeList);
			res_node = (TNodeFSFolder)TOpaqueList_GetItem(&ifilesystem->fAddNodeList, pix);
			JLTUNIT_ASSERT(res_node == new_node);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifolder = TNodeFSFolder_Lock(new_node);
			TString_Delete(ifolder->fFolderName);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(new_node);
			i_folder = TNodeFSFolder_Lock(dummy1);
			TOpaqueList_Finalize(&i_folder->fChildList);
			TNodeFSFolder_Unlock(dummy1);
			fs_handle_free((slim_handle)new_node);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		
		JLTUNIT_TESTCASE_START("illegal case_01(When out_node is NODEFS_NODE_NIL)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, NODEFS_NODE_NIL, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 6)] == (TNodeFSNode)dummy1);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 7)] == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 8)] == (TNodeFSNode)dummy2);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(When fEditingFlg is slim_false)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSFolder new_node;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_false;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 6)] == (TNodeFSNode)dummy1);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 7)] == NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 8)] == (TNodeFSNode)dummy2);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(fFolderCount is a case more than fMaxFolderCount)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSFolder new_node;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 2;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 8;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = (TNodeFSNode)dummy2;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_TOOMANY);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 6)] == (TNodeFSNode)dummy1);
			JLTUNIT_ASSERT(node_tbl[AppIdx(iself, 7)] == (TNodeFSNode)dummy2);
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(when in_name_len is -1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSFolder new_node;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = -1;
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(in_name_len is a case more than fMaxFolderNameLen)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSFolder new_node;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 15;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_06(When I failed in generation of out_node)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSFolder new_node;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_07(When fChildList does not have in_base_pos)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSFolder new_node;
			TNodeFSFolder res_node;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, (TNodeFSNode)dummy2, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(new_node == NODEFS_NODE_NIL);
			ifolder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifolder->fChildList) == 1);
			pix = TOpaqueList_First(&ifolder->fChildList);
			res_node = (TNodeFSFolder)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == dummy1);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ifilesystem->fFolderCount == 2);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TOpaqueList_Length(&ifilesystem->fAddNodeList) == 0);
			TNodeFS_Unlock(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_08~12(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSFolder dummy1,dummy2;
			TNodeFSNode *node_tbl;
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			TNodeFSFolder new_node;
			iTNodeFSFolder *inew_node;
			slim_int name_len;
			slim_int ret;
			slim_pix pix;
			
			dummy1 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(dummy2);
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[AppIdx(iself, 6)] = (TNodeFSNode)dummy1;
			node_tbl[AppIdx(iself, 7)] = NODEFS_NODE_NIL;
			node_tbl[AppIdx(iself, 8)] = (TNodeFSNode)dummy2;
			node_tbl[AppIdx(iself, 9)] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = slim_strlen(NODEFS_CREATE_FOLDER_NAME);
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFS_CreateFolder(filesystem, folder, NODEFS_CREATE_FOLDER_NAME, name_len,
			                           NODEFS_USER_TYPE1, (TNodeFSNode)dummy1, &new_node);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			TOpaqueList_Finalize(&ifilesystem->fAddNodeList);
			TOpaqueList_Finalize(&ifilesystem->fDelNodeList);
			fs_handle_free(ifilesystem->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(filesystem);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)filesystem);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
			if (new_node != NODEFS_NODE_NIL) {
				inew_node = TNodeFSFolder_Lock(new_node);
				TString_Delete(inew_node->fFolderName);
				TOpaqueList_Finalize(&inew_node->fChildList);
				TNodeFSFolder_Unlock(new_node);
				fs_handle_free((slim_handle)new_node);
			}
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFS_MaxFolderNameLen(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Gets fMaxFolderNameLen)");
		{
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int ret;
			
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem != slim_nil);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fConfig.fMaxFolderNameLen = 12;
			TNodeFS_Unlock(filesystem);
			
			ret = TNodeFS_MaxFolderNameLen(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ret == ifilesystem->fConfig.fMaxFolderNameLen);
			TNodeFS_Unlock(filesystem);
			JLTUNIT_ASSERT(ret == 12);
			
			fs_handle_free((slim_handle)filesystem);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFS_IsEditing(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Gets fEditingFlg)");
		{
			TNodeFS filesystem;
			iTNodeFS *ifilesystem;
			slim_int ret;
			
			filesystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(filesystem != slim_nil);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_false;
			TNodeFS_Unlock(filesystem);
			
			ret = TNodeFS_IsEditing(filesystem);
			
			ifilesystem = TNodeFS_Lock(filesystem);
			JLTUNIT_ASSERT(ret == ifilesystem->fEditingFlg);
			TNodeFS_Unlock(filesystem);
			JLTUNIT_ASSERT(ret == slim_false);
			
			fs_handle_free((slim_handle)filesystem);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
nodefs_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_NodeFS_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_NodeFS_New);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_CreateRootFolder",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_CreateRootFolder);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_NodeFS_ID2Name",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_NodeFS_ID2Name);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_DeleteNode",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_DeleteNode);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_DeleteFolder",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_DeleteFolder);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_Load",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_Load);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_EditStart",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_EditStart);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_EditWrite",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_EditWrite);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_EditCancel",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_EditCancel);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_CreateAppNode",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_CreateAppNode);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_CreateFolder",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_CreateFolder);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_MaxFolderNameLen",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_MaxFolderNameLen);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFS", "JUTSuite_TNodeFS_IsEditing",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFS_IsEditing);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
