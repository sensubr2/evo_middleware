/*
 * nodefs.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined NODEFS_H
#define NODEFS_H

#include <slim/widget/widgetmanager/libamsfs/nodefscommon.h>
#include <slim/widget/widgetmanager/libamsfs/fstransaction.h>

/* Buffer size for node ID name */
#define NODEFS_ID2NAME_BUFSIZE 13

/* Callback for TNodeFSNode delete */
typedef void (*TNodeFSNodeFinalizeProc)(slim_opaque in_context, TNodeFSNode in_node);

/* Config data for TNodeFS */
typedef struct TNodeFSConfig_ {
	slim_char               *fBaseDir;					/* Directory path of filename */
	slim_char               *fBasePrefix;				/* Prefix of file name */
	slim_int                fMaxAppCount;				/* Max count of appli */
	slim_int                fMaxFolderCount;			/* Max count of folder */
	slim_int                fMaxFolderNameLen;			/* Max length of folder name */
	slim_int                fProgressBlockSize;			/* Block size for read and write data */
	slim_char               *fTreeFileName;				/* Name of tree information file */
	slim_char               *fNameFileName;				/* Name of folder name file */
	TNodeFSNodeFinalizeProc fNodeFinalizeProc;			/* Callback for TNodeFSNode delete */
	slim_opaque             fNodeFinalizeProcContext;	/* Context for fNodeFinalizeProc */
} TNodeFSConfig;

/* Public function */
AMSFS_API TNodeFS
NodeFS_New(TNodeFSConfig *in_config);

AMSFS_API slim_int
TNodeFS_Load(TNodeFS self);

AMSFS_API TNodeFSFolder
TNodeFS_RootFolder(TNodeFS self);

AMSFS_API void
TNodeFS_Delete(TNodeFS self);

AMSFS_API slim_char *
NodeFS_ID2Name(slim_char *out_buf, slim_int in_id, const slim_char *in_extension);

AMSFS_API slim_int
TNodeFS_EditStart(TNodeFS self, TFSTransaction inout_transaction);

AMSFS_API slim_int
TNodeFS_EditWrite(TNodeFS self);

AMSFS_API void
TNodeFS_EditEnd(TNodeFS self);

AMSFS_API void
TNodeFS_EditCancel(TNodeFS self);

AMSFS_API slim_int
TNodeFS_CreateRootFolder(TNodeFS self);

AMSFS_PROTECTED slim_int
TNodeFS_DeleteNode(TNodeFS self, TNodeFSNode inout_node);

AMSFS_PROTECTED slim_int
TNodeFS_DeleteFolder(TNodeFS self, TNodeFSFolder inout_folder);

AMSFS_PROTECTED slim_int
TNodeFS_CreateAppNode(TNodeFS self, TNodeFSFolder inout_folder, slim_int in_type,
	TNodeFSNode in_base_pos, TNodeFSNode *out_node);

AMSFS_PROTECTED slim_int
TNodeFS_CreateFolder(TNodeFS self, TNodeFSFolder inout_folder, slim_char *in_name,
	slim_int in_name_len, slim_int in_type, TNodeFSNode in_base_pos, TNodeFSFolder *out_node);

AMSFS_PROTECTED slim_bool
TNodeFS_IsEditing(TNodeFS self);

AMSFS_PROTECTED slim_int
TNodeFS_MaxFolderNameLen(TNodeFS self);

AMSFS_PROTECTED slim_pix
NodeFS_NodeList_FindPixOfNode(TOpaqueList *node_list, TNodeFSNode target_node);

#endif /* !NODEFS_H */
