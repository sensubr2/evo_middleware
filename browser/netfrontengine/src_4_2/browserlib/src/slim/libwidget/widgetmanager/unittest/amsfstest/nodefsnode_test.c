/*
 * nodefsnode_test.c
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
#include <slim/private/libamsfs/nodefs_p.h>
#include <slim/private/libamsfs/nodefsfolder_p.h>


#define NODEFSNODE_WORK_USERDATA1 "NodeFS"
#define NODEFSNODE_WORK_USERDATA2 "NodeFSNode"

static void
JUTSuite_TNodeFSNode_ID(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Gets fID)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_int id;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fID = 1;
			TNodeFSNode_Unlock(self);
			
			id = TNodeFSNode_ID(self);
			
			JLTUNIT_ASSERT(id == 1);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
JUTSuite_TNodeFSNode_IsApp(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Node Tyep AMSFS_TREE_NODE_TYPE_APP)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_bool type;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fType  = AMSFS_TREE_NODE_TYPE_APP;
			TNodeFSNode_Unlock(self);
			
			type = TNodeFSNode_IsApp(self);
			
			JLTUNIT_ASSERT(type == slim_true);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Node Tyep Not AMSFS_TREE_NODE_TYPE_APP)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_bool type;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fType  = AMSFS_TREE_NODE_TYPE_FOLDER;
			TNodeFSNode_Unlock(self);
			
			type = TNodeFSNode_IsApp(self);
			
			JLTUNIT_ASSERT(type == slim_false);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
JUTSuite_TNodeFSNode_IsFolder(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Node Tyep AMSFS_TREE_NODE_TYPE_FOLDER)");
		{
			TNodeFSFolder self;
			iTNodeFSFolder *iself;
			slim_bool type;
			
			self = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSFolder_Lock(self);
			iself->fBase.fType  = AMSFS_TREE_NODE_TYPE_FOLDER;
			TNodeFSFolder_Unlock(self);
			
			type = TNodeFSNode_IsFolder((TNodeFSNode)self);
			
			JLTUNIT_ASSERT(type == slim_true);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Node Tyep Not AMSFS_TREE_NODE_TYPE_FOLDER)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_bool type;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fType  = AMSFS_TREE_NODE_TYPE_APP;
			TNodeFSNode_Unlock(self);
			
			type = TNodeFSNode_IsFolder(self);
			
			JLTUNIT_ASSERT(type == slim_false);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
JUTSuite_TNodeFSNode_UserType(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Gets fUserType)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_int usertype;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fUserType  = 5;
			TNodeFSNode_Unlock(self);
			
			usertype = TNodeFSNode_UserType(self);
			
			JLTUNIT_ASSERT(usertype == 5);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
JUTSuite_TNodeFSNode_Parent(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Not Root Node)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			TNodeFSFolder fsfolder;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fParent = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(iself->fParent != slim_nil);
			TNodeFSNode_Unlock(self);
			
			fsfolder = TNodeFSNode_Parent(self);
			
			JLTUNIT_ASSERT(fsfolder != NODEFS_NODE_NIL);
			
			iself = TNodeFSNode_Lock(self);
			fs_handle_free((slim_handle)iself->fParent);
			TNodeFSNode_Unlock(self);
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Root Node)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			TNodeFSFolder fsfolder;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fParent = NODEFS_NODE_NIL;
			TNodeFSNode_Unlock(self);
			
			fsfolder = TNodeFSNode_Parent(self);
			
			JLTUNIT_ASSERT(fsfolder == NODEFS_NODE_NIL);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
} 
static void
JUTSuite_TNodeFSNode_UserData(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Set User data)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_opaque userdata;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fUserData = (slim_opaque)(NODEFSNODE_WORK_USERDATA2);
			TNodeFSNode_Unlock(self);
			
			userdata = TNodeFSNode_UserData(self);
			
			JLTUNIT_ASSERT(slim_strcmp((slim_char *)(userdata), NODEFSNODE_WORK_USERDATA2) == 0);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(notset Udser data)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_opaque userdata;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fUserData = slim_nil;
			TNodeFSNode_Unlock(self);
			
			userdata = TNodeFSNode_UserData(self);
			
			JLTUNIT_ASSERT(userdata == slim_nil);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
JUTSuite_TNodeFSNode_SetUserData(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(UserData has set it And Set UserData)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_opaque userdata;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fUserData = (slim_opaque)(NODEFSNODE_WORK_USERDATA1);
			TNodeFSNode_Unlock(self);
			
			userdata = TNodeFSNode_SetUserData(self, (slim_opaque)(NODEFSNODE_WORK_USERDATA2));
			
			JLTUNIT_ASSERT(slim_strcmp((slim_char *)(userdata), NODEFSNODE_WORK_USERDATA1) == 0);
			iself = TNodeFSNode_Locate(self);
			JLTUNIT_ASSERT(slim_strcmp((slim_char *)(iself->fUserData), NODEFSNODE_WORK_USERDATA2) == 0);
			TNodeFSNode_Unlocate(self);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(UserData has set it And NotSet UserData)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_opaque userdata;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fUserData = (slim_opaque)(NODEFSNODE_WORK_USERDATA1);
			TNodeFSNode_Unlock(self);
			
			userdata = TNodeFSNode_SetUserData(self, slim_nil);
			
			JLTUNIT_ASSERT(slim_strcmp((slim_char *)(userdata), NODEFSNODE_WORK_USERDATA1) == 0);
			iself = TNodeFSNode_Locate(self);
			JLTUNIT_ASSERT(iself->fUserData == slim_nil);
			TNodeFSNode_Unlocate(self);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(UserData has Notset it And Set UserData)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_opaque userdata;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fUserData = slim_nil;
			TNodeFSNode_Unlock(self);
			
			userdata = TNodeFSNode_SetUserData(self, (slim_opaque)(NODEFSNODE_WORK_USERDATA2));
			
			JLTUNIT_ASSERT(userdata == slim_nil);
			iself = TNodeFSNode_Locate(self);
			JLTUNIT_ASSERT(slim_strcmp((slim_char *)(iself->fUserData), NODEFSNODE_WORK_USERDATA2) == 0);
			TNodeFSNode_Unlocate(self);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(UserData has Notset it And NotSet UserData)");
		{
			TNodeFSNode self;
			iTNodeFSNode *iself;
			slim_opaque userdata;
			
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			
			iself = TNodeFSNode_Lock(self);
			iself->fUserData = slim_nil;
			TNodeFSNode_Unlock(self);
			
			userdata = TNodeFSNode_SetUserData(self, slim_nil);
			
			JLTUNIT_ASSERT(userdata == slim_nil);
			iself = TNodeFSNode_Locate(self);
			JLTUNIT_ASSERT(iself->fUserData == slim_nil);
			TNodeFSNode_Unlocate(self);
			
			fs_handle_free((slim_handle)(self));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
JUTSuite_TNodeFSNode_DeleteNode(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Call back NodeFS_DeleteNode)");
		{
			TNodeFSNode   self, dummy, *node_tbl;
			TNodeFS       node_fs;
			TNodeFSFolder fs_folder;
			iTNodeFSNode   *iself;
			iTNodeFS       *inode_fs;
			iTNodeFSFolder *ifs_folder;
			slim_pix w_pix;
			slim_int ret;
			
			dummy = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy != slim_nil);
			self = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(self != slim_nil);
			node_fs = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
			SLIM_ASSERT(node_fs != slim_nil);
			fs_folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(fs_folder != slim_nil);
			
			inode_fs = TNodeFS_Lock(node_fs);
			inode_fs->fConfig.fNodeFinalizeProc = slim_nil;
			inode_fs->fEditingFlg = slim_true;
			inode_fs->fAppCount = 2;
			inode_fs->fOrgNodeTbl.fSize     = 10 + 10 + 1;
			inode_fs->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * inode_fs->fOrgNodeTbl.fSize);
			node_tbl = fs_handle_lock(inode_fs->fOrgNodeTbl.fTbl);
			node_tbl[1] = dummy;
			node_tbl[2] = self;
			fs_handle_unlock(inode_fs->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&inode_fs->fAddNodeList);
			w_pix = TOpaqueList_Append(&inode_fs->fAddNodeList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			w_pix = TOpaqueList_Append(&inode_fs->fAddNodeList,  (slim_opaque)(self));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFS_Unlock(node_fs);
			
			ifs_folder = TNodeFSFolder_Lock(fs_folder);
			TOpaqueList_Initialize(&ifs_folder->fChildList);
			w_pix = TOpaqueList_Append(&ifs_folder->fChildList,  (slim_opaque)(dummy));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			w_pix = TOpaqueList_Append(&ifs_folder->fChildList,  (slim_opaque)(self));
			SLIM_ASSERT(w_pix != slim_pix_nil);
			TNodeFSFolder_Unlock(fs_folder);

			iself = TNodeFSNode_Lock(self);
			iself->fType = AMSFS_TREE_NODE_TYPE_APP;
			iself->fID = 2;
			iself->fFileSystem = node_fs;
			iself->fParent = fs_folder;
			TNodeFSNode_Unlock(self);

			ret = TNodeFSNode_DeleteNode(self);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			inode_fs = TNodeFS_Lock(node_fs);
			JLTUNIT_ASSERT(inode_fs->fAppCount == 1);
			node_tbl = fs_handle_lock(inode_fs->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[1] == dummy);
			JLTUNIT_ASSERT(node_tbl[2] == NODEFS_NODE_NIL);
			fs_handle_unlock(inode_fs->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(TObjectList_Length(&inode_fs->fAddNodeList) == 1);
			w_pix = TObjectList_First(&inode_fs->fAddNodeList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&inode_fs->fAddNodeList, w_pix) == dummy);
			TNodeFSFolder_Unlock(node_fs);

			ifs_folder = TNodeFSFolder_Lock(fs_folder);
			JLTUNIT_ASSERT(TObjectList_Length(&ifs_folder->fChildList) == 1);
			w_pix = TObjectList_First(&ifs_folder->fChildList);
			JLTUNIT_ASSERT(TObjectList_GetItem(&ifs_folder->fChildList, w_pix) == dummy);
			TNodeFSFolder_Unlock(fs_folder);

			ifs_folder = TNodeFSFolder_Lock(fs_folder);
			TOpaqueList_Finalize(&ifs_folder->fChildList);
			TNodeFSFolder_Unlock(fs_folder);
			
			inode_fs = TNodeFS_Lock(node_fs);
			TOpaqueList_Finalize(&inode_fs->fAddNodeList);
			fs_handle_free(inode_fs->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(node_fs);
			
			fs_handle_free((slim_handle)(node_fs));
			fs_handle_free((slim_handle)(fs_folder));
			fs_handle_free((slim_handle)(dummy));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
nodefsnode_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSNode", "TNodeFSNode_ID",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSNode_ID);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSNode", "TNodeFSNode_IsApp",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSNode_IsApp);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSNode", "TNodeFSNode_IsFolder",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSNode_IsFolder);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSNode", "TNodeFSNode_UserType",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSNode_UserType);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSNode", "TNodeFSNode_Parent",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSNode_Parent);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSNode", "TNodeFSNode_UserData",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSNode_UserData);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSNode", "TNodeFSNode_SetUserData",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSNode_SetUserData);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSNode", "TNodeFSNode_DeleteNode",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSNode_DeleteNode);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
