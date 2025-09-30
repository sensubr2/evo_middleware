/*
 * nodefsnode_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined NODEFSNODE_P_H
#define NODEFSNODE_P_H

#include <slim/widget/widgetmanager/libamsfs/nodefsnode.h>

#define TNodeFSNode_Lock(h)     ((iTNodeFSNode *)fs_handle_lock((slim_handle)(h)))
#define TNodeFSNode_Unlock(h)   (fs_handle_unlock((slim_handle)(h)))
#define TNodeFSNode_Locate(h)   ((iTNodeFSNode *)fs_handle_locate((slim_handle)(h)))
#define TNodeFSNode_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

/* Type of node */
enum {
	AMSFS_TREE_NODE_TYPE_UNKNOWN,	/* unknown */
	AMSFS_TREE_NODE_TYPE_FOLDER,	/* folder */
	AMSFS_TREE_NODE_TYPE_APP,		/* app */
	AMSFS_TREE_NODE_TYPE			/* terminate */
};

/* The node class of node */
typedef struct iTNodeFSNode_ {
	slim_int      fID;			/* ID */
	slim_int      fType;		/* Type */
	slim_int      fUserType;	/* Type that user defined */
	TNodeFSFolder fParent;		/* Parent folder */
	TNodeFS       fFileSystem;	/* Reference of TNodeFS */
	slim_opaque   fUserData;	/* Data that user defined */
} iTNodeFSNode;

#endif /* !NODEFSNODE_P_H */
