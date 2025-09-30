/*
 * nodefs.c
 * Copyright (C) 2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/widget/widgetmanager/libamsfs/fsslimfile.h>
#include <slim/widget/widgetmanager/libamsfs/fsmirroredfile.h>
#include <slim/widget/widgetmanager/libamsfs/fschecksummedfile.h>
#include <slim/widget/widgetmanager/libamsfs/fstransactedfile.h>

#include <slim/private/widget/widgetmanager/libamsfs/fsfile_p.h>
#include <slim/private/widget/widgetmanager/libamsfs/nodefsnode_p.h>
#include <slim/private/widget/widgetmanager/libamsfs/nodefsfolder_p.h>
#include <slim/private/widget/widgetmanager/libamsfs/nodefs_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* reads a file with big endian */
#define NODEFS_READ_INT32(x, n) \
	( (x)[(n) + 3] & 0xFF)        | \
	(((x)[(n) + 2] & 0xFF) <<  8) | \
	(((x)[(n) + 1] & 0xFF) << 16) | \
	(((x)[(n) + 0] & 0xFF) << 24)

/* writes in the file with big endian */
#define NODEFS_WRITE_INT32(x, n, d) \
{ \
	(x)[(n) + 0] = (slim_byte)(((d) >> 24) & 0xFF); \
	(x)[(n) + 1] = (slim_byte)(((d) >> 16) & 0xFF); \
	(x)[(n) + 2] = (slim_byte)(((d) >>  8) & 0xFF); \
	(x)[(n) + 3] = (slim_byte)((d)        & 0xFF); \
}

/* gets folder index of node table */
#define iTNodeFS_AppID2TableIdx(iself, id)    (id)
#define iTNodeFS_FolderID2TableIdx(iself, id) ((iself)->fConfig.fMaxAppCount + SLIM_ABS(id))

#define NODEFS_32BIT_DATA_SIZE         4		/* byte */
#define NODEFS_CREATED_SAVING_BUF_SIZE 1024		/* byte */

/* Function pointer */
typedef void (*FinalizeNodeProc)(TNodeFSNode out_node);
typedef void (*FinalizeFolderProc)(TNodeFSFolder out_folder);

/* Private function */
static slim_int
TNodeFS_Initialize(TNodeFS self, TNodeFSConfig *in_config);

static void
TNodeFS_Finalize(TNodeFS self);

static void
NodeFS_FinalizeFolder(TNodeFSFolder inout_folder);

static void
TNodeFS_FinalizeNodeList(TNodeFS self, TOpaqueList *inout_nodelist);

static slim_int
TNodeFS_LoadStepProgress(TNodeFS self);

static slim_int
TNodeFS_SaveStepProgress(TNodeFS self);

static void
TNodeFS_LoadFinalize(TNodeFS self);

static void
TNodeFS_SaveFinalize(TNodeFS self, slim_int in_state);

static slim_int
TNodeFS_DeserializeTree(TNodeFS self);

static slim_int
TNodeFS_BackupAllNodes(TNodeFS self);

static TNodeFSNode
NodeFS_CloneNode(TNodeFSNode in_node);

static slim_int
NodeFS_CloneFolder(TNodeFSFolder in_org_folder, TNodeFSFolder out_cln_folder);

static void
NodeFS_CopyNode(TNodeFSNode out_node, TNodeFSNode in_node);

static slim_int
NodeFS_SerializeTree(TNodeFSFileData *inout_file_data, TNodeFSFolder in_folder);

static slim_int
NodeFS_NodeTblIndex(TNodeFSNode in_node);

static TNodeFSNode
NodeFS_DelNodeList_Recover(TOpaqueList *inout_del_list, TNodeFSNode in_bak_node);

static slim_bool
NodeFS_SetConfigString(slim_char **out_str, slim_char *in_str);

static slim_int
TNodeFSNodeTbl_Initialize(TNodeFSNodeTbl *self, slim_int in_size);

static void
TNodeFSNodeTbl_Finalize(TNodeFSNodeTbl *self, FinalizeNodeProc in_node_proc,
	FinalizeFolderProc in_folder_proc);

static void
NodeFSNodeTbl_FinalizeNodeProc(TNodeFSNode out_node);

static void
NodeFSNodeTbl_FinalizeFolderProc(TNodeFSFolder out_folder);

static void
TNodeFSFileData_Initialize(TNodeFSFileData *self);

static void
TNodeFSFileData_Finalize(TNodeFSFileData *self);

static slim_int
TNodeFSFileData_CreateFile(TNodeFSFileData *self, TNodeFS in_node_fs, slim_int in_mode,
	TFSTransaction inout_transaction);

static slim_int
TNodeFSFileData_OpenFile(TNodeFSFileData *self);

static slim_int
TNodeFSFileData_CloseFile(TNodeFSFileData *self);

static slim_int
TNodeFSFileData_ReadFile(TNodeFSFileData *self, TNodeFS in_node_fs);

static slim_int
TNodeFSFileData_WriteFile(TNodeFSFileData *self, TNodeFS in_node_fs);

static slim_int
TNodeFSFileData_ReadTreeBuffer(TNodeFSFileData *self, TNodeFS in_node_fs,
	TNodeFSNode *out_entry_node);

static slim_int
TNodeFSFileData_ReadNameBuffer(TNodeFSFileData *self, TNodeFSNode inout_entry_node);

static slim_int
TNodeFSFileData_WriteTreeBuffer(TNodeFSFileData *self, TNodeFSNode in_node);

static slim_int
TNodeFSFileData_WriteNameBuffer(TNodeFSFileData *self, TNodeFSFolder in_folder);

static slim_bool
TNodeFSFileData_IsEndOfBuffer(TNodeFSFileData *self);

static slim_int
TNodeFSFileData_AdjustBufferArea(TNodeFSFileData *self, slim_int use_size);

static void
TNodeFSFileData_SetRealBufferSize(TNodeFSFileData *self);

static slim_int
TNodeFSConfig_Initialize(TNodeFSConfig *self, TNodeFSConfig *in_config);

static void
TNodeFSConfig_Finalize(TNodeFSConfig *self);

static slim_int
TNodeFS_RecordDeletedNode(TNodeFS self, TNodeFSNode inout_node, slim_pix *out_pix);

static slim_bool
TNodeFS_DelNodeListCheck(TNodeFS self, slim_int in_fsnode);

static void
TNodeFS_FinalizeNode(TNodeFS self, TNodeFSNode inout_node);

/**
 * @brief Creates and returns an Instance of NodeFS
 *
 * @param[in] in_config Config data
 *
 * @return Instance of NodeFS
 */
AMSFS_API TNodeFS
NodeFS_New(TNodeFSConfig *in_config)
{
	TNodeFS  self;
	slim_int result;
	
	SLIM_ASSERT(in_config);
	
	if ((in_config->fMaxAppCount <= 0) ||
		(in_config->fMaxFolderCount <= 0) ||
		(in_config->fMaxFolderNameLen < 0) ||
		(in_config->fProgressBlockSize <= 0)) {
		goto escape;
	}
	
	self = (TNodeFS)fs_handle_alloc(sizeof(iTNodeFS));
	if (!self) {
		goto escape;
	}
	
	result = TNodeFS_Initialize(self, in_config);
	if (result != SLIM_E_OK) {
		goto escape_1;
	}
	
	return self;
	
escape_1:
	fs_handle_free((slim_handle)self);
escape:
	return slim_nil;
}

/**
 * @brief Deletes an Instance of NodeFS
 *
 * @param[in] self Instance of NodeFS
 */
AMSFS_API void
TNodeFS_Delete(TNodeFS self)
{
	SLIM_ASSERT(self);
	
	TNodeFS_Finalize(self);
	
	fs_handle_free((slim_handle)self);
}

/**
 * @brief Gets root folder
 *
 * @param[in] self Instance of NodeFS
 *
 * @return Root folder
 */
AMSFS_API TNodeFSFolder
TNodeFS_RootFolder(TNodeFS self)
{
	iTNodeFS      *iself;
	TNodeFSFolder root;
	
	SLIM_ASSERT(self);
	
	iself = TNodeFS_Locate(self);
	root = iself->fRoot;
	TNodeFS_Unlocate(self);
	
	return root;
}

/**
 * @brief Creates root folder
 *
 * @param[in] self Instance of NodeFS
 *
 * @return SLIM_E_OK               If it succeeds in create of the root folder
 *         SLIM_FS_E_ILLEGAL_STATE If the TNodeFS_EditStart() is not called or
 *                                 the root folder is made
 *         SLIM_E_NOMEM            If it is memory shortage
 */
AMSFS_API slim_int
TNodeFS_CreateRootFolder(TNodeFS self)
{
	TNodeFSNode    *node_tbl;
	iTNodeFSFolder *iroot;
	iTNodeFS       *iself;
	slim_int       ret;
	slim_int       tbl_idx;
	
	SLIM_ASSERT(self);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	
	if (!iself->fEditingFlg || iself->fLoadCompleteFlg || iself->fRoot != NODEFS_NODE_NIL) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto escape;
	}
	
	iself->fRoot = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
	if (!iself->fRoot) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	
	iroot = TNodeFSFolder_Lock(iself->fRoot);
	
	if (!TOpaqueList_Initialize(&iroot->fChildList)) {
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	
	iroot->fFolderName = String_NewCS(SLIM_T(""));
	if (!iroot->fFolderName) {
		ret = SLIM_E_NOMEM;
		goto escape_2;
	}
	
	iroot->fBase.fID         = -1;
	iroot->fBase.fType       = AMSFS_TREE_NODE_TYPE_FOLDER;
	iroot->fBase.fUserType   = 0;
	iroot->fBase.fParent     = NODEFS_NODE_NIL;
	iroot->fBase.fFileSystem = self;
	iroot->fBase.fUserData   = slim_nil;
	
	if (TOpaqueList_Append(&iself->fAddNodeList, (slim_opaque)iself->fRoot) == slim_pix_nil) {
		ret = SLIM_E_NOMEM;
		goto escape_3;
	}
	
	tbl_idx = iTNodeFS_FolderID2TableIdx(iself, iroot->fBase.fID);
	node_tbl = fs_handle_locate(iself->fOrgNodeTbl.fTbl);
	node_tbl[tbl_idx] = (TNodeFSNode)iself->fRoot;
	fs_handle_unlocate(iself->fOrgNodeTbl.fTbl);
	
	TNodeFSFolder_Unlock(iself->fRoot);
	
	iself->fFolderCount++;
	
	TNodeFS_Unlock(self);
	
	return SLIM_E_OK;
	
escape_3:
	TString_Delete(iroot->fFolderName);
escape_2:
	TOpaqueList_Finalize(&iroot->fChildList);
escape_1:
	TNodeFSFolder_Unlock(iself->fRoot);
	fs_handle_free((slim_handle)iself->fRoot);
escape:
	iself->fRoot = NODEFS_NODE_NIL;
	TNodeFS_Unlock(self);
	
	return ret;
}

/**
 * @brief Loads tree info and folder name into the memory
 *
 * @param[in] self Instance of NodeFS
 *
 * @return SLIM_E_OK          If loading has succeeded
 *         SLIM_E_WOULDBLOCK  If it is necessary to restart processing
 *         SLIM_E_NOTFOUND    If the file doesn't exist
 *         SLIM_E_NOMEM       If it is memory shortage
 *         Other return codes By the function of TFSFile, TFSStream
 */
AMSFS_API slim_int
TNodeFS_Load(TNodeFS self)
{
	iTNodeFS  *iself;
	slim_int  ret;
	
	SLIM_ASSERT(self);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	
	if (iself->fEditingFlg) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto escape;
	}
	
	/* for reload and created root by manual */
	if (iself->fLoadCompleteFlg || iself->fRoot != NODEFS_NODE_NIL) {
		TNodeFS_LoadFinalize(self);
	}
	
	do {
		ret = TNodeFS_LoadStepProgress(self);
	} while (ret == SLIM_E_OK && !iself->fLoadCompleteFlg);
	
escape:
	TNodeFS_Unlock(self);
	
	return ret;
}

/**
 * @brief Starts the edit mode
 *
 * @param[out] self              Instance of NodeFS
 * @param[in]  inout_transaction Transaction used by file update
 *
 * @return out_buf
 *
 * @note When the node to which the file is update started is operated, this function is called
 */
AMSFS_API slim_int
TNodeFS_EditStart(TNodeFS self, TFSTransaction inout_transaction)
{
	iTNodeFS *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_transaction);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	
	if (iself->fEditingFlg) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto escape;
	}
	
	if (!TOpaqueList_Initialize(&iself->fAddNodeList)) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	
	if (!TOpaqueList_Initialize(&iself->fDelNodeList)) {
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	
	ret =
		TNodeFSFileData_CreateFile(&iself->fTreeFileData, self,
			AMSFS_NODE_SAVE | AMSFS_NODE_TREE, inout_transaction);
	if (ret != SLIM_E_OK) {
		goto escape_2;
	}
	
	ret =
		TNodeFSFileData_CreateFile(&iself->fNameFileData, self,
			AMSFS_NODE_SAVE | AMSFS_NODE_NAME, inout_transaction);
	if (ret != SLIM_E_OK) {
		goto escape_3;
	}
	
	/* back up the all node data */
	ret = TNodeFS_BackupAllNodes(self);
	if (ret != SLIM_E_OK) {
		goto escape_4;
	}
	
	iself->fEditingFlg     = slim_true;
	iself->fProgressState  = AMSFS_NODE_PROGRESS_NEUTRAL;
	iself->fBakAppCount    = iself->fAppCount;
	iself->fBakFolderCount = iself->fFolderCount;
	
	TNodeFS_Unlock(self);
	
	return SLIM_E_OK;
	
escape_4:
	TNodeFSFileData_Finalize(&iself->fNameFileData);
escape_3:
	TNodeFSFileData_Finalize(&iself->fTreeFileData);
escape_2:
	TOpaqueList_Finalize(&iself->fDelNodeList);
escape_1:
	TOpaqueList_Finalize(&iself->fAddNodeList);
escape:
	TNodeFS_Unlock(self);
	
	return ret;
}

/**
 * @brief Writes the edit mode
 *
 * @param[out] self Instance of NodeFS
 *
 * @return out_buf
 *
 * @note When the node to which the file is update ended is operated, this function is called
 */
AMSFS_API slim_int
TNodeFS_EditWrite(TNodeFS self)
{
	iTNodeFS  *iself;
	slim_int  ret;
	
	SLIM_ASSERT(self);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	
	if (!iself->fEditingFlg || iself->fRoot == NODEFS_NODE_NIL) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto escape;
	}
	
	do {
		ret = TNodeFS_SaveStepProgress(self);
	} while (ret == SLIM_E_OK &&
		iself->fProgressState != AMSFS_NODE_PROGRESS_SAVE_COMPLETE);
	
escape:
	TNodeFS_Unlock(self);
	
	return ret;
}

/**
 * @brief Ends the edit mode
 *
 * @param[out] self Instance of NodeFS
 *
 * @note When the node to which the file is update ended is operated, this function is called
 */
AMSFS_API void
TNodeFS_EditEnd(TNodeFS self)
{
	iTNodeFS  *iself;
	
	SLIM_ASSERT(self);
	
	/* node is deleted on the memory */
	iself = TNodeFS_Lock(self);
	TNodeFS_FinalizeNodeList(self, &iself->fDelNodeList);
	TNodeFS_Unlock(self);
	
	TNodeFS_SaveFinalize(self, AMSFS_NODE_EDIT_END);
}

/**
 * @brief Cancels the edit mode
 *
 * @param[out] self Instance of NodeFS
 *
 * @note When the node to which the file is update ended is operated, this function is called
 */
AMSFS_API void
TNodeFS_EditCancel(TNodeFS self)
{
	TNodeFSNode *org_node_tbl;
	TNodeFSNode *bak_node_tbl;
	iTNodeFS    *iself;
	slim_int    i;
	
	SLIM_ASSERT(self);
	
	iself = TNodeFS_Lock(self);
	
	if (!iself->fEditingFlg) {
		goto escape;
	}
	
	SLIM_ASSERT(iself->fOrgNodeTbl.fSize == iself->fBakNodeTbl.fSize);
	bak_node_tbl = fs_handle_lock(iself->fBakNodeTbl.fTbl);
	org_node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
	for (i = 1; i < iself->fBakNodeTbl.fSize; i++) {
		/* node is not created, not deleted, not changed */
		if (bak_node_tbl[i] == NODEFS_NODE_NIL && org_node_tbl[i] == NODEFS_NODE_NIL) {
			continue;
		}
		/* created node */
		else if (bak_node_tbl[i] == NODEFS_NODE_NIL && org_node_tbl[i] != NODEFS_NODE_NIL) {
			org_node_tbl[i] = NODEFS_NODE_NIL;
		}
		/* deleted node */
		else if (bak_node_tbl[i] != NODEFS_NODE_NIL && org_node_tbl[i] == NODEFS_NODE_NIL) {
			org_node_tbl[i] = NodeFS_DelNodeList_Recover(&iself->fDelNodeList, bak_node_tbl[i]);
		}
		/* changed node */
		else {
			NodeFS_CopyNode(org_node_tbl[i], bak_node_tbl[i]);
		}
	}
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
	fs_handle_unlock(iself->fBakNodeTbl.fTbl);
	
	/* the number of nodes is recount */
	iself->fAppCount    = iself->fBakAppCount;
	iself->fFolderCount = iself->fBakFolderCount;
	
	/* new node is deleted */
	TNodeFS_FinalizeNodeList(self, &iself->fAddNodeList);
	
	TNodeFS_SaveFinalize(self, AMSFS_NODE_EDIT_CANCEL);
	
escape:
	TNodeFS_Unlock(self);
}

/**
 * @brief Creates name of the node file
 *
 * @param[out] out_buf      Buffer where file name is written
 * @param[in]  in_id        Node ID
 * @param[in]  in_extension File extension
 *
 * @return out_buf
 */
AMSFS_API slim_char *
NodeFS_ID2Name(slim_char *out_buf, slim_int in_id, const slim_char *in_extension)
{
	slim_int abs_id;
	slim_int ext_len;
	slim_int name_len;
	
	SLIM_ASSERT(out_buf);
	SLIM_ASSERT(in_id != 0);
	SLIM_ASSERT(in_extension);
	
	abs_id = SLIM_ABS(in_id);
	ext_len = slim_strlen((slim_char *)in_extension);
	if (abs_id > 9999 || ext_len > 4) {
		return out_buf;
	}
	
	name_len = slim_format_uintX(out_buf, abs_id, 10, SLIM_C('0'), 4, slim_false);
	slim_strcpy(out_buf + name_len, (slim_char *)in_extension);
	out_buf[name_len + ext_len] = '\0';
	SLIM_ASSERT(name_len + ext_len + 1 <= NODEFS_ID2NAME_BUFSIZE);
	
	return out_buf;
}

static slim_int
TNodeFS_Initialize(TNodeFS self, TNodeFSConfig *in_config)
{
	iTNodeFS *iself;
	slim_int node_tbl_size;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_config);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	
	ret = TNodeFSConfig_Initialize(&iself->fConfig, in_config);
	if (ret != SLIM_E_OK) {
		goto escape;
	}
	
	node_tbl_size = iself->fConfig.fMaxAppCount + iself->fConfig.fMaxFolderCount + 1;
	ret = TNodeFSNodeTbl_Initialize(&iself->fOrgNodeTbl, node_tbl_size);
	if (ret != SLIM_E_OK) {
		goto escape_1;
	}
	
	iself->fBakNodeTbl.fSize = 0;
	iself->fBakNodeTbl.fTbl  = slim_nil;
	
	TNodeFSFileData_Initialize(&iself->fTreeFileData);
	TNodeFSFileData_Initialize(&iself->fNameFileData);
	
	iself->fRoot            = NODEFS_NODE_NIL;
	iself->fAppCount        = 0;
	iself->fBakAppCount     = 0;
	iself->fFolderCount     = 0;
	iself->fBakFolderCount  = 0;
	iself->fProgressState   = AMSFS_NODE_PROGRESS_NEUTRAL;
	iself->fLoadCompleteFlg = slim_false;
	iself->fEditingFlg      = slim_false;
	
	TNodeFS_Unlock(self);
	
	return SLIM_E_OK;
	
escape_1:
	TNodeFSConfig_Finalize(&iself->fConfig);
escape:
	TNodeFS_Unlock(self);
	
	return ret;
}

static void
TNodeFS_Finalize(TNodeFS self)
{
	iTNodeFS *iself;
	
	SLIM_ASSERT(self);
	
	iself = TNodeFS_Lock(self);
	
	/* for saving is discontinued */
	if (iself->fEditingFlg) {
		TNodeFS_EditCancel(self);
	}
	
	(void)TNodeFSFileData_CloseFile(&iself->fTreeFileData);
	(void)TNodeFSFileData_CloseFile(&iself->fNameFileData);
	TNodeFSFileData_Finalize(&iself->fNameFileData);
	TNodeFSFileData_Finalize(&iself->fTreeFileData);
	
	TNodeFSNodeTbl_Finalize(&iself->fOrgNodeTbl,
		NodeFSNodeTbl_FinalizeNodeProc, NodeFSNodeTbl_FinalizeFolderProc);
	fs_handle_free(iself->fOrgNodeTbl.fTbl);
	
	TNodeFSConfig_Finalize(&iself->fConfig);
	
	TNodeFS_Unlock(self);
}

static void
NodeFS_FinalizeFolder(TNodeFSFolder inout_folder)
{
	iTNodeFSFolder *ifolder;
	
	SLIM_ASSERT(inout_folder != NODEFS_NODE_NIL);
	
	ifolder = TNodeFSFolder_Lock(inout_folder);
	TOpaqueList_Finalize(&ifolder->fChildList);
	TString_Delete(ifolder->fFolderName);
	TNodeFSFolder_Unlock(inout_folder);
}

static void
TNodeFS_FinalizeNodeList(TNodeFS self, TOpaqueList *inout_nodelist)
{
	TNodeFSNode list_node;
	slim_pix    pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_nodelist);
	
	pix = TOpaqueList_First(inout_nodelist);
	while (pix != slim_pix_nil) {
		list_node = (TNodeFSNode)TOpaqueList_GetItem(inout_nodelist, pix);
		
		TNodeFS_FinalizeNode(self, list_node);
		
		pix = TOpaqueList_Next(inout_nodelist, pix);
	}
}

static slim_int
TNodeFS_LoadStepProgress(TNodeFS self)
{
	iTNodeFS *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	switch (iself->fProgressState) {
	case AMSFS_NODE_PROGRESS_NEUTRAL:
		/* tree file is created and opened */
		ret =
			TNodeFSFileData_CreateFile(&iself->fTreeFileData, self,
				AMSFS_NODE_LOAD | AMSFS_NODE_TREE, slim_nil);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		ret = TNodeFSFileData_OpenFile(&iself->fTreeFileData);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		iself->fProgressState = AMSFS_NODE_PROGRESS_TREE_LOADING;
		break;
	case AMSFS_NODE_PROGRESS_TREE_LOADING:
		ret = TNodeFSFileData_ReadFile(&iself->fTreeFileData, self);
		if (ret != SLIM_E_OK && ret != SLIM_E_WOULDBLOCK) {
			goto escape;
		}
		if (ret == SLIM_E_OK) {
			(void)TNodeFSFileData_CloseFile(&iself->fTreeFileData);
			
			/* name file is created and opened */
			ret =
				TNodeFSFileData_CreateFile(&iself->fNameFileData, self,
					AMSFS_NODE_LOAD | AMSFS_NODE_NAME, slim_nil);
			if (ret != SLIM_E_OK) {
				goto escape;
			}
			ret = TNodeFSFileData_OpenFile(&iself->fNameFileData);
			if (ret != SLIM_E_OK) {
				goto escape;
			}
			iself->fProgressState = AMSFS_NODE_PROGRESS_NAME_LOADING;
		}
		break;
	case AMSFS_NODE_PROGRESS_NAME_LOADING:
		ret = TNodeFSFileData_ReadFile(&iself->fNameFileData, self);
		if (ret != SLIM_E_OK && ret != SLIM_E_WOULDBLOCK) {
			goto escape;
		}
		if (ret == SLIM_E_OK) {
			(void)TNodeFSFileData_CloseFile(&iself->fNameFileData);
			iself->fProgressState = AMSFS_NODE_PROGRESS_RW_BUFFER;
		}
		break;
	case AMSFS_NODE_PROGRESS_RW_BUFFER:
		/* create node from read buffer and put it into node table */
		ret = TNodeFS_DeserializeTree(self);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		iself->fProgressState = AMSFS_NODE_PROGRESS_LOAD_COMPLETE;
		break;
	case AMSFS_NODE_PROGRESS_LOAD_COMPLETE:
		TNodeFSFileData_Finalize(&iself->fNameFileData);
		TNodeFSFileData_Finalize(&iself->fTreeFileData);
		iself->fLoadCompleteFlg = slim_true;
		break;
	default:
		SLIM_ASSERT(0);
		break;
	}
	TNodeFS_Unlock(self);
	
	SLIM_ASSERT(ret == SLIM_E_OK || ret == SLIM_E_WOULDBLOCK);
	
	return ret;
	
escape:
	(void)TNodeFSFileData_CloseFile(&iself->fNameFileData);
	(void)TNodeFSFileData_CloseFile(&iself->fTreeFileData);
	TNodeFS_LoadFinalize(self);
	TNodeFS_Unlock(self);
	
	return ret;
}

static slim_int
TNodeFS_SaveStepProgress(TNodeFS self)
{
	iTNodeFS *iself;
	slim_int    ret;
	
	SLIM_ASSERT(self);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	switch (iself->fProgressState) {
	case AMSFS_NODE_PROGRESS_NEUTRAL:
		/* tree file open and serialize */
		ret = TNodeFSFileData_OpenFile(&iself->fTreeFileData);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		ret = NodeFS_SerializeTree(&iself->fTreeFileData, iself->fRoot);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		iself->fProgressState = AMSFS_NODE_PROGRESS_TREE_SAVING;
		break;
	case AMSFS_NODE_PROGRESS_TREE_SAVING:
		ret = TNodeFSFileData_WriteFile(&iself->fTreeFileData, self);
		if (ret != SLIM_E_OK && ret != SLIM_E_WOULDBLOCK) {
			goto escape;
		}
		if (ret == SLIM_E_WOULDBLOCK) {
			break;
		}
		ret = TNodeFSFileData_CloseFile(&iself->fTreeFileData);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		/* name file open and serialize */
		ret = TNodeFSFileData_OpenFile(&iself->fNameFileData);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		ret = NodeFS_SerializeTree(&iself->fNameFileData, iself->fRoot);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		iself->fProgressState = AMSFS_NODE_PROGRESS_NAME_SAVING;
		break;
	case AMSFS_NODE_PROGRESS_NAME_SAVING:
		ret = TNodeFSFileData_WriteFile(&iself->fNameFileData, self);
		if (ret != SLIM_E_OK && ret != SLIM_E_WOULDBLOCK) {
			goto escape;
		}
		if (ret == SLIM_E_WOULDBLOCK) {
			break;
		}
		ret = TNodeFSFileData_CloseFile(&iself->fNameFileData);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		iself->fProgressState = AMSFS_NODE_PROGRESS_SAVE_COMPLETE;
		break;
	default:
		SLIM_ASSERT(0);
		break;
	}
	TNodeFS_Unlock(self);
	
	SLIM_ASSERT(ret == SLIM_E_OK || ret == SLIM_E_WOULDBLOCK);
	
	return ret;
	
escape:
	(void)TNodeFSFileData_CloseFile(&iself->fTreeFileData);
	(void)TNodeFSFileData_CloseFile(&iself->fNameFileData);
	
	TNodeFS_Unlock(self);
	
	return ret;
}

static void
TNodeFS_LoadFinalize(TNodeFS self)
{
	iTNodeFS *iself;
	
	SLIM_ASSERT(self);
	
	iself = TNodeFS_Lock(self);
	iself->fRoot            = NODEFS_NODE_NIL;
	iself->fAppCount        = 0;
	iself->fFolderCount     = 0;
	iself->fLoadCompleteFlg = slim_false;
	iself->fProgressState   = AMSFS_NODE_PROGRESS_NEUTRAL;
	TNodeFSNodeTbl_Finalize(&iself->fOrgNodeTbl,
		NodeFSNodeTbl_FinalizeNodeProc, NodeFSNodeTbl_FinalizeFolderProc);
	TNodeFSFileData_Finalize(&iself->fNameFileData);
	TNodeFSFileData_Finalize(&iself->fTreeFileData);
	TNodeFS_Unlock(self);
}

static void
TNodeFS_SaveFinalize(TNodeFS self, slim_int in_state)
{
	iTNodeFS            *iself;
	FinalizeFolderProc folder_proc;
	
	SLIM_ASSERT(self);
	
	iself = TNodeFS_Lock(self);
	
	if (in_state == AMSFS_NODE_EDIT_CANCEL) {
		/* because the folder data of original and backup is the same */
		folder_proc = slim_nil;
	}
	else {
		SLIM_ASSERT(in_state == AMSFS_NODE_EDIT_END);
		folder_proc = NodeFSNodeTbl_FinalizeFolderProc;
	}
	
	TNodeFSFileData_Finalize(&iself->fNameFileData);
	TNodeFSFileData_Finalize(&iself->fTreeFileData);
	
	/* user-data is not deleted because it is the same as the original */
	TNodeFSNodeTbl_Finalize(&iself->fBakNodeTbl, slim_nil, folder_proc);
	fs_handle_free(iself->fBakNodeTbl.fTbl);
	
	TOpaqueList_Finalize(&iself->fDelNodeList);
	TOpaqueList_Finalize(&iself->fAddNodeList);
	
	iself->fEditingFlg    = slim_false;
	iself->fProgressState = AMSFS_NODE_PROGRESS_NEUTRAL;
	
	TNodeFS_Unlock(self);
}

static slim_int
TNodeFS_DeserializeTree(TNodeFS self)
{
	TNodeFSNode     *node_tbl;
	TNodeFSNode     entry_node;
	iTNodeFS        *iself;
	slim_int        tbl_idx;
	slim_int        ret;
	
	SLIM_ASSERT(self);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	do {
		ret = TNodeFSFileData_ReadTreeBuffer(&iself->fTreeFileData, self, &entry_node);
		if (ret != SLIM_E_OK) {
			goto escape;
		}
		
		if (TNodeFSNode_IsFolder(entry_node)) {
			ret = TNodeFSFileData_ReadNameBuffer(&iself->fNameFileData, entry_node);
			if (ret != SLIM_E_OK) {
				goto escape_1;
			}
			iself->fFolderCount++;
		}
		else {
			SLIM_ASSERT(TNodeFSNode_IsApp(entry_node));
			iself->fAppCount++;
		}
		
		tbl_idx = NodeFS_NodeTblIndex(entry_node);
		node_tbl = fs_handle_locate(iself->fOrgNodeTbl.fTbl);
		node_tbl[tbl_idx] = entry_node;
		fs_handle_unlocate(iself->fOrgNodeTbl.fTbl);
	} while (!TNodeFSFileData_IsEndOfBuffer(&iself->fTreeFileData));
	SLIM_ASSERT(TNodeFSFileData_IsEndOfBuffer(&iself->fNameFileData));
	TNodeFS_Unlock(self);
	
	return SLIM_E_OK;
	
escape_1:
	fs_handle_free((slim_handle)entry_node);
escape:
	TNodeFS_Unlock(self);
	
	return ret;
}

static slim_int
TNodeFS_BackupAllNodes(TNodeFS self)
{
	TNodeFSNode    *org_node_tbl;
	TNodeFSNode    *bak_node_tbl;
	TNodeFSNode    bak_node;
	iTNodeFS       *iself;
	slim_int       i;
	slim_int       ret;
	
	SLIM_ASSERT(self);
	
	ret = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	
	ret = TNodeFSNodeTbl_Initialize(&iself->fBakNodeTbl, iself->fOrgNodeTbl.fSize);
	if (ret != SLIM_E_OK) {
		goto escape;
	}
	
	org_node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
	bak_node_tbl = fs_handle_lock(iself->fBakNodeTbl.fTbl);
	for (i = 1; i < iself->fOrgNodeTbl.fSize; i++) {
		if (org_node_tbl[i] == NODEFS_NODE_NIL) {
			continue;
		}
		
		bak_node = NodeFS_CloneNode(org_node_tbl[i]);
		if (bak_node == NODEFS_NODE_NIL) {
			ret = SLIM_E_NOMEM;
			goto escape_1;
		}
		bak_node_tbl[i] = bak_node;
	}
	fs_handle_unlock(iself->fBakNodeTbl.fTbl);
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
	
	TNodeFS_Unlock(self);
	
	return SLIM_E_OK;
	
escape_1:
	fs_handle_unlock(iself->fBakNodeTbl.fTbl);
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
	TNodeFSNodeTbl_Finalize(&iself->fBakNodeTbl, slim_nil, NodeFSNodeTbl_FinalizeFolderProc);
	fs_handle_free(iself->fBakNodeTbl.fTbl);
escape:
	TNodeFS_Unlock(self);
	
	return ret;
}

static TNodeFSNode
NodeFS_CloneNode(TNodeFSNode in_node)
{
	TNodeFSNode  cln_node;
	iTNodeFSNode *iorg_node;
	iTNodeFSNode *icln_node;
	slim_int     result;
	
	SLIM_ASSERT(in_node != NODEFS_NODE_NIL);
	
	if (TNodeFSNode_IsFolder(in_node)) {
		cln_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSFolder));
	}
	else {
		SLIM_ASSERT(TNodeFSNode_IsApp(in_node));
		cln_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	}
	if (!cln_node) {
		goto escape;
	}
	
	iorg_node = TNodeFSNode_Lock(in_node);
	icln_node = TNodeFSNode_Lock(cln_node);
	*icln_node = *iorg_node;
	TNodeFSNode_Unlock(cln_node);
	TNodeFSNode_Unlock(in_node);
	
	if (TNodeFSNode_IsFolder(in_node)) {
		result = NodeFS_CloneFolder((TNodeFSFolder)in_node, (TNodeFSFolder)cln_node);
		if (result != SLIM_E_OK) {
			goto escape_1;
		}
	}
	
	return cln_node;
	
escape_1:
	fs_handle_free((slim_handle)cln_node);
escape:
	return NODEFS_NODE_NIL;
}

static slim_int
NodeFS_CloneFolder(TNodeFSFolder in_org_folder, TNodeFSFolder out_cln_folder)
{
	TNodeFSNode    list_node;
	iTNodeFSFolder *iorg_folder;
	iTNodeFSFolder *icln_folder;
	slim_pix       pix;
	slim_int       ret;
	
	SLIM_ASSERT(in_org_folder != NODEFS_NODE_NIL);
	SLIM_ASSERT(out_cln_folder != NODEFS_NODE_NIL);
	
	ret = SLIM_E_OK;
	
	iorg_folder = TNodeFSFolder_Lock(in_org_folder);
	icln_folder = TNodeFSFolder_Lock(out_cln_folder);
	
	if (!TOpaqueList_Initialize(&icln_folder->fChildList)) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	
	pix = TOpaqueList_First(&iorg_folder->fChildList);
	while (pix != slim_pix_nil) {
		list_node = (TNodeFSNode)TOpaqueList_GetItem(&iorg_folder->fChildList, pix);
		if (TOpaqueList_Append(&icln_folder->fChildList, (slim_opaque)list_node) == slim_pix_nil) {
			ret = SLIM_E_NOMEM;
			goto escape_1;
		}
		pix = TOpaqueList_Next(&iorg_folder->fChildList, pix);
	}
	
	icln_folder->fFolderName = String_NewTS(iorg_folder->fFolderName);
	if (!icln_folder->fFolderName) {
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	
	TNodeFSFolder_Unlock(out_cln_folder);
	TNodeFSFolder_Unlock(in_org_folder);
	
	return SLIM_E_OK;
	
escape_1:
	TOpaqueList_Finalize(&icln_folder->fChildList);
escape:
	TNodeFSFolder_Unlock(out_cln_folder);
	TNodeFSFolder_Unlock(in_org_folder);
	
	return ret;
}

static void
NodeFS_CopyNode(TNodeFSNode out_node, TNodeFSNode in_node)
{
	iTNodeFSNode   *icopy_node;
	iTNodeFSNode   *inode;
	iTNodeFSFolder *icopy_folder;
	iTNodeFSFolder *ifolder;
	iTNodeFS       *ifilesystem;
	
	SLIM_ASSERT(out_node != NODEFS_NODE_NIL);
	SLIM_ASSERT(in_node != NODEFS_NODE_NIL);
	
	icopy_node = TNodeFSNode_Lock(out_node);
	inode      = TNodeFSNode_Lock(in_node);
	
	ifilesystem = TNodeFS_Lock(inode->fFileSystem);
	if ((ifilesystem->fConfig.fNodeFinalizeProc != slim_nil) &&
		(icopy_node->fUserData != inode->fUserData)){
		ifilesystem->fConfig.fNodeFinalizeProc(ifilesystem->fConfig.fNodeFinalizeProcContext, out_node);
	}
	TNodeFS_Unlock(inode->fFileSystem);
	
	*icopy_node = *inode;
	if (icopy_node->fType == AMSFS_TREE_NODE_TYPE_FOLDER) {
		NodeFS_FinalizeFolder((TNodeFSFolder)out_node);
		
		icopy_folder = (iTNodeFSFolder *)icopy_node;
		ifolder      = (iTNodeFSFolder *)inode;
		
		slim_memcpy(&icopy_folder->fChildList, &ifolder->fChildList, sizeof(TOpaqueList));
		icopy_folder->fFolderName = ifolder->fFolderName;
	}
	
	TNodeFSNode_Unlock(in_node);
	TNodeFSNode_Unlock(out_node);
}

static slim_int
NodeFS_SerializeTree(TNodeFSFileData *inout_file_data, TNodeFSFolder in_folder)
{
	TOpaqueList    folder_queue;
	TListVisit     visit;
	TNodeFSNode    visit_node;
	TNodeFSFolder  folder;
	slim_pix       pix;
	slim_int       ret;
	
	SLIM_ASSERT(inout_file_data);
	SLIM_ASSERT(in_folder != NODEFS_NODE_NIL);
	
	ret = SLIM_E_OK;
	
	if (inout_file_data->fType & AMSFS_NODE_TREE) {
		ret = TNodeFSFileData_WriteTreeBuffer(inout_file_data, (TNodeFSNode)in_folder);
	}
	else {
		SLIM_ASSERT(inout_file_data->fType & AMSFS_NODE_NAME);
		ret = TNodeFSFileData_WriteNameBuffer(inout_file_data, in_folder);
	}
	if (ret != SLIM_E_OK) {
		goto escape;
	}
	
	if (!TOpaqueList_Initialize(&folder_queue)) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	if (TOpaqueList_Append(&folder_queue, (slim_opaque)in_folder) == slim_pix_nil) {
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	
	/* Refer to the folder list */
	pix = TOpaqueList_First(&folder_queue);
	while(pix != slim_pix_nil) {
		folder = (TNodeFSFolder)TOpaqueList_GetItem(&folder_queue, pix);
		if (TNodeFSFolder_ChildrenCount(folder) > 0) {
			if (!TNodeFSFolder_BeginVisit(folder, &visit)) {
				ret = SLIM_E_NOMEM;
				goto escape_1;
			}
			visit_node = TNodeFSFolder_VisitFirst(folder, &visit);
			while (visit_node) {
				if (inout_file_data->fType & AMSFS_NODE_TREE) {
					ret = TNodeFSFileData_WriteTreeBuffer(inout_file_data, visit_node);
					if (ret != SLIM_E_OK) {
						break;
					}
				}
				if (TNodeFSNode_IsFolder(visit_node)) {
					if (inout_file_data->fType & AMSFS_NODE_NAME) {
						ret =
							TNodeFSFileData_WriteNameBuffer(inout_file_data,
								(TNodeFSFolder)visit_node);
						if (ret != SLIM_E_OK) {
							break;
						}
					}
					if (TOpaqueList_Append(&folder_queue, (slim_opaque)visit_node) ==
						slim_pix_nil) {
						ret = SLIM_E_NOMEM;
						break;
					}
				}
				visit_node = TNodeFSFolder_VisitNext(folder, &visit);
			}
			TNodeFSFolder_EndVisit(folder, &visit);
			
			if (ret != SLIM_E_OK) {
				goto escape_1;
			}
		}
		pix = TOpaqueList_Next(&folder_queue, pix);
	}
	
	/* resize buffer */
	if (ret == SLIM_E_OK) {
		TNodeFSFileData_SetRealBufferSize(inout_file_data);
	}
	
escape_1:
	TOpaqueList_Finalize(&folder_queue);
escape:
	return ret;
}

static slim_int
NodeFS_NodeTblIndex(TNodeFSNode in_node)
{
	iTNodeFSNode *inode;
	iTNodeFS     *inode_fs;
	slim_int     tbl_idx;
	
	SLIM_ASSERT(in_node != NODEFS_NODE_NIL);
	
	inode = TNodeFSNode_Lock(in_node);
	
	tbl_idx = inode->fID;
	if (tbl_idx < 0) {
		/* for folder node */
		tbl_idx = SLIM_ABS(tbl_idx);
		
		inode_fs = TNodeFS_Locate(inode->fFileSystem);
		tbl_idx += inode_fs->fConfig.fMaxAppCount;
		TNodeFS_Unlocate(inode->fFileSystem);
	}
	
	TNodeFSNode_Unlock(in_node);
	
	return tbl_idx;
}

static TNodeFSNode
NodeFS_DelNodeList_Recover(TOpaqueList *inout_del_list, TNodeFSNode in_bak_node)
{
	TNodeFSNode  del_list_node;
	TNodeFSNode  org_node;
	slim_pix     pix;
	slim_int     bak_node_id;
	
	SLIM_ASSERT(inout_del_list);
	SLIM_ASSERT(in_bak_node != NODEFS_NODE_NIL);
	
	org_node = NODEFS_NODE_NIL;
	
	bak_node_id = TNodeFSNode_ID(in_bak_node);
	
	pix = TOpaqueList_First(inout_del_list);
	while (pix != slim_pix_nil) {
		del_list_node = (TNodeFSNode)TOpaqueList_GetItem(inout_del_list, pix);
		
		if (bak_node_id == TNodeFSNode_ID(del_list_node)) {
			org_node = del_list_node;
			break;
		}
		pix = TOpaqueList_Next(inout_del_list, pix);
	}
	SLIM_ASSERT(pix != slim_pix_nil && org_node != NODEFS_NODE_NIL);
	TOpaqueList_Remove(inout_del_list, pix);
	
	NodeFS_CopyNode(org_node, in_bak_node);
	
	return org_node;
}

static slim_bool
NodeFS_SetConfigString(slim_char **out_str, slim_char *in_str)
{
	slim_int  length;
	slim_bool no_char;
	slim_bool ret;
	
	SLIM_ASSERT(out_str);
	
	ret     = slim_true;
	no_char = slim_false;
	
	if (!in_str || (length = slim_strlen(in_str)) == 0) {
		length  = 0;
		no_char = slim_true;
	}
	
	*out_str = fs_memory_alloc(length + 1);
	if (!(*out_str)) {
		ret = slim_false;
		goto escape;
	}
	
	if (no_char) {
		*(*out_str) = '\0';
	}
	else {
		slim_memcpy(*out_str, in_str, length);
		*(*out_str + length) = '\0';
	}
	
escape:
	return ret;
}

static slim_int
TNodeFSNodeTbl_Initialize(TNodeFSNodeTbl *self, slim_int in_size)
{
	TNodeFSNode *node_tbl;
	slim_int    i;
	slim_int    ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_size > 0);
	
	ret = SLIM_E_OK;
	
	self->fSize = in_size;
	
	self->fTbl = fs_handle_alloc(sizeof(TNodeFSNode) * self->fSize);
	if (!self->fTbl) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	
	node_tbl = fs_handle_lock(self->fTbl);
	for (i = 0; i < self->fSize; i++) {
		node_tbl[i] = NODEFS_NODE_NIL;
	}
	fs_handle_unlock(self->fTbl);
	
escape:
	return ret;
}

static void
TNodeFSNodeTbl_Finalize(
	TNodeFSNodeTbl      *self,
	FinalizeNodeProc   in_node_proc,
	FinalizeFolderProc in_folder_proc
)
{
	TNodeFSNode  *node_tbl;
	TNodeFSNode  node;
	slim_int     node_tbl_size;
	slim_int     i;
	
	SLIM_ASSERT(self);
	
	node_tbl_size = self->fSize;
	
	node_tbl = fs_handle_lock(self->fTbl);
	for (i = 1; i < node_tbl_size; i++) {
		if (node_tbl[i] == NODEFS_NODE_NIL) {
			continue;
		}
		node = node_tbl[i];
		
		if (in_node_proc) {
			SLIM_ASSERT(in_node_proc == NodeFSNodeTbl_FinalizeNodeProc);
			in_node_proc(node);
		}
		if (in_folder_proc && TNodeFSNode_IsFolder(node)) {
			SLIM_ASSERT(in_folder_proc == NodeFSNodeTbl_FinalizeFolderProc);
			in_folder_proc((TNodeFSFolder)node);
		}
		
		fs_handle_free((slim_handle)node);
		node_tbl[i] = NODEFS_NODE_NIL;
	}
	fs_handle_unlock(self->fTbl);
}

static void
NodeFSNodeTbl_FinalizeNodeProc(TNodeFSNode out_node)
{
	iTNodeFSNode *inode;
	iTNodeFS     *inode_fs;
	slim_opaque  context;
	
	SLIM_ASSERT(out_node != NODEFS_NODE_NIL);
	
	inode = TNodeFSNode_Lock(out_node);
	inode_fs = TNodeFS_Locate(inode->fFileSystem);
	context = inode_fs->fConfig.fNodeFinalizeProcContext;
	TNodeFS_Unlocate(inode->fFileSystem);
	TNodeFSNode_Unlock(out_node);
	
	if (inode_fs->fConfig.fNodeFinalizeProc) {
		inode_fs->fConfig.fNodeFinalizeProc(context, out_node);
	}
}

static void
NodeFSNodeTbl_FinalizeFolderProc(TNodeFSFolder out_folder)
{
	SLIM_ASSERT(out_folder != NODEFS_NODE_NIL);
	
	NodeFS_FinalizeFolder(out_folder);
}

static void
TNodeFSFileData_Initialize(TNodeFSFileData *self)
{
	SLIM_ASSERT(self);
	
	slim_memset(self, 0x00, sizeof(TNodeFSFileData));
}

static void
TNodeFSFileData_Finalize(TNodeFSFileData *self)
{
	SLIM_ASSERT(self);
	
	if (self->fStream) {
		TFSStream_Delete(self->fStream);
		self->fStream = slim_nil;
	}
	
	if (self->fFile) {
		TFSFile_Delete(self->fFile);
		self->fFile = slim_nil;
	}
	
	if (self->fBuf) {
		fs_memory_free(self->fBuf);
		self->fBuf = slim_nil;
	}
}

static slim_int
TNodeFSFileData_CreateFile(
	TNodeFSFileData *self,
	TNodeFS         in_node_fs,
	slim_int        in_mode,
	TFSTransaction  inout_transaction
)
{
	TFSFile   work_file;
	iTNodeFS  *inode_fs;
	slim_int  ret;
	slim_char *file_name;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node_fs);
	
	ret = SLIM_E_OK;
	
	inode_fs = TNodeFS_Lock(in_node_fs);
	
	self->fType = in_mode;
	SLIM_ASSERT((!inout_transaction && self->fType & AMSFS_NODE_LOAD) ||
				(inout_transaction && self->fType & AMSFS_NODE_SAVE));
	
	if (self->fType & AMSFS_NODE_TREE) {
		file_name = inode_fs->fConfig.fTreeFileName;
	}
	else {
		SLIM_ASSERT(self->fType & AMSFS_NODE_NAME);
		file_name = inode_fs->fConfig.fNameFileName;
	}
	
	/* Decorator pattern is slim file on transaction on checksum on mirror */
	work_file = (TFSFile)FSSLIMFile_New(inode_fs->fConfig.fBaseDir, inode_fs->fConfig.fBasePrefix);
	if (!work_file) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	self->fFile = work_file;
	work_file = (TFSFile)FSTransactedFile_New(self->fFile, inout_transaction);
	if (!work_file) {
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	self->fFile = work_file;
	work_file = (TFSFile)FSChecksummedFile_New(self->fFile, inode_fs->fConfig.fProgressBlockSize);
	if (!work_file) {
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	self->fFile = work_file;
	work_file = (TFSFile)FSMirroredFile_New(self->fFile);
	if (!work_file) {
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	self->fFile = work_file;
	
	ret = TFSFile_SetFileName(self->fFile, file_name);
	if (ret != SLIM_E_OK) {
		goto escape_1;
	}
	
	TNodeFS_Unlock(in_node_fs);
	
	return SLIM_E_OK;
	
escape_1:
	TNodeFSFileData_Finalize(self);
escape:
	TNodeFS_Unlock(in_node_fs);
	return ret;
}

static slim_int
TNodeFSFileData_OpenFile(TNodeFSFileData *self)
{
	slim_int open_mode;
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	ret = SLIM_E_OK;
	
	/* Get open mode and buffer size */
	if (self->fType & AMSFS_NODE_LOAD) {
		open_mode = FS_OPENMODE_READ;
		ret = TFSFile_Size(self->fFile);
		if (ret < 0) {
			goto escape;
		}
		self->fBufSize = ret;
	}
	else {
		SLIM_ASSERT(self->fType & AMSFS_NODE_SAVE);
		open_mode      = FS_OPENMODE_WRITE;
		self->fBufSize = NODEFS_CREATED_SAVING_BUF_SIZE;
	}
	SLIM_ASSERT(open_mode == FS_OPENMODE_READ || open_mode == FS_OPENMODE_WRITE);
	SLIM_ASSERT(self->fBufSize > 0);
	
	self->fBuf = fs_memory_alloc(self->fBufSize);
	if (!self->fBuf) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	
	ret = TFSFile_Open(self->fFile, open_mode, &self->fStream);
	if (ret != SLIM_E_OK) {
		goto escape;
	}
	
	self->fFileOffset = 0;
	self->fBufOffset  = 0;
	
	return SLIM_E_OK;
	
escape:
	return ret;
}

static slim_int
TNodeFSFileData_CloseFile(TNodeFSFileData *self)
{
	slim_int ret;
	
	ret = SLIM_E_OK;
	
	SLIM_ASSERT(self);
	
	if (!self->fStream) {
		goto escape;
	}
	
	ret = TFSStream_Close(self->fStream);
	
escape:
	return ret;
}

static slim_int
TNodeFSFileData_ReadFile(TNodeFSFileData *self, TNodeFS in_node_fs)
{
	iTNodeFS *inode_fs;
	slim_int read_size;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node_fs);
	
	inode_fs = TNodeFS_Lock(in_node_fs);
	read_size =
		SLIM_MIN((self->fBufSize - self->fFileOffset), inode_fs->fConfig.fProgressBlockSize);
	TNodeFS_Unlock(in_node_fs);
	
	ret = TFSStream_Read(self->fStream, self->fBuf + self->fFileOffset, read_size);
	if (ret == 0) {
		ret = SLIM_E_OK;
	}
	else if (ret > 0) {
		self->fFileOffset += ret;
		SLIM_ASSERT(self->fFileOffset <= self->fBufSize);
		ret = SLIM_E_WOULDBLOCK;
	}
	
	return ret;
}

static slim_int
TNodeFSFileData_WriteFile(TNodeFSFileData *self, TNodeFS in_node_fs)
{
	iTNodeFS *inode_fs;
	slim_int write_size;
	slim_int ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_node_fs);
	
	inode_fs = TNodeFS_Lock(in_node_fs);
	write_size =
		SLIM_MIN((self->fBufSize - self->fFileOffset), inode_fs->fConfig.fProgressBlockSize);
	TNodeFS_Unlock(in_node_fs);
	
	ret = TFSStream_Write(self->fStream, self->fBuf + self->fFileOffset, write_size);
	if (ret >= 0) {
		self->fFileOffset += ret;
		SLIM_ASSERT(self->fFileOffset <= self->fBufSize);
		if (self->fFileOffset == self->fBufSize) {
			ret = SLIM_E_OK;
		}
		else {
			ret = SLIM_E_WOULDBLOCK;
		}
	}
	
	return ret;
}

static slim_int
TNodeFSFileData_ReadTreeBuffer(
	TNodeFSFileData *self,
	TNodeFS         in_node_fs,
	TNodeFSNode     *out_entry_node
)
{
	TNodeFSNode    *node_tbl;
	iTNodeFS       *inode_fs;
	iTNodeFSFolder *iparent;
	iTNodeFSNode   *ientry_node;
	iTNodeFSNode   work_node;
	slim_int       parent_id;
	slim_int       parent_idx;
	slim_int       ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(self->fType == (AMSFS_NODE_LOAD | AMSFS_NODE_TREE));
	SLIM_ASSERT(in_node_fs);
	SLIM_ASSERT(out_entry_node != NODEFS_NODE_NIL);
	
	ret = SLIM_E_OK;
	
	work_node.fID = NODEFS_READ_INT32(self->fBuf, self->fBufOffset);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	work_node.fType = NODEFS_READ_INT32(self->fBuf, self->fBufOffset);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	work_node.fUserType = NODEFS_READ_INT32(self->fBuf, self->fBufOffset);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	parent_id = NODEFS_READ_INT32(self->fBuf, self->fBufOffset);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	work_node.fFileSystem = in_node_fs;
	work_node.fUserData   = slim_nil;
	
	if (work_node.fType == AMSFS_TREE_NODE_TYPE_FOLDER) {
		*out_entry_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSFolder));
	}
	else {
		SLIM_ASSERT(work_node.fType == AMSFS_TREE_NODE_TYPE_APP);
		*out_entry_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	}
	if (!(*out_entry_node)) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	
	inode_fs = TNodeFS_Lock(in_node_fs);
	if (parent_id == 0) {
		SLIM_ASSERT(inode_fs->fRoot == NODEFS_NODE_NIL);
		work_node.fParent = NODEFS_NODE_NIL;
		inode_fs->fRoot   = (TNodeFSFolder)*out_entry_node;
	}
	else {
		/* parent node is fixed */
		parent_idx = iTNodeFS_FolderID2TableIdx(inode_fs, parent_id);
		
		node_tbl = fs_handle_locate(inode_fs->fOrgNodeTbl.fTbl);
		work_node.fParent = (TNodeFSFolder)node_tbl[parent_idx];
		fs_handle_unlocate(inode_fs->fOrgNodeTbl.fTbl);
		SLIM_ASSERT(work_node.fParent != NODEFS_NODE_NIL);
		
		iparent = TNodeFSFolder_Lock(work_node.fParent);
		SLIM_ASSERT(iparent->fBase.fID == parent_id);
		if (TOpaqueList_Append(&iparent->fChildList, (slim_opaque)*out_entry_node) ==
			slim_pix_nil) {
			ret = SLIM_E_NOMEM;
		}
		TNodeFSNode_Unlock(work_node.fParent);
		if (ret != SLIM_E_OK) {
			goto escape_1;
		}
	}
	TNodeFS_Unlock(in_node_fs);
	
	ientry_node = TNodeFSNode_Locate(*out_entry_node);
	*ientry_node = work_node;
	TNodeFSNode_Unlocate(*out_entry_node);
	
	return SLIM_E_OK;
	
escape_1:
	TNodeFS_Unlock(in_node_fs);
	fs_handle_free((slim_handle)*out_entry_node);
escape:
	return ret;
}

static slim_int
TNodeFSFileData_ReadNameBuffer(TNodeFSFileData *self, TNodeFSNode inout_entry_node)
{
	iTNodeFSFolder  *ientry_folder;
	iTNodeFSNode    *ientry_node;
	slim_int        name_id;
	slim_int        name_length;
	slim_int        ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(self->fType == (AMSFS_NODE_LOAD | AMSFS_NODE_NAME));
	SLIM_ASSERT(inout_entry_node != NODEFS_NODE_NIL);
	
	ret = SLIM_E_OK;
	
	ientry_node = TNodeFSNode_Lock(inout_entry_node);
	
	SLIM_ASSERT(ientry_node->fType == AMSFS_TREE_NODE_TYPE_FOLDER);
	
	ientry_folder = (iTNodeFSFolder *)ientry_node;
	
	name_id = NODEFS_READ_INT32(self->fBuf, self->fBufOffset);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	if (ientry_folder->fBase.fID != name_id) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto escape;
	}
	
	name_length = NODEFS_READ_INT32(self->fBuf, self->fBufOffset);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	ientry_folder->fFolderName =
		String_NewSS(self->fBuf + self->fBufOffset, name_length);
	if(!ientry_folder->fFolderName) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	self->fBufOffset += name_length;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	if (!TOpaqueList_Initialize(&ientry_folder->fChildList)) {
		ret = SLIM_E_NOMEM;
		goto escape_1;
	}
	
	TNodeFSNode_Unlock(inout_entry_node);
	
	return SLIM_E_OK;
	
escape_1:
	TString_Delete(ientry_folder->fFolderName);
escape:
	TNodeFSNode_Unlock(inout_entry_node);
	
	return ret;
}

static slim_int
TNodeFSFileData_WriteTreeBuffer(TNodeFSFileData *self, TNodeFSNode in_node)
{
	iTNodeFSNode   *inode;
	slim_int       parent_id;
	slim_int       write_size;
	slim_int       ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(self->fType == (AMSFS_NODE_SAVE | AMSFS_NODE_TREE));
	SLIM_ASSERT(in_node != NODEFS_NODE_NIL);
	
	/* gets necessary size of buffer */
	write_size =  NODEFS_32BIT_DATA_SIZE;	/* for ID */
	write_size += NODEFS_32BIT_DATA_SIZE;	/* for Type */
	write_size += NODEFS_32BIT_DATA_SIZE;	/* for UserType */
	write_size += NODEFS_32BIT_DATA_SIZE;	/* for Parent ID */
	
	ret = TNodeFSFileData_AdjustBufferArea(self, write_size);
	if (ret != SLIM_E_OK) {
		goto escape;
	}
	
	inode = TNodeFSNode_Lock(in_node);
	
	NODEFS_WRITE_INT32(self->fBuf, self->fBufOffset, inode->fID);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	NODEFS_WRITE_INT32(self->fBuf, self->fBufOffset, inode->fType);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	NODEFS_WRITE_INT32(self->fBuf, self->fBufOffset, inode->fUserType);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	if (inode->fParent != NODEFS_NODE_NIL) {
		parent_id = TNodeFSNode_ID((TNodeFSNode)inode->fParent);
	}
	else {
		parent_id = 0;
	}
	
	TNodeFSNode_Unlock(in_node);
	
	NODEFS_WRITE_INT32(self->fBuf, self->fBufOffset, parent_id);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
escape:
	return ret;
}

static slim_int
TNodeFSFileData_WriteNameBuffer(TNodeFSFileData *self, TNodeFSFolder in_folder)
{
	TString   str;
	slim_int  length;
	slim_int  write_size;
	slim_int  ret;
	slim_char *s;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(self->fType == (AMSFS_NODE_SAVE | AMSFS_NODE_NAME));
	SLIM_ASSERT(in_folder != NODEFS_NODE_NIL);
	SLIM_ASSERT(TNodeFSNode_IsFolder((TNodeFSNode)in_folder));
	
	/* get necessary size of buffer */
	str        =  TNodeFSFolder_Name(in_folder);
	length     =  TString_Length(str);
	write_size =  NODEFS_32BIT_DATA_SIZE;	/* for ID */
	write_size += NODEFS_32BIT_DATA_SIZE;	/* for length of name */
	write_size += length; 					/* for name */
	
	ret = TNodeFSFileData_AdjustBufferArea(self, write_size);
	if (ret != SLIM_E_OK) {
		goto escape;
	}
	
	NODEFS_WRITE_INT32(self->fBuf, self->fBufOffset, TNodeFSNode_ID((TNodeFSNode)in_folder));
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	NODEFS_WRITE_INT32(self->fBuf, self->fBufOffset, length);
	self->fBufOffset += NODEFS_32BIT_DATA_SIZE;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
	s = TString_Lock(str);
	slim_memcpy(self->fBuf + self->fBufOffset, s, length);
	TString_Unlock(str);
	self->fBufOffset += length;
	SLIM_ASSERT(self->fBufOffset <= self->fBufSize);
	
escape:
	return ret;
}

static slim_bool
TNodeFSFileData_IsEndOfBuffer(TNodeFSFileData *self)
{
	SLIM_ASSERT(self);
	
	if (self->fBufOffset < self->fBufSize) {
		return slim_false;
	}
	SLIM_ASSERT(self->fBufOffset == self->fBufSize);
	return slim_true;
}

static slim_int
TNodeFSFileData_AdjustBufferArea(TNodeFSFileData *self, slim_int use_size)
{
	slim_int  remain_size;
	slim_int  ret;
	slim_byte *new_buf;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(use_size > 0);
	
	ret = SLIM_E_OK;
	
	remain_size = self->fBufSize - self->fBufOffset;
	SLIM_ASSERT(remain_size >= 0);
	
	if (remain_size < use_size) {
		new_buf =
			(slim_byte *)fs_memory_realloc(self->fBuf,
				self->fBufSize + NODEFS_CREATED_SAVING_BUF_SIZE);
		if (!new_buf) {
			ret = SLIM_E_NOMEM;
			goto escape;
		}
		self->fBuf     =  new_buf;
		self->fBufSize += NODEFS_CREATED_SAVING_BUF_SIZE;
	}
	
escape:
	return ret;
}

static void
TNodeFSFileData_SetRealBufferSize(TNodeFSFileData *self)
{
	SLIM_ASSERT(self);
	
	/* real size of buffer is set */
	self->fBufSize = self->fBufOffset;
}

static slim_int
TNodeFSConfig_Initialize(TNodeFSConfig *self, TNodeFSConfig *in_config)
{
	slim_int    ret;
	slim_bool   ok;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_config);
	
	self->fBaseDir      = slim_nil;
	self->fBasePrefix   = slim_nil;
	self->fTreeFileName = slim_nil;
	self->fNameFileName = slim_nil;
	
	ok = slim_true;
	ok = ok && NodeFS_SetConfigString(&self->fBaseDir, in_config->fBaseDir);
	ok = ok && NodeFS_SetConfigString(&self->fBasePrefix, in_config->fBasePrefix);
	ok = ok && NodeFS_SetConfigString(&self->fTreeFileName, in_config->fTreeFileName);
	ok = ok && NodeFS_SetConfigString(&self->fNameFileName, in_config->fNameFileName);
	if (!ok) {
		ret = SLIM_E_NOMEM;
		goto escape;
	}
	
	self->fMaxAppCount             = in_config->fMaxAppCount;
	self->fMaxFolderCount          = in_config->fMaxFolderCount;
	self->fMaxFolderNameLen        = in_config->fMaxFolderNameLen;
	self->fProgressBlockSize       = in_config->fProgressBlockSize;
	self->fNodeFinalizeProc        = in_config->fNodeFinalizeProc;
	self->fNodeFinalizeProcContext = in_config->fNodeFinalizeProcContext;
	
	return SLIM_E_OK;
	
escape:
	if (self->fBaseDir) {
		fs_memory_free(self->fBaseDir);
	}
	if (self->fBasePrefix) {
		fs_memory_free(self->fBasePrefix);
	}
	if (self->fTreeFileName) {
		fs_memory_free(self->fTreeFileName);
	}
	if (self->fNameFileName) {
		fs_memory_free(self->fNameFileName);
	}
	
	return ret;
}

static void
TNodeFSConfig_Finalize(TNodeFSConfig *self)
{
	SLIM_ASSERT(self);
	
	fs_memory_free(self->fBaseDir);
	fs_memory_free(self->fBasePrefix);
	fs_memory_free(self->fTreeFileName);
	fs_memory_free(self->fNameFileName);
}

static slim_int
TNodeFS_RecordDeletedNode(TNodeFS self, TNodeFSNode inout_node, slim_pix *out_pix)
{
	iTNodeFS *iself;
	slim_int ret_code;
	
	SLIM_ASSERT(inout_node != NODEFS_NODE_NIL);
	
	ret_code = SLIM_E_OK;
	
	iself = TNodeFS_Lock(self);
	
	*out_pix = NodeFS_NodeList_FindPixOfNode(&iself->fAddNodeList, inout_node);
	if (*out_pix == slim_pix_nil) {
		if (TOpaqueList_Append(&iself->fDelNodeList, (slim_opaque)(inout_node)) == slim_pix_nil) {
			ret_code = SLIM_E_NOMEM;
		}
	}
	
	TNodeFS_Unlock(self);
	
	return ret_code;
}

AMSFS_PROTECTED slim_int
TNodeFS_DeleteNode(TNodeFS self, TNodeFSNode inout_node)
{
	iTNodeFS *iself;
	TNodeFSFolder  parent;
	iTNodeFSFolder *ifsfolder;
	TNodeFSNode *node_tbl;
	slim_pix w_pix, f_pix;
	slim_int ret, ret_code, idx;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(inout_node != NODEFS_NODE_NIL);
	
	ret_code = SLIM_E_OK;
	

	iself = TNodeFS_Lock(self);
	
	if (iself->fEditingFlg == slim_false) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto err_exit;
	}
	
	if (TNodeFSNode_IsFolder(inout_node) != slim_false) {
		ret_code = SLIM_E_INVAL;
		goto err_exit;
	}
	
	ret = TNodeFS_RecordDeletedNode(self, inout_node, &f_pix);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto err_exit;
	}
	parent = TNodeFSNode_Parent(inout_node);
	ifsfolder = TNodeFSFolder_Lock(parent);
	
	w_pix = NodeFS_NodeList_FindPixOfNode(&ifsfolder->fChildList, inout_node);
	SLIM_ASSERT(w_pix != slim_pix_nil);
	
	TOpaqueList_Remove(&ifsfolder->fChildList, w_pix);
	
	idx = iTNodeFS_AppID2TableIdx(iself, TNodeFSNode_ID(inout_node));
	node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
	node_tbl[idx] = NODEFS_NODE_NIL;
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
	
	TNodeFSFolder_Unlock(parent);
	
	if (f_pix != slim_pix_nil) {
		TOpaqueList_Remove(&iself->fAddNodeList, f_pix);
		TNodeFS_FinalizeNode(self, inout_node);
	}
	
	iself->fAppCount--;
	
	TNodeFS_Unlock(self);
	
	return ret_code;

err_exit:
	TNodeFS_Unlock(self);
	return ret_code;
}

AMSFS_PROTECTED slim_int
TNodeFS_DeleteFolder(TNodeFS self, TNodeFSFolder inout_folder)
{
	iTNodeFS *iself;
	iTNodeFSFolder *parent_folder;
	TNodeFSNode *node_tbl;
	TNodeFSFolder parent;
	slim_pix w_pix, f_pix;
	slim_int ret, ret_code, idx;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(inout_folder != NODEFS_NODE_NIL);
	
	ret_code = SLIM_E_OK;

	iself = TNodeFS_Lock(self);
	
	if (iself->fEditingFlg == slim_false) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto err_exit;
	}
	
	if (iself->fRoot == inout_folder) {
		ret_code = SLIM_E_INVAL;
		goto err_exit;
	}
	
	if (TNodeFSFolder_ChildrenCount(inout_folder) != 0) {
		ret_code = SLIM_FS_E_EXIST;
		goto err_exit;
	}
	
	ret = TNodeFS_RecordDeletedNode(self, (TNodeFSNode)(inout_folder), &f_pix);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto err_exit;
	}
	
	parent = TNodeFSNode_Parent((TNodeFSNode)inout_folder);
	parent_folder = TNodeFSFolder_Lock(parent);
	
	w_pix = NodeFS_NodeList_FindPixOfNode(&parent_folder->fChildList, (TNodeFSNode)inout_folder);
	SLIM_ASSERT(w_pix != slim_pix_nil);

	TOpaqueList_Remove(&parent_folder->fChildList, w_pix);
	TNodeFSFolder_Unlock(parent);
	
	idx = iTNodeFS_FolderID2TableIdx(iself, TNodeFSNode_ID((TNodeFSNode)inout_folder));
	node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
	node_tbl[idx] = NODEFS_NODE_NIL;
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
	
	if (f_pix != slim_pix_nil) {
		TOpaqueList_Remove(&iself->fAddNodeList, f_pix);
		TNodeFS_FinalizeNode(self, (TNodeFSNode)inout_folder);
	}
	
	iself->fFolderCount--;
	
	TNodeFS_Unlock(self);
	
	return ret_code;
	
err_exit:
	TNodeFS_Unlock(self);
	return ret_code;
}

/**
 * @brief Creates application node
 *
 * @param[in]    self         Instance of TNodeFS
 * @param[inout] inout_folder Instance of a parent folder create AppNode
 * @param[in]    in_type      Type of user data
 * @param[in]    in_base_pos  Insertion point of a new node
 * @param[out]   *out_node    A pointer to a domain storing a handle of a made node
 *
 * @return SLIM_E_OK               Acquisition success
 * @return SLIM_E_INVAL            Argument injustice
 * @return SLIM_FS_E_TOOMANY       More than several node registration mistakes
 * @return SLIM_E_NOMEM            Shortage of memory
 * @return SLIM_FS_E_ILLEGAL_STATE Do not start transaction
 */
AMSFS_PROTECTED slim_int
TNodeFS_CreateAppNode(
	TNodeFS self,
	TNodeFSFolder inout_folder,
	slim_int in_type,
	TNodeFSNode in_base_pos,
	TNodeFSNode *out_node)
{
	iTNodeFS *iself;
	TNodeFSNode new_node;
	iTNodeFSNode *inew_node;
	iTNodeFSFolder *i_folder;
	slim_handle *node_tbl;
	slim_int ret;
	slim_int new_id;
	slim_int idx;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	if (inout_folder == NODEFS_NODE_NIL || out_node == NODEFS_NODE_NIL) {
		return SLIM_E_INVAL;
	}
	if (TNodeFS_IsEditing(self) == slim_false) {
		return SLIM_FS_E_ILLEGAL_STATE;
	}
	iself = TNodeFS_Lock(self);
	if (iself->fAppCount >= iself->fConfig.fMaxAppCount) {
		ret = SLIM_FS_E_TOOMANY;
		goto exit_0;
	}
	new_node = (TNodeFSNode)fs_handle_alloc(sizeof(iTNodeFSNode));
	if (new_node == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
	for (new_id = 1; new_id <= iself->fConfig.fMaxAppCount; new_id++) {
		idx = iTNodeFS_AppID2TableIdx(iself, new_id);
		if (node_tbl[idx] == NODEFS_NODE_NIL) {
			if (TNodeFS_DelNodeListCheck(self, new_id) == slim_false){
				break;
			}
		}
	}
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
	SLIM_ASSERT(new_id <= iself->fConfig.fMaxAppCount);
	
	inew_node = TNodeFSNode_Lock(new_node);
	inew_node->fID = new_id;
	inew_node->fType = AMSFS_TREE_NODE_TYPE_APP;
	inew_node->fUserType = in_type;
	inew_node->fParent = inout_folder;
	inew_node->fFileSystem = self;
	inew_node->fUserData = slim_nil;
	TNodeFSNode_Unlock(new_node);
	ret = TNodeFSFolder_AddChildList(inout_folder, new_node, in_base_pos);
	if (ret != SLIM_E_OK) {
		goto exit_1;
	}
	if (TOpaqueList_Append(&iself->fAddNodeList, (slim_opaque)new_node) == slim_pix_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_2;
	}
	iself->fAppCount++;
	node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
	idx = iTNodeFS_AppID2TableIdx(iself, new_id);
	node_tbl[idx] = (slim_handle)new_node;
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
	*out_node = new_node;
	ret = SLIM_E_OK;
	goto exit_0;
	
exit_2:
	i_folder = TNodeFSFolder_Lock(inout_folder);
	pix = NodeFS_NodeList_FindPixOfNode(&i_folder->fChildList, new_node);
	if (pix != slim_pix_nil) {
		TOpaqueList_Remove(&i_folder->fChildList, pix);
	}
	TNodeFSFolder_Unlock(inout_folder);
exit_1:
	fs_handle_free((slim_handle)new_node);
exit_0:
	TNodeFS_Unlock(self);
	return ret;
}

/**
 * @brief Creates folder
 *
 * @param[in]    self         Instance of TNodeFS
 * @param[inout] inout_folder Instance of a parent folder create folder
 * @param[in]    *in_name     Folder name
 * @param[in]    in_name_len  Length of folder name
 * @param[in]    in_type      Type of user data
 * @param[in]    in_base_pos  Insertion point of a new node
 * @param[out]   *out_node    A pointer to a domain storing a handle of a made node
 *
 * @return SLIM_E_OK               Acquisition success
 * @return SLIM_E_INVAL            Argument injustice
 * @return SLIM_FS_E_TOOMANY       More than several node registration mistakes
 * @return SLIM_E_NOMEM            Shortage of memory
 * @return SLIM_FS_E_ILLEGAL_STATE Do not start transaction
 */
AMSFS_PROTECTED slim_int
TNodeFS_CreateFolder(
	TNodeFS self,
	TNodeFSFolder inout_folder,
	slim_char *in_name,
	slim_int in_name_len,
	slim_int in_type,
	TNodeFSNode in_base_pos,
	TNodeFSFolder *out_node)
{
	iTNodeFS *iself;
	TNodeFSFolder new_node;
	iTNodeFSFolder *inew_node;
	iTNodeFSFolder *i_folder;
	slim_handle *node_tbl;
	slim_int ret;
	slim_int new_id;
	slim_int idx;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	if (inout_folder == NODEFS_NODE_NIL || out_node == NODEFS_NODE_NIL) {
		return SLIM_E_INVAL;
	}
	if (TNodeFS_IsEditing(self) == slim_false) {
		return SLIM_FS_E_ILLEGAL_STATE;
	}
	iself = TNodeFS_Lock(self);
	if (iself->fFolderCount >= iself->fConfig.fMaxFolderCount) {
		ret = SLIM_FS_E_TOOMANY;
		goto exit_0;
	}
	if (in_name_len > iself->fConfig.fMaxFolderNameLen || in_name_len < 0) {
		ret = SLIM_E_INVAL;
		goto exit_0;
	}
	new_node = (TNodeFSFolder)fs_handle_alloc(sizeof(iTNodeFSFolder));
	if (new_node == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
	for (new_id = -1; new_id >= -iself->fConfig.fMaxFolderCount; new_id--) {
		idx = iTNodeFS_FolderID2TableIdx(iself, new_id);
		if (node_tbl[idx] == NODEFS_NODE_NIL) {
			if (TNodeFS_DelNodeListCheck(self, new_id) == slim_false){
				break;
			}
		}
	}
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);
	SLIM_ASSERT(SLIM_ABS(new_id) <= iself->fConfig.fMaxFolderCount);
	
	inew_node = TNodeFSFolder_Lock(new_node);
	inew_node->fBase.fID = new_id;
	inew_node->fBase.fType = AMSFS_TREE_NODE_TYPE_FOLDER;
	inew_node->fBase.fUserType = in_type;
	inew_node->fBase.fParent = inout_folder;
	inew_node->fBase.fFileSystem = self;
	inew_node->fBase.fUserData = slim_nil;
	if (TOpaqueList_Initialize(&inew_node->fChildList) == slim_false) {
		ret = SLIM_E_NOMEM;
		goto exit_1;
	}
	inew_node->fFolderName = String_NewSS(in_name, in_name_len);
	if (inew_node->fFolderName == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_2;
	}
	TNodeFSFolder_Unlock(new_node);
	ret = TNodeFSFolder_AddChildList(inout_folder, (TNodeFSNode)new_node, in_base_pos);
	if (ret != SLIM_E_OK) {
		goto exit_3;
	}
	if (TOpaqueList_Append(&iself->fAddNodeList, (slim_opaque)new_node) == slim_pix_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_4;
	}
	iself->fFolderCount++;
	node_tbl = fs_handle_lock(iself->fOrgNodeTbl.fTbl);
	idx = iTNodeFS_FolderID2TableIdx(iself, new_id);
	node_tbl[idx] = (slim_handle)new_node;
	fs_handle_unlock(iself->fOrgNodeTbl.fTbl);

	*out_node = new_node;
	ret = SLIM_E_OK;
	goto exit_0;
	
exit_4:
	i_folder = TNodeFSFolder_Lock(inout_folder);
	pix = NodeFS_NodeList_FindPixOfNode(&i_folder->fChildList, (TNodeFSNode)new_node);
	if (pix != slim_pix_nil) {
		TOpaqueList_Remove(&i_folder->fChildList, pix);
	}
	TNodeFSFolder_Unlock(inout_folder);
exit_3:
	inew_node = TNodeFSFolder_Lock(new_node);
	TString_Delete(inew_node->fFolderName);
exit_2:
	TOpaqueList_Finalize(&inew_node->fChildList);
exit_1:
	TNodeFSFolder_Unlock(new_node);
	fs_handle_free((slim_handle)new_node);
exit_0:
	TNodeFS_Unlock(self);
	return ret;
}

/**
 * @brief Gets folder name length of max
 *
 * @param[in]  self  Instance of TNodeFS
 *
 * @return  value of folder name max length
 */
AMSFS_PROTECTED slim_int
TNodeFS_MaxFolderNameLen(TNodeFS self)
{
	iTNodeFS *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	iself = TNodeFS_Locate(self);
	ret = iself->fConfig.fMaxFolderNameLen;
	TNodeFS_Unlocate(self);
	
	return ret;
}

/**
 * @brief Check whether transaction starts
 *
 * @param[in]  self  Instance of TNodeFS
 *
 * @return  value of self->fEditingFlg
 */
AMSFS_PROTECTED slim_bool
TNodeFS_IsEditing(TNodeFS self)
{
	iTNodeFS *iself;
	slim_bool ret;
	
	SLIM_ASSERT(self);
	iself = TNodeFS_Locate(self);
	ret = iself->fEditingFlg;
	TNodeFS_Unlocate(self);
	
	return ret;
}

/**
 * @brief Gets pix of target node from node list
 *
 * @param[in] node_list   list of nodes
 * @param[in] target_node specific node
 *
 * @return pix of specific node 
 */
AMSFS_PROTECTED slim_pix
NodeFS_NodeList_FindPixOfNode(TOpaqueList *node_list, TNodeFSNode target_node)
{
	TNodeFSNode list_node;
	slim_pix    pix;
	
	SLIM_ASSERT(node_list);
	SLIM_ASSERT(target_node != NODEFS_NODE_NIL);
	
	pix = TOpaqueList_First(node_list);
	while (pix != slim_pix_nil) {
		list_node = (TNodeFSNode)TOpaqueList_GetItem(node_list, pix);
		if (list_node == target_node) {
			break;
		}
		pix = TOpaqueList_Next(node_list, pix);
	}
	
	return pix;
}

static slim_bool
TNodeFS_DelNodeListCheck(TNodeFS self, slim_int in_id)
{
	iTNodeFS *iself;
	TNodeFSNode w_delnode;
	slim_pix w_pix;
	slim_int del_id;
	
	SLIM_ASSERT(self);
	
	iself = TNodeFS_Lock(self);
	
	w_pix = TOpaqueList_First(&iself->fDelNodeList);
	while (w_pix != slim_pix_nil) {
		w_delnode  = (TNodeFSNode)TOpaqueList_GetItem(&iself->fDelNodeList, w_pix);
		SLIM_ASSERT(w_delnode != NODEFS_NODE_NIL);
		del_id = TNodeFSNode_ID(w_delnode);
		if (in_id == del_id) {
			break;
		}
		w_pix = TOpaqueList_Next(&iself->fDelNodeList, w_pix);
	}
	
	TNodeFS_Unlock(self);
	
	if (w_pix == slim_pix_nil) {
		return slim_false;
	} else {
		SLIM_ASSERT(w_pix != slim_pix_nil);
		return slim_true;
	}
}

static void
TNodeFS_FinalizeNode(TNodeFS self, TNodeFSNode inout_node)
{
	iTNodeFS    *iself;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(inout_node != NODEFS_NODE_NIL);
	
	iself = TNodeFS_Lock(self);
	if (iself->fConfig.fNodeFinalizeProc) {
		iself->fConfig.fNodeFinalizeProc(iself->fConfig.fNodeFinalizeProcContext, inout_node);
	}
	TNodeFS_Unlock(self);
	
	if (TNodeFSNode_IsFolder(inout_node)) {
		NodeFS_FinalizeFolder((TNodeFSFolder)inout_node);
	}
	fs_handle_free((slim_handle)inout_node);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/nodefs_test.c>
#endif /* FS_TEST */
