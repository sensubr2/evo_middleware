/*
 * nodefsfolder.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libamsfs/nodefsfolder_p.h>
#include <slim/widget/widgetmanager/libamsfs/nodefs.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

static slim_int
NodeFSFolder_CheckOrderMap(slim_int in_order_map[], slim_int in_order_map_len);

/**
 * @brief Gets a folder name from self
 *
 * @param[in] self TNodeFSFolder's instance
 *
 * @return  Folder name
 */
AMSFS_API TString
TNodeFSFolder_Name(TNodeFSFolder self)
{
	iTNodeFSFolder *iself;
	TString ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSFolder_Locate(self);
	ret = iself->fFolderName;
	TNodeFSFolder_Unlocate(self);
	
	return ret;
}

/**
 * @brief Gets the number of children of self
 *
 * @param[in] self TNodeFSFolder's instance
 *
 * @return  Number of children
 */
AMSFS_API slim_int
TNodeFSFolder_ChildrenCount(TNodeFSFolder self)
{
	iTNodeFSFolder *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	iself = TNodeFSFolder_Lock(self);
	ret = TOpaqueList_Length(&iself->fChildList);
	TNodeFSFolder_Unlock(self);
	
	return ret;
}

/**
 * @brief Start enumeration of a child node of TNodeFSFolder
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[out] out_visit A pointer to TNodeFSFolderVisit type becoming a cookie
 *
 * @return  True : Success , False : Failure or out_visit is slim_nil
 */
AMSFS_API slim_bool
TNodeFSFolder_BeginVisit(TNodeFSFolder self, TNodeFSFolderVisit *out_visit)
{
	iTNodeFSFolder *iself;
	slim_bool ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	if (out_visit == slim_nil) {
		return slim_false;
	}
	
	iself = TNodeFSFolder_Lock(self);
	ret = TOpaqueList_BeginVisit(&iself->fChildList, slim_pix_nil, out_visit);
	TNodeFSFolder_Unlock(self);
	
	return ret;
}

/**
 * @brief Gets the first child node from TNodeFSFolder
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[inout] inout_visit A pointer to TNodeFSFolderVisit type becoming a cookie
 *
 * @return  TNodeFSNode instance
 */
AMSFS_API TNodeFSNode
TNodeFSFolder_VisitFirst(TNodeFSFolder self, TNodeFSFolderVisit *inout_visit)
{
	iTNodeFSFolder *iself;
	TNodeFSNode *ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	if (inout_visit == slim_nil) {
		return NODEFS_NODE_NIL;
	}
	
	iself = TNodeFSFolder_Lock(self);
	ret = (TNodeFSNode *)TOpaqueList_VisitFirst(&iself->fChildList, inout_visit);
	TNodeFSFolder_Unlock(self);
	
	if (ret == slim_nil) {
		return NODEFS_NODE_NIL;
	} else {
		return *ret;
	}
}

/**
 * @brief Gets the last child node from TNodeFSFolder
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[inout] inout_visit A pointer to TNodeFSFolderVisit type becoming a cookie
 *
 * @return  TNodeFSNode instance
 */
AMSFS_API TNodeFSNode
TNodeFSFolder_VisitLast(TNodeFSFolder self, TNodeFSFolderVisit *inout_visit)
{
	iTNodeFSFolder *iself;
	TNodeFSNode *ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	if (inout_visit == slim_nil) {
		return NODEFS_NODE_NIL;
	}
	
	iself = TNodeFSFolder_Lock(self);
	ret = (TNodeFSNode *)TOpaqueList_VisitLast(&iself->fChildList, inout_visit);
	TNodeFSFolder_Unlock(self);
	
	if (ret == slim_nil) {
		return NODEFS_NODE_NIL;
	} else {
		return *ret;
	}
}

/**
 * @brief Gets the next child node from TNodeFSFolder
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[inout] inout_visit A pointer to TNodeFSFolderVisit type becoming a cookie
 *
 * @return  TNodeFSNode instance
 */
AMSFS_API TNodeFSNode
TNodeFSFolder_VisitNext(TNodeFSFolder self, TNodeFSFolderVisit *inout_visit)
{
	iTNodeFSFolder *iself;
	TNodeFSNode *ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	if (inout_visit == slim_nil) {
		return NODEFS_NODE_NIL;
	}
	
	iself = TNodeFSFolder_Lock(self);
	ret = (TNodeFSNode *)TOpaqueList_VisitNext(&iself->fChildList, inout_visit);
	TNodeFSFolder_Unlock(self);
	
	if (ret == slim_nil) {
		return NODEFS_NODE_NIL;
	} else {
		return *ret;
	}
}

/**
 * @brief Gets the previous child node from TNodeFSFolder
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[inout] inout_visit A pointer to TNodeFSFolderVisit type becoming a cookie
 *
 * @return  TNodeFSNode instance
 */
AMSFS_API TNodeFSNode
TNodeFSFolder_VisitPrev(TNodeFSFolder self, TNodeFSFolderVisit *inout_visit)
{
	iTNodeFSFolder *iself;
	TNodeFSNode *ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	if (inout_visit == slim_nil) {
		return NODEFS_NODE_NIL;
	}
	
	iself = TNodeFSFolder_Lock(self);
	ret = (TNodeFSNode *)TOpaqueList_VisitPrev(&iself->fChildList, inout_visit);
	TNodeFSFolder_Unlock(self);
	
	if (ret == slim_nil) {
		return NODEFS_NODE_NIL;
	} else {
		return *ret;
	}
}

/**
 * @brief End enumeration of a child node of TNodeFSFolder
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[in] in_visit A pointer to TNodeFSFolderVisit type becoming a cookie
 *
 * @return  None
 */
AMSFS_API void
TNodeFSFolder_EndVisit(TNodeFSFolder self, TNodeFSFolderVisit *in_visit)
{
	iTNodeFSFolder *iself;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	if (in_visit == slim_nil) {
		return;
	}
	
	iself = TNodeFSFolder_Lock(self);
	TOpaqueList_EndVisit(&iself->fChildList, in_visit);
	TNodeFSFolder_Unlock(self);
	
	return;
}

/**
 * @brief Creates application node
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[in] in_type Node type
 * @param[in] in_base_pos Insertion point of a new node
 * @param[out] out_node A pointer to a domain storing a handle of a made node
 *
 * @return  Return value of TNodeFS_CreateAppNode
 */
AMSFS_API slim_int
TNodeFSFolder_CreateAppNode(
	TNodeFSFolder self,
	slim_int      in_type,
	TNodeFSNode   in_base_pos,
	TNodeFSNode   *out_node
)
{
	iTNodeFSFolder *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	iself = TNodeFSFolder_Lock(self);
	ret = TNodeFS_CreateAppNode(iself->fBase.fFileSystem, self, in_type, in_base_pos, out_node);
	TNodeFSFolder_Unlock(self);
	
	return ret;
}

/**
 * @brief Creates folder
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[in] in_name A pointer to a name of a folder to make
 * @param[in] in_name_len Length of a name of a folder to make
 * @param[in] in_type Node type
 * @param[in] in_base_pos Insertion point of a new node
 * @param[out] out_node A pointer to a domain storing a handle of a made node
 *
 * @return  Return value of TNodeFS_CreateFolder
 */
AMSFS_API slim_int
TNodeFSFolder_CreateFolder(
	TNodeFSFolder self,
	slim_char     *in_name,
	slim_int      in_name_len,
	slim_int      in_type,
	TNodeFSNode   in_base_pos,
	TNodeFSFolder *out_node
)
{
	iTNodeFSFolder *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	iself = TNodeFSFolder_Lock(self);
	ret =
		TNodeFS_CreateFolder(iself->fBase.fFileSystem, self, in_name, in_name_len, in_type,
			in_base_pos, out_node);
	TNodeFSFolder_Unlock(self);
	
	return ret;
}

/**
 * @brief Changes of a folder name
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[in] in_name Pointer to a name of a folder
 * @param[in] in_name_len Length of a name of a folder
 *
 * @return  SLIM_E_OK : Success
 * @return  SLIM_E_INVAL : in_name_len is beyond TNodeFSConfig.fMaxFolderNameLen.
 *                         Or in_name_len is a negative value
 * @return  SLIM_E_NOMEM : Shortage of memory
 * @return  SLIM_E_ILLEGAL_STATE : Do not start transaction
 */
AMSFS_API slim_int
TNodeFSFolder_Rename(TNodeFSFolder self, slim_char *in_name, slim_int in_name_len)
{
	iTNodeFSFolder *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	iself = TNodeFSFolder_Lock(self);
	if (TNodeFS_IsEditing(iself->fBase.fFileSystem) == slim_false) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	if (in_name_len > TNodeFS_MaxFolderNameLen(iself->fBase.fFileSystem) ||
	    in_name_len < 0) {
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	iself->fFolderName = TString_SetSS(iself->fFolderName, in_name, in_name_len);
	if (iself->fFolderName == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	ret = SLIM_E_OK;
exit_0:
	TNodeFSFolder_Unlock(self);
	return ret;
}

/**
 * @brief Deletes of a folder
 *
 * @param[in] self TNodeFSFolder's instance
 *
 * @return  Return value of TNodeFS_DeleteFolder
 */
AMSFS_API slim_int
TNodeFSFolder_DeleteFolder(TNodeFSFolder self)
{
	iTNodeFSFolder *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	iself = TNodeFSFolder_Lock(self);
	
	ret = TNodeFS_DeleteFolder(iself->fBase.fFileSystem, self);
	TNodeFSFolder_Unlock(self);
	return ret;
}

/**
 * @brief Line up and exchanges a node
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[in] in_order_map An arrangement to appoint order to sort
 * @param[in] in_order_map_len The number of the elements of in_order_map
 *
 * @return  SLIM_E_OK : Success
 * @return  SLIM_E_INVAL : in_order_map_len is not equal
 *                         with the number of the child node that self has
 * @return  SLIM_E_NOMEM : Shortage of memory
 * @return  SLIM_E_ILLEGAL_STATE : Do not start transaction
 */
AMSFS_API slim_int
TNodeFSFolder_Reorder(TNodeFSFolder self, slim_int in_order_map[], slim_int in_order_map_len)
{
	iTNodeFSFolder *iself;
	TNodeFSNode item;
	slim_int ret;
	slim_int i;
	slim_pix pix;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	
	if (in_order_map == slim_nil) {
		return SLIM_E_INVAL;
	}
	
	iself = TNodeFSFolder_Lock(self);
	
	if (TNodeFS_IsEditing(iself->fBase.fFileSystem) == slim_false) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	if (in_order_map_len == 0 || in_order_map_len != TOpaqueList_Length(&iself->fChildList)) {
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	ret = NodeFSFolder_CheckOrderMap(in_order_map, in_order_map_len);
	if ( ret != SLIM_E_OK) {
		goto exit_0;
	}
	for (i = 0; i < in_order_map_len; i++) {
		pix = TOpaqueList_Nth(&iself->fChildList, in_order_map[i]);
		SLIM_ASSERT(pix != slim_pix_nil);
		item = (TNodeFSNode)TOpaqueList_GetItem(&iself->fChildList, pix);
		if (TOpaqueList_Append(&iself->fChildList, (slim_opaque)item) == slim_pix_nil) {
			ret = SLIM_E_NOMEM;
			goto exit_1;
		}
	}
	for (i = 0; i < in_order_map_len; i++) {
		pix = TOpaqueList_Nth(&iself->fChildList, 0);
		SLIM_ASSERT(pix != slim_pix_nil);
		TOpaqueList_Remove(&iself->fChildList, pix);
	}
	ret = SLIM_E_OK;
	goto exit_0;
exit_1:
	for (;i > 0 ; i--) {
		pix = TOpaqueList_Nth(&iself->fChildList, i + in_order_map_len - 1);
		SLIM_ASSERT(pix != slim_pix_nil);
		TOpaqueList_Remove(&iself->fChildList, pix);
	}
exit_0:
	TNodeFSFolder_Unlock(self);
	return ret;
}

static slim_int
NodeFSFolder_CheckOrderMap(slim_int in_order_map[], slim_int in_order_map_len)
{
	slim_byte *bit_tbl;
	slim_int bit_tbl_size;
	slim_int i;
	slim_int byte_offset;
	slim_int bit_offset;
	slim_int bit_num;
	slim_int ret;
	
	bit_tbl_size = ((in_order_map_len - 1) >> 3) + 1;
	bit_tbl = fs_memory_alloc(bit_tbl_size);
	if (bit_tbl == slim_nil) {
		return SLIM_E_NOMEM;
	}
	slim_memset(bit_tbl, 0x00, bit_tbl_size);
	
	bit_num = bit_tbl_size << 3;
	for (i = 0; i < bit_num; i++) {
		if (i < in_order_map_len) {
			if (in_order_map[i] >= in_order_map_len ||
			    in_order_map[i] < 0) {
				ret = SLIM_E_INVAL;
				goto exit_0;
			}
			byte_offset = in_order_map[i] >> 3;
			bit_offset = in_order_map[i] & 0x07;
		} else {
			byte_offset = i >> 3;
			bit_offset  = i & 0x07;
		}
		bit_tbl[byte_offset] |= 0x01 << bit_offset;
	}
	for (i = 0; i < bit_tbl_size; i++) {
		if (bit_tbl[i] != 0xFF) {
			ret = SLIM_E_INVAL;
			goto exit_0;
		}
	}
	ret = SLIM_E_OK;
exit_0:
	fs_memory_free(bit_tbl);
	return ret;
}

/**
 * @brief Moves of a node
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[in] in_node Moved node
 * @param[in] in_base_pos An insertion point of moved node
 *
 * @return  SLIM_E_OK : Success
 * @return  SLIM_E_INVAL : in_order_map_len is not equal with the number of the child node that self has
 * @return  SLIM_E_NOMEM : Shortage of memory
 * @return  SLIM_E_ILLEGAL_STATE : Has not started transaction
 */
AMSFS_API slim_int
TNodeFSFolder_Move(TNodeFSFolder self, TNodeFSNode in_node, TNodeFSNode in_base_pos)
{
	iTNodeFSFolder *iself;
	iTNodeFSFolder *iparent;
	TNodeFSFolder parent;
	TNodeFSNode item;
	iTNodeFSNode *inode;
	slim_int ret;
	slim_pix pix;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	if (in_node == NODEFS_NODE_NIL || in_node == (TNodeFSNode)self) {
		return SLIM_E_INVAL;
	}
	iself = TNodeFSFolder_Lock(self);
	if (TNodeFS_IsEditing(iself->fBase.fFileSystem) == slim_false) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	parent = iself->fBase.fParent;
	while (parent != NODEFS_NODE_NIL) {
		if (parent == (TNodeFSFolder)in_node) {
			ret = SLIM_E_INVAL;
			goto exit_0;
		}
		parent = TNodeFSNode_Parent((TNodeFSNode)parent);
	}
	pix = TOpaqueList_First(&iself->fChildList);
	while (pix != slim_pix_nil) {
		item = (TNodeFSNode)TOpaqueList_GetItem(&iself->fChildList, pix);
		if (item == in_node) {
			ret = SLIM_E_INVAL;
			goto exit_0;
		}
		pix = TOpaqueList_Next(&iself->fChildList, pix);
	}
	ret = TNodeFSFolder_AddChildList(self, in_node, in_base_pos);
	if (ret != SLIM_E_OK) {
		goto exit_0;
	}
	iparent = TNodeFSFolder_Lock(TNodeFSNode_Parent(in_node));
	pix = NodeFS_NodeList_FindPixOfNode(&iparent->fChildList, in_node);
	SLIM_ASSERT(pix != slim_pix_nil);
	TNodeFSFolder_Unlock(TNodeFSNode_Parent(in_node));
	TOpaqueList_Remove(&iparent->fChildList, pix);
	inode = TNodeFSNode_Locate(in_node);
	inode->fParent = self;
	TNodeFSNode_Unlocate(in_node);
	ret = SLIM_E_OK;
exit_0:
	TNodeFSFolder_Unlock(self);
	return ret;
}

/**
 * @brief Add a node to fChildList
 *
 * @param[in] self TNodeFSFolder's instance
 * @param[in] in_node An origin of movement node
 * @param[in] in_base_pos An insertion point of an origin of movement node
 *
 * @return  SLIM_E_OK : Success
 * @return  SLIM_E_INVAL : in_base_pos is not a child node
 * @return  SLIM_E_NOMEM : Lack of memory
 */
AMSFS_PROTECTED slim_int
TNodeFSFolder_AddChildList(TNodeFSFolder self, TNodeFSNode in_node, TNodeFSNode in_base_pos)
{
	iTNodeFSFolder *iself;
	slim_int ret;
	slim_pix pix;
	
	SLIM_ASSERT(self != NODEFS_NODE_NIL);
	if (in_node == NODEFS_NODE_NIL) {
		return SLIM_E_INVAL;
	}
	iself = TNodeFSFolder_Lock(self);
	if (in_base_pos == NODEFS_NODE_NIL) {
		if (TOpaqueList_Append(&iself->fChildList, (slim_opaque)in_node) == slim_pix_nil) {
			ret = SLIM_E_NOMEM;
			goto exit_0;
		}
	} else {
		pix = NodeFS_NodeList_FindPixOfNode(&iself->fChildList, in_base_pos);
		if (pix == slim_pix_nil) {
			ret = SLIM_E_INVAL;
			goto exit_0;
		}
		pix = TOpaqueList_InsertBefore(&iself->fChildList, pix, (slim_opaque)in_node);
		if (pix == slim_pix_nil) {
			ret = SLIM_E_NOMEM;
			goto exit_0;
		}
	}
	ret = SLIM_E_OK;
	
exit_0:
	TNodeFSFolder_Unlock(self);
	return ret;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/nodefsfolder_test.c>
#endif /* FS_TEST */
