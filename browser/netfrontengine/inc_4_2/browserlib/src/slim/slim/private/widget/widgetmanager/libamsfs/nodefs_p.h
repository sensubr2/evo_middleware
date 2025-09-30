/*
 * nodefs_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined NODEFS_P_H
#define NODEFS_P_H

#include <slim/widget/widgetmanager/libamsfs/nodefs.h>

#define TNodeFS_Lock(h)     ((iTNodeFS *)fs_handle_lock((slim_handle)(h)))
#define TNodeFS_Unlock(h)   (fs_handle_unlock((slim_handle)(h)))
#define TNodeFS_Locate(h)   ((iTNodeFS *)fs_handle_locate((slim_handle)(h)))
#define TNodeFS_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

/* State transition of loading and saving */
enum {
	AMSFS_NODE_PROGRESS_NEUTRAL,		/* Neutral */
	AMSFS_NODE_PROGRESS_TREE_LOADING,	/* Loading tree info */
	AMSFS_NODE_PROGRESS_TREE_SAVING,	/* Saving tree info */
	AMSFS_NODE_PROGRESS_NAME_LOADING,	/* Loading name info */
	AMSFS_NODE_PROGRESS_NAME_SAVING,	/* Saving name info */
	AMSFS_NODE_PROGRESS_RW_BUFFER,		/* R/W buffer */
	AMSFS_NODE_PROGRESS_LOAD_COMPLETE,	/* Loading end */
	AMSFS_NODE_PROGRESS_SAVE_COMPLETE	/* Saving end */
};

/* Edit mode */
enum {
	AMSFS_NODE_EDIT_START,	/* TNodeFS_EditStart() */
	AMSFS_NODE_EDIT_CANCEL,	/* TNodeFS_EditCancel() */
	AMSFS_NODE_EDIT_END		/* TNodeFS_EditEnd() */
};

/* Type of node file */
#define AMSFS_NODE_LOAD 0x00000001
#define AMSFS_NODE_SAVE 0x00000002
#define AMSFS_NODE_TREE 0x00000004
#define AMSFS_NODE_NAME 0x00000008

/* The File data for node file system */
typedef struct TNodeFSFileData_ {
	slim_int  fType;		/* File Type */
	TFSFile   fFile;		/* File object */
	TFSStream fStream;		/* Stream object */
	slim_int  fFileOffset;	/* File offset */
	slim_byte *fBuf;		/* Buffer */
	slim_int  fBufSize;		/* Buffer size */
	slim_int  fBufOffset;	/* Buffer offset */
} TNodeFSFileData;

typedef struct TNodeFSNodeTbl_ {
	slim_handle fTbl;	/* Reference array of TNodeFSNode */
	slim_int    fSize;	/* fTbl size */
} TNodeFSNodeTbl;

/* The file system class for node */
typedef struct iTNodeFS_ {
	TNodeFSConfig   fConfig;			/* Config data */
	TNodeFSFolder   fRoot;				/* Root folder */
	TNodeFSFileData fTreeFileData;		/* Tree file data */
	TNodeFSFileData fNameFileData;		/* Name file data */
	TNodeFSNodeTbl  fOrgNodeTbl;		/* Table of node data for original */
	TNodeFSNodeTbl  fBakNodeTbl;		/* Table of node data for backup */
	slim_int        fAppCount;			/* Appli count */
	slim_int        fBakAppCount;		/* Appli count for backup */
	slim_int        fFolderCount;		/* Folder count */
	slim_int        fBakFolderCount;	/* Folder count for backup */
	slim_int        fProgressState;		/* Progress state */
	TOpaqueList     fAddNodeList;		/* List of created node */ 
	TOpaqueList     fDelNodeList;		/* List of deleted node */ 
	slim_bool       fLoadCompleteFlg;	/* Flag of load complete */
	slim_bool       fEditingFlg;		/* Flag of node edit */
} iTNodeFS;

#endif /* !NODEFS_P_H */
