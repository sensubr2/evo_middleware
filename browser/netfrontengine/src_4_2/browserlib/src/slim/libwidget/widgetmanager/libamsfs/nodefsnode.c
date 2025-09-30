/*
 * nodefsnode.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libamsfs/fsfile_p.h>
#include <slim/private/widget/widgetmanager/libamsfs/nodefsnode_p.h>
#include <slim/widget/widgetmanager/libamsfs/nodefs.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/**
 * @brief Returns a ID
 *
 * @param[in,out] self TNodeFSNode's instance
 *
 * @return  ID
 */
AMSFS_API slim_int
TNodeFSNode_ID(TNodeFSNode self)
{
	iTNodeFSNode *iself;
	slim_int id;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSNode_Locate(self);
	id = iself->fID;
	TNodeFSNode_Unlocate(self);
	
	return id;
}

/**
 * @brief Returns a whether the specified node is an application
 *
 * @param[in,out] self TNodeFSNode's instance
 *
 * @return  True:  Application
 *          False: Not Application
 */
AMSFS_API slim_bool
TNodeFSNode_IsApp(TNodeFSNode self)
{
	iTNodeFSNode *iself;
	slim_int type;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSNode_Locate(self);
	type = iself->fType;
	TNodeFSNode_Unlocate(self);
	
	if (type == AMSFS_TREE_NODE_TYPE_APP) {
		return slim_true;
	} else {
		return slim_false;
	}
}

/**
 * @brief Returns a whether the specified node is an folder
 *
 * @param[in,out] self TNodeFSNode's instance
 *
 * @return  True:  Folder
 *          False: Not Folder
 */
AMSFS_API slim_bool
TNodeFSNode_IsFolder(TNodeFSNode self)
{
	iTNodeFSNode *iself;
	slim_int type;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSNode_Locate(self);
	type= iself->fType;
	TNodeFSNode_Unlocate(self);
	
	if (type == AMSFS_TREE_NODE_TYPE_FOLDER) {
		return slim_true;
	} else {
		return slim_false;
	}
}

/**
 * @brief Returns a UserType
 *
 * @param[in,out] self TNodeFSNode's instance
 *
 * @return  UserType
 */
AMSFS_API slim_int
TNodeFSNode_UserType(TNodeFSNode self)
{
	iTNodeFSNode *iself;
	slim_int type;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSNode_Locate(self);
	type = iself->fUserType;
	TNodeFSNode_Unlocate(self);
	
	return type;
}

/**
 * @brief Returns a parents folder
 *
 * @param[in,out] self TNodeFSNode's instance
 *
 * @return  The parents folder
 */
AMSFS_API TNodeFSFolder
TNodeFSNode_Parent(TNodeFSNode self)
{
	iTNodeFSNode *iself;
	TNodeFSFolder parent;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSNode_Locate(self);
	parent = iself->fParent;
	TNodeFSNode_Unlocate(self);
	
	return parent;
}

/**
 * @brief Returns a user data
 *
 * @param[in,out] self TNodeFSNode's instance
 *
 * @return  UserData
 */
AMSFS_API slim_opaque
TNodeFSNode_UserData(TNodeFSNode self)
{
	iTNodeFSNode *iself;
	slim_opaque user_data;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSNode_Locate(self);
	user_data = iself->fUserData;
	TNodeFSNode_Unlocate(self);
	
	return user_data;
}

/**
 * @brief Set and returns a user data
 *
 * @param[in,out] self TNodeFSNode's instance
 *
 * @return  The user data set till then
 */
AMSFS_API slim_opaque
TNodeFSNode_SetUserData(TNodeFSNode self, slim_opaque in_userdata)
{
	iTNodeFSNode *iself;
	slim_opaque work;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSNode_Locate(self);
	work = iself->fUserData;
	iself->fUserData = in_userdata;
	TNodeFSNode_Unlocate(self);
	
	return work;
}

/**
 * @brief Delete the node
 *
 * @param[in,out] self TNodeFSNode's instance
 *
 * @return  Return value of function
 */
AMSFS_API slim_int
TNodeFSNode_DeleteNode(TNodeFSNode self)
{
	iTNodeFSNode *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSNode_Lock(self);
	ret = TNodeFS_DeleteNode(iself->fFileSystem , self);
	TNodeFSNode_Unlock(self);
	
	return ret;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/nodefsnode_test.c>
#endif /* FS_TEST */
