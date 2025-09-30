/*
 * nodefsfolder_test.c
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
#include <slim/private/libamsfs/nodefsnode_p.h>
#include <slim/private/libamsfs/nodefsfolder_p.h>


#define NODEFSFOLDER_FOLDER_NAME "NodeFSFolder"

/* Test Utility Functions */
static void
JUTUtil_TNodeFSFolder_CreateDummyNode(TNodeFSNode out_dummy[], slim_int in_dummy_count)
{
	slim_int i;
	iTNodeFSNode *inode;
	
	for (i = 0; i < in_dummy_count; i++) {
		out_dummy[i] = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
		SLIM_ASSERT(out_dummy[i]);
		inode = TNodeFSNode_Lock(out_dummy[i]);
		inode->fID = i;
		TNodeFSNode_Unlock(out_dummy[i]);
	}
	return;
}
static void
JUTUtil_TNodeFSFolder_DeleteDummyNode(TNodeFSNode in_dummy[], slim_int in_dummy_count)
{
	slim_int i;
	
	for (i = 0; i < in_dummy_count; i++) {
		fs_handle_free((slim_handle)in_dummy[i]);
	}
	return;
}
static void
JUTUtil_TNodeFSFolder_AppendChild(TNodeFSFolder self, TNodeFSNode in_child[], slim_int in_child_count)
{
	iTNodeFSFolder *iself;
	iTNodeFSNode *ichild;
	slim_int i;
	slim_pix pix;
	
	iself = TNodeFSFolder_Lock(self);
	for (i = 0; i < in_child_count; i++) {
		pix = TOpaqueList_Append(&iself->fChildList, (slim_opaque)in_child[i]);
		SLIM_ASSERT(pix != slim_pix_nil);
		ichild = TNodeFSNode_Lock(in_child[i]);
		ichild->fParent = self;
		TNodeFSNode_Unlock(in_child[i]);
	}
	TNodeFSFolder_Unlock(self);
	return;
}
static void
JUTUtil_TNodeFSFolder_CreateTNodeFS(TNodeFSFolder self, slim_bool in_editing, slim_int in_maxcount)
{
	iTNodeFSFolder *iself;
	iTNodeFS *ifilesystem;
	
	iself = TNodeFSFolder_Lock(self);
	iself->fBase.fFileSystem = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
	ifilesystem = TNodeFS_Locate(iself->fBase.fFileSystem);
	ifilesystem->fEditingFlg = in_editing;
	ifilesystem->fConfig.fMaxFolderCount = in_maxcount;
	ifilesystem->fConfig.fMaxAppCount = in_maxcount;
	ifilesystem->fConfig.fMaxFolderNameLen = 15;
	TNodeFS_Unlocate(iself->fBase.fFileSystem);
	iself->fBase.fType = AMSFS_TREE_NODE_TYPE_FOLDER;
	TNodeFSFolder_Unlock(self);
	return;
}
static TNodeFSFolder
JUTUtil_TNodeFSFolder_CreateNodeTree(TNodeFSNode node_list[])
{
	TNodeFSFolder root, folder_a, folder_b, folder_c, folder_d;
	TNodeFSNode app_a, app_b, app_c, app_d, app_e, app_f;
	iTNodeFSFolder *ifolder;
	slim_bool bret;
	TNodeFSNode nodes[2];
	
	root = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
	SLIM_ASSERT(root);
	node_list[0] = (TNodeFSNode)root;
	JUTUtil_TNodeFSFolder_CreateTNodeFS(root, slim_true, 5);
	folder_a = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
	SLIM_ASSERT(folder_a);
	node_list[1] = (TNodeFSNode)folder_a;
	JUTUtil_TNodeFSFolder_CreateTNodeFS(folder_a, slim_true, 5);
	folder_b = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
	SLIM_ASSERT(folder_b);
	node_list[2] = (TNodeFSNode)folder_b;
	JUTUtil_TNodeFSFolder_CreateTNodeFS(folder_b, slim_true, 5);
	folder_c = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
	SLIM_ASSERT(folder_c);
	node_list[3] = (TNodeFSNode)folder_c;
	JUTUtil_TNodeFSFolder_CreateTNodeFS(folder_c, slim_true, 5);
	folder_d = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
	SLIM_ASSERT(folder_d);
	node_list[4] = (TNodeFSNode)folder_d;
	JUTUtil_TNodeFSFolder_CreateTNodeFS(folder_d, slim_true, 5);
	app_a = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	node_list[5] = app_a;
	app_b = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	node_list[6] = app_b;
	app_c = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	node_list[7] = app_c;
	app_d = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	node_list[8] = app_d;
	app_e = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	node_list[9] = app_e;
	app_f = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	node_list[10] = app_f;
	
	ifolder = TNodeFSFolder_Lock(folder_d);
	bret = TOpaqueList_Initialize(&ifolder->fChildList);
	SLIM_ASSERT(bret != slim_false);
	TNodeFSFolder_Unlock(folder_d);
	nodes[0] = app_e;
	nodes[1] = app_f;
	JUTUtil_TNodeFSFolder_AppendChild(folder_d, nodes, 2);
	
	ifolder = TNodeFSFolder_Lock(folder_c);
	bret = TOpaqueList_Initialize(&ifolder->fChildList);
	SLIM_ASSERT(bret != slim_false);
	TNodeFSFolder_Unlock(folder_c);
	nodes[0] = app_d;
	nodes[1] = (TNodeFSNode)folder_d;
	JUTUtil_TNodeFSFolder_AppendChild(folder_c, nodes, 2);
	
	ifolder = TNodeFSFolder_Lock(folder_b);
	bret = TOpaqueList_Initialize(&ifolder->fChildList);
	SLIM_ASSERT(bret != slim_false);
	TNodeFSFolder_Unlock(folder_b);
	nodes[0] = app_c;
	nodes[1] = (TNodeFSNode)folder_c;
	JUTUtil_TNodeFSFolder_AppendChild(folder_b, nodes, 2);
	
	ifolder = TNodeFSFolder_Lock(folder_a);
	bret = TOpaqueList_Initialize(&ifolder->fChildList);
	SLIM_ASSERT(bret != slim_false);
	TNodeFSFolder_Unlock(folder_a);
	nodes[0] = app_b;
	nodes[1] = (TNodeFSNode)folder_b;
	JUTUtil_TNodeFSFolder_AppendChild(folder_a, nodes, 2);
	
	ifolder = TNodeFSFolder_Lock(root);
	bret = TOpaqueList_Initialize(&ifolder->fChildList);
	SLIM_ASSERT(bret != slim_false);
	TNodeFSFolder_Unlock(root);
	nodes[0] = app_a;
	nodes[1] = (TNodeFSNode)folder_a;
	JUTUtil_TNodeFSFolder_AppendChild(root, nodes, 2);
	ifolder = TNodeFSFolder_Lock(root);
	ifolder->fBase.fParent = NODEFS_NODE_NIL;
	TNodeFSFolder_Unlock(root);
	
	return root;
}
static void
JUTUtil_TNodeFSFolder_DeleteNodeTree(TNodeFSFolder folder)
{
	iTNodeFSFolder *ifolder;
	TNodeFSNode node;
	iTNodeFSNode *inode;
	slim_pix pix;
	slim_int node_type;
	
	ifolder = TNodeFSFolder_Lock(folder);
	pix = TOpaqueList_First(&ifolder->fChildList);
	while (pix != slim_pix_nil) {
		node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
		inode = TNodeFSNode_Lock(node);
		node_type = inode->fType;
		TNodeFSNode_Unlock(node);
		if (node_type == AMSFS_TREE_NODE_TYPE_FOLDER) {
			JUTUtil_TNodeFSFolder_DeleteNodeTree((TNodeFSFolder)node);
		} else {
			fs_handle_free((slim_handle)node);
		}
		pix = TOpaqueList_Next(&ifolder->fChildList, pix);
	}
	TOpaqueList_Finalize(&ifolder->fChildList);
	fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
	TNodeFSFolder_Unlock(folder);
	fs_handle_free((slim_handle)folder);
	return;
}
/* Stub functions */

/* Test Suite Functions */
static void
JUTSuite_TNodeFSFolder_Name(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Gets folder name)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TString folder_name;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ifolder->fFolderName = String_NewCS(NODEFSFOLDER_FOLDER_NAME);
			SLIM_ASSERT(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			
			folder_name = TNodeFSFolder_Name(folder);
			
			ifolder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(folder_name == ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			JLTUNIT_ASSERT(TString_EqualCS(folder_name, NODEFSFOLDER_FOLDER_NAME) != slim_false);
			
			TString_Delete(folder_name);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_ChildrenCount(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When there is a child node more than 1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_bool bret;
			slim_int ret;
			TNodeFSNode dummy[3];
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			
			ret = TNodeFSFolder_ChildrenCount(folder);
			JLTUNIT_ASSERT(ret == 3);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When there is not a child node)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_bool bret;
			slim_int ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_ChildrenCount(folder);
			JLTUNIT_ASSERT(ret == 0);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_BeginVisit(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When there is a child node more than 1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			JLTUNIT_ASSERT(ret != slim_false);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When there is not a child node)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_bool ret;
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			JLTUNIT_ASSERT(ret == slim_false);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_visit is slim_nil)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_bool ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_BeginVisit(folder, slim_nil);
			JLTUNIT_ASSERT(ret == slim_false);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_VisitFirst(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When there is a child node more than 1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			slim_bool ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, &dummy[0], 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitFirst(folder, &visit);
			JLTUNIT_ASSERT(child == dummy[0]);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When inout_visit is slim_nil)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitFirst(folder, slim_nil);
			JLTUNIT_ASSERT(child == NODEFS_NODE_NIL);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitFirst(folder, &visit);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_VisitLast(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When there is a child node more than 1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitLast(folder, &visit);
			JLTUNIT_ASSERT(child == dummy[2]);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When inout_visit is slim_nil)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitLast(folder, slim_nil);
			JLTUNIT_ASSERT(child == NODEFS_NODE_NIL);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitLast(folder, &visit);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_VisitNext(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When there is a child node more than 1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			child = TNodeFSFolder_VisitFirst(folder, &visit);
			SLIM_ASSERT(child != NODEFS_NODE_NIL);
			
			child = TNodeFSFolder_VisitNext(folder, &visit);
			JLTUNIT_ASSERT(child == dummy[1]);
			child = TNodeFSFolder_VisitNext(folder, &visit);
			JLTUNIT_ASSERT(child == dummy[2]);
			child = TNodeFSFolder_VisitNext(folder, &visit);
			JLTUNIT_ASSERT(child == NODEFS_NODE_NIL);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(A case after TNodeFSFolder_VisitLast practice)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			child = TNodeFSFolder_VisitLast(folder, &visit);
			SLIM_ASSERT(child != NODEFS_NODE_NIL);
			
			child = TNodeFSFolder_VisitNext(folder, &visit);
			JLTUNIT_ASSERT(child == NODEFS_NODE_NIL);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When inout_visit is slim_nil)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitNext(folder, slim_nil);
			JLTUNIT_ASSERT(child == NODEFS_NODE_NIL);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitNext(folder, &visit);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_VisitPrev(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When there is a child node more than 1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			child = TNodeFSFolder_VisitLast(folder, &visit);
			SLIM_ASSERT(child != NODEFS_NODE_NIL);
			
			child = TNodeFSFolder_VisitPrev(folder, &visit);
			JLTUNIT_ASSERT(child == dummy[1]);
			child = TNodeFSFolder_VisitPrev(folder, &visit);
			JLTUNIT_ASSERT(child == dummy[0]);
			child = TNodeFSFolder_VisitPrev(folder, &visit);
			JLTUNIT_ASSERT(child == NODEFS_NODE_NIL);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(A case after TNodeFSFolder_VisitFirst practice)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			child = TNodeFSFolder_VisitFirst(folder, &visit);
			SLIM_ASSERT(child != NODEFS_NODE_NIL);
			
			child = TNodeFSFolder_VisitPrev(folder, &visit);
			JLTUNIT_ASSERT(child == NODEFS_NODE_NIL);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When inout_visit is slim_nil)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitPrev(folder, slim_nil);
			JLTUNIT_ASSERT(child == NODEFS_NODE_NIL);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode child;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			child = TNodeFSFolder_VisitPrev(folder, &visit);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_EndVisit(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When there is a child node more than 1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_bool ret;
			TNodeFSNode dummy[3];
			TNodeFSFolderVisit visit;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateDummyNode(dummy, 3);
			JUTUtil_TNodeFSFolder_AppendChild(folder, dummy, 3);
			ret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(ret != slim_false);
			
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(dummy, 3);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_visit is slim_nil)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_bool ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			ret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(ret != slim_false);
			TNodeFSFolder_Unlock(folder);
			ret = TNodeFSFolder_BeginVisit(folder, slim_nil);
			SLIM_ASSERT(ret == slim_false);
			
			TNodeFSFolder_EndVisit(folder, slim_nil);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_Rename(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When an argument is normal)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			ifolder = TNodeFSFolder_Lock(folder);
			ifolder->fFolderName = String_NewCS(NODEFSFOLDER_FOLDER_NAME);
			SLIM_ASSERT(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_Rename(folder, SLIM_T("abcdefg"), 7);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(TString_EqualCS(ifolder->fFolderName, SLIM_T("abcdefg")) != slim_false);
			
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TString_Delete(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When fEditingFlg is slim_false)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_false, 15);
			ifolder = TNodeFSFolder_Lock(folder);
			ifolder->fFolderName = String_NewCS(NODEFSFOLDER_FOLDER_NAME);
			SLIM_ASSERT(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_Rename(folder, SLIM_T("abcdefg"), 7);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			ifolder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(TString_EqualCS(ifolder->fFolderName, NODEFSFOLDER_FOLDER_NAME) != slim_false);
			
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TString_Delete(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(in_name_len is a case more than fMaxFolderNameLen)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			ifolder = TNodeFSFolder_Lock(folder);
			ifolder->fFolderName = String_NewCS(NODEFSFOLDER_FOLDER_NAME);
			SLIM_ASSERT(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_Rename(folder, SLIM_T("abcdefghijklmnop"), 16);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(TString_EqualCS(ifolder->fFolderName, NODEFSFOLDER_FOLDER_NAME) != slim_false);
			
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TString_Delete(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(in_name_len is -1)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			ifolder = TNodeFSFolder_Lock(folder);
			ifolder->fFolderName = String_NewCS(NODEFSFOLDER_FOLDER_NAME);
			SLIM_ASSERT(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_Rename(folder, SLIM_T("abcdefg"), -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			JLTUNIT_ASSERT(TString_EqualCS(ifolder->fFolderName, NODEFSFOLDER_FOLDER_NAME) != slim_false);
			
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TString_Delete(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			ifolder = TNodeFSFolder_Lock(folder);
			ifolder->fFolderName = String_NewCS(NODEFSFOLDER_FOLDER_NAME);
			SLIM_ASSERT(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_Rename(folder, SLIM_T("abcdefg"), 7);
			
			ifolder = TNodeFSFolder_Lock(folder);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TString_Delete(ifolder->fFolderName);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_Reorder(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1-1(When an argument is normal(1))");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[4];
			slim_int order_map[] = {2, 3, 1, 0};
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			iTNodeFSNode *ichild;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 4);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 4; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[order_map[i]]);
				ichild = TNodeFSNode_Lock(reorder_child);
				JLTUNIT_ASSERT(ichild->fID == order_map[i]);
				TNodeFSNode_Unlock(reorder_child);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1-2(When an argument is normal(2))");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[8];
			slim_int order_map[] = {7, 6, 5, 4, 3, 2, 1, 0};
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			iTNodeFSNode *ichild;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 8);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 8);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 8);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 8; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[order_map[i]]);
				ichild = TNodeFSNode_Lock(reorder_child);
				JLTUNIT_ASSERT(ichild->fID == order_map[i]);
				TNodeFSNode_Unlock(reorder_child);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 8);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1-3(When an argument is normal(3))");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[12];
			slim_int order_map[] = {0, 11, 2, 9, 4, 7, 6, 5, 8, 3, 10, 1}; 
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			iTNodeFSNode *ichild;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 12);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 12);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 12);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 12; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[order_map[i]]);
				ichild = TNodeFSNode_Lock(reorder_child);
				JLTUNIT_ASSERT(ichild->fID == order_map[i]);
				TNodeFSNode_Unlock(reorder_child);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 12);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(I sort it, and a turn of before and after is the same case)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[4];
			slim_int order_map[] = {0, 1, 2, 3};
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			iTNodeFSNode *ichild;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 4);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 4; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[order_map[i]]);
				ichild = TNodeFSNode_Lock(reorder_child);
				JLTUNIT_ASSERT(ichild->fID == order_map[i]);
				TNodeFSNode_Unlock(reorder_child);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(fEditingFlg is slim_false)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[4];
			slim_int order_map[] = {0, 1, 2, 3};
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_false, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 4);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 4; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[i]);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(in_order_map is slim_nil)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[4];
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			ret = TNodeFSFolder_Reorder(folder, slim_nil, 4);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 4; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[i]);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When in_order_map_len does not accord with the number of a child node)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[4];
			slim_int order_map[] = {0, 1, 2, 3};
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 2);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 4; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[i]);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(When an element of in_order_map is unjust)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[4];
			slim_int order_map[] = {3, 1, 2, 3};
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 4);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 4; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[i]);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(When an element of in_order_map is unjust(number > in_order_map)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[4];
			slim_int order_map[] = {10, 1, 2, 3};
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 4);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 4; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[i]);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(When I failed in security of bit_tbl)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_int i;
			TNodeFSNode child[4];
			slim_int order_map[] = {2, 1, 0, 3};
			TNodeFSFolderVisit visit;
			slim_bool bret;
			TNodeFSNode reorder_child;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TNodeFSFolder_Reorder(folder, order_map, 4);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TNodeFSFolder_BeginVisit(folder, &visit);
			SLIM_ASSERT(bret != slim_false);
			reorder_child = TNodeFSFolder_VisitFirst(folder, &visit);
			for (i = 0; i < 4; i++ ) {
				JLTUNIT_ASSERT(reorder_child == child[i]);
				reorder_child = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			TNodeFSNode child[4];
			slim_int order_map[] = {2, 1, 0, 3};
			slim_bool bret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			JUTUtil_TNodeFSFolder_CreateDummyNode(child, 4);
			JUTUtil_TNodeFSFolder_AppendChild(folder, child, 4);
			
			ret = TNodeFSFolder_Reorder(folder, order_map, 4);
			
			JUTUtil_TNodeFSFolder_DeleteDummyNode(child, 4);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8(in_order_map is zero)");
		{
			typedef struct WorkData_ {
				int fLength;
				int fZeroArray[0];
			} WorkData;
			
			WorkData work_data;
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_bool bret;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder != slim_nil);
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			JUTUtil_TNodeFSFolder_CreateTNodeFS(folder, slim_true, 15);
			
			work_data.fLength = 0;
			ret = TNodeFSFolder_Reorder(folder, work_data.fZeroArray, work_data.fLength);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			fs_handle_free((slim_handle)ifolder->fBase.fFileSystem);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_MoveFrom(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When in_node is AppNode-D)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSFolder old_parent;
			TNodeFSNode node;
			TNodeFSNode res_node;
			iTNodeFSNode *inode;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_pix pix;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = node_list[8];
			
			inode = TNodeFSNode_Locate(node);
			old_parent = inode->fParent;
			TNodeFSNode_Unlocate(node);
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(current);
			pix = TOpaqueList_Last(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == node);
			TNodeFSFolder_Unlock(current);
			
			inode = TNodeFSNode_Lock(node);
			JLTUNIT_ASSERT(inode->fParent == current);
			TNodeFSNode_Unlock(node);
			
			ifolder = TNodeFSFolder_Lock(old_parent);
			pix = TOpaqueList_First(&ifolder->fChildList);
			while (pix != slim_pix_nil) {
				res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
				if (res_node == node) {
					JLTUNIT_ASSERT(0);
				}
				pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			}
			TNodeFSFolder_Unlock(old_parent);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When in_node is AppNode-A)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode node;
			TNodeFSNode res_node;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_pix pix;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = node_list[5];
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(current);
			pix = TOpaqueList_Last(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == node);
			TNodeFSFolder_Unlock(current);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(When in_node is Folder-D)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode node;
			TNodeFSNode res_node;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_pix pix;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = node_list[4];
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(current);
			pix = TOpaqueList_Last(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == node);
			TNodeFSFolder_Unlock(current);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(When there is in_base_pos in fChildList)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode base;
			TNodeFSNode node;
			TNodeFSNode res_node;
			iTNodeFSFolder *ifolder;
			slim_int ret;
			slim_pix pix;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = node_list[5];
			base = node_list[7];
			
			ret = TNodeFSFolder_Move(current, node, base);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(current);
			pix = TOpaqueList_First(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == node);
			TNodeFSFolder_Unlock(current);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_node is NODEFS_NODE_NIL)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			slim_int ret;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			
			ret = TNodeFSFolder_Move(current, NODEFS_NODE_NIL, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When fEditingFlg is slim_false)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			iTNodeFSFolder *icurrent;
			iTNodeFS *ifilesystem;
			TNodeFSNode node;
			slim_int ret;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			icurrent = TNodeFSFolder_Lock(current);
			ifilesystem = TNodeFS_Locate(icurrent->fBase.fFileSystem);
			ifilesystem->fEditingFlg = slim_false;
			TNodeFS_Unlocate(icurrent->fBase.fFileSystem);
			TNodeFSFolder_Unlock(current);
			node = node_list[5];
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When in_node is current)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode node;
			slim_int ret;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = (TNodeFSNode)current;
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(When in_node is ancestors of current)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode node;
			slim_int ret;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = (TNodeFSNode)node_list[1];
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(When in_node is root)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode node;
			slim_int ret;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = (TNodeFSNode)root;
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(in_node in the case of a child node of current )");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode node;
			slim_int ret;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = node_list[7];
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(When fChildList does not have in_base_pos)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode base;
			TNodeFSNode node;
			slim_int ret;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = node_list[5];
			base = node_list[10];
			
			ret = TNodeFSFolder_Move(current, node, base);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8-9(manual test)");
		{
			TNodeFSNode node_list[11];
			TNodeFSFolder root;
			TNodeFSFolder current;
			TNodeFSNode node;
			slim_int ret;
			
			root = JUTUtil_TNodeFSFolder_CreateNodeTree(node_list);
			current = (TNodeFSFolder)node_list[2];
			node = node_list[5];
			
			ret = TNodeFSFolder_Move(current, node, NODEFS_NODE_NIL);
			
			JUTUtil_TNodeFSFolder_DeleteNodeTree(root);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_CreateAppNode(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Call back NodeFS_CreateAppNode)");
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
			
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fAppCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			ifolder = TNodeFSFolder_Lock(folder);
			ifolder->fBase.fFileSystem = filesystem;
			TOpaqueList_Initialize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[1] = dummy1;
			node_tbl[2] = NODEFS_NODE_NIL;
			node_tbl[3] = dummy2;
			node_tbl[4] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFSFolder_CreateAppNode(folder, 1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(new_node != NODEFS_NODE_NIL);
			inew_node = TNodeFSNode_Lock(new_node);
			JLTUNIT_ASSERT(inew_node->fID == 2);
			JLTUNIT_ASSERT(inew_node->fType == AMSFS_TREE_NODE_TYPE_APP);
			JLTUNIT_ASSERT(inew_node->fUserType == 1);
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
			JLTUNIT_ASSERT(node_tbl[2] == new_node);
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
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_CreateFolder(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Call back NodeFS_CreateFolder)");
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
			
			ifilesystem = TNodeFS_Lock(filesystem);
			ifilesystem->fEditingFlg = slim_true;
			ifilesystem->fFolderCount = 2;
			ifilesystem->fConfig.fMaxAppCount = 5;
			ifilesystem->fConfig.fMaxFolderCount = 5;
			ifilesystem->fConfig.fMaxFolderNameLen = 20;
			ifilesystem->fOrgNodeTbl.fSize = 11;
			ifilesystem->fOrgNodeTbl.fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * ifilesystem->fOrgNodeTbl.fSize);
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Initialize(&ifolder->fChildList);
			ifolder->fBase.fFileSystem = filesystem;
			TNodeFSFolder_Unlock(folder);
			node_tbl = fs_handle_lock(ifilesystem->fOrgNodeTbl.fTbl);
			node_tbl[6] = (TNodeFSNode)dummy1;
			node_tbl[7] = NODEFS_NODE_NIL;
			node_tbl[8] = (TNodeFSNode)dummy2;
			node_tbl[9] = NODEFS_NODE_NIL;
			fs_handle_unlock(ifilesystem->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&ifilesystem->fAddNodeList);
			TOpaqueList_Initialize(&ifilesystem->fDelNodeList);
			TNodeFS_Unlock(filesystem);
			
			name_len = 19;
			new_node = NODEFS_NODE_NIL;
			ret = TNodeFSFolder_CreateFolder(folder, SLIM_T("NodeFSFolder_Folder"), name_len,
			                           1, NODEFS_NODE_NIL, &new_node);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(new_node != NODEFS_NODE_NIL);
			inew_node = TNodeFSFolder_Lock(new_node);
			JLTUNIT_ASSERT(TString_EqualCS(inew_node->fFolderName, SLIM_T("NodeFSFolder_Folder")) != slim_false);
			JLTUNIT_ASSERT(inew_node->fBase.fID == -2);
			JLTUNIT_ASSERT(inew_node->fBase.fType == AMSFS_TREE_NODE_TYPE_FOLDER);
			JLTUNIT_ASSERT(inew_node->fBase.fUserType == 1);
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
			JLTUNIT_ASSERT(node_tbl[7] == (TNodeFSNode)new_node);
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
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_DeleteFolder(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Call back NodeFS_DeleteFolder)");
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
			node_tbl[iself->fConfig.fMaxAppCount + 1]                          = (TNodeFSNode)dummy;
			node_tbl[iself->fConfig.fMaxAppCount + SLIM_ABS(-2)] = (TNodeFSNode)folder;
			fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
			TOpaqueList_Initialize(&iself->fAddNodeList);
			TOpaqueList_Initialize(&iself->fDelNodeList);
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
			i_folder->fBase.fID = -2;
			i_folder->fBase.fFileSystem = self;
			i_folder->fBase.fParent = root;
			TOpaqueList_Initialize(&i_folder->fChildList);
			i_folder->fFolderName = String_NewCS(SLIM_T("Node"));
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_DeleteFolder(folder);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			/* TFSNode Check */
			iself = TNodeFS_Lock(self);
			JLTUNIT_ASSERT(iself->fFolderCount == 1);
			node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
			JLTUNIT_ASSERT(node_tbl[iself->fConfig.fMaxAppCount + 1] == (TNodeFSNode)dummy);
			JLTUNIT_ASSERT(node_tbl[iself->fConfig.fMaxAppCount + SLIM_ABS(-2)] == NODEFS_NODE_NIL);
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
			TOpaqueList_Finalize(&iself->fDelNodeList);
			fs_handle_free(iself->fOrgNodeTbl.fTbl);
			TNodeFS_Unlock(self);
			
			fs_handle_free((slim_handle)(self));
			fs_handle_free((slim_handle)(dummy));
			fs_handle_free((slim_handle)(root));
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
JUTSuite_TNodeFSFolder_AddChildList(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When in_base_pos is NODEFS_NODE_NIL)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode add_node;
			TNodeFSNode res_node;
			slim_bool bret;
			slim_int ret;
			slim_pix pix;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			add_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(add_node);
			
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_AddChildList(folder, add_node, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == add_node);
			
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)add_node);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When there is in_base_pos in fChildList)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode add_node,dummy1,dummy2;
			TNodeFSNode res_node;
			slim_bool bret;
			slim_int ret;
			slim_pix pix;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			add_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(add_node);
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix != slim_pix_nil);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy2);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_AddChildList(folder, add_node, dummy2);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			pix = TOpaqueList_Next(&ifolder->fChildList,pix);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == add_node);
			
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)add_node);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_node is NODEFS_NODE_NIL)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			slim_bool bret;
			slim_int ret;
			slim_pix pix;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_AddChildList(folder, NODEFS_NODE_NIL, NODEFS_NODE_NIL);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When fChildList does not have in_base_pos)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode add_node,dummy1,dummy2;
			TNodeFSNode res_node;
			slim_bool bret;
			slim_int ret;
			slim_pix pix;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			add_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(add_node);
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_AddChildList(folder, add_node, dummy2);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifolder = TNodeFSFolder_Lock(folder);
			pix = TOpaqueList_First(&ifolder->fChildList);
			res_node = (TNodeFSNode)TOpaqueList_GetItem(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(res_node == dummy1);
			pix = TOpaqueList_Next(&ifolder->fChildList, pix);
			JLTUNIT_ASSERT(pix == slim_pix_nil);
			
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)add_node);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(manual test)");
		{
			TNodeFSFolder folder;
			iTNodeFSFolder *ifolder;
			TNodeFSNode add_node,dummy1,dummy2;
			slim_bool bret;
			slim_int ret;
			slim_pix pix;
			
			folder = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
			SLIM_ASSERT(folder);
			add_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(add_node);
			dummy1 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy1);
			dummy2 = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
			SLIM_ASSERT(dummy2);
			
			ifolder = TNodeFSFolder_Lock(folder);
			bret = TOpaqueList_Initialize(&ifolder->fChildList);
			SLIM_ASSERT(bret != slim_false);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy1);
			SLIM_ASSERT(pix != slim_pix_nil);
			pix = TOpaqueList_Append(&ifolder->fChildList, (slim_opaque)dummy2);
			SLIM_ASSERT(pix != slim_pix_nil);
			TNodeFSFolder_Unlock(folder);
			
			ret = TNodeFSFolder_AddChildList(folder, add_node, dummy2);
			
			ifolder = TNodeFSFolder_Lock(folder);
			TOpaqueList_Finalize(&ifolder->fChildList);
			TNodeFSFolder_Unlock(folder);
			fs_handle_free((slim_handle)folder);
			fs_handle_free((slim_handle)add_node);
			fs_handle_free((slim_handle)dummy1);
			fs_handle_free((slim_handle)dummy2);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of TNodeFSFolder class */
void
nodefsfolder_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_Name",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_Name);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_ChildrenCount",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_ChildrenCount);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_BeginVisit",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_BeginVisit);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_VisitFirst",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_VisitFirst);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_VisitLast",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_VisitLast);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_VisitNext",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_VisitNext);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_VisitPrev",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_VisitPrev);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_EndVisit",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_EndVisit);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_Rename",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_Rename);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_Reorder",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_Reorder);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_MoveForm",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_MoveFrom);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_CreateAppNode",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_CreateAppNode);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_CreateFolder",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_CreateFolder);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_DeleteFolder",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_DeleteFolder);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "NodeFSFolder", "TNodeFSFolder_AddChildList",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TNodeFSFolder_AddChildList);
	SLIM_ASSERT(ret);
	
}

#endif /* FS_TEST */
