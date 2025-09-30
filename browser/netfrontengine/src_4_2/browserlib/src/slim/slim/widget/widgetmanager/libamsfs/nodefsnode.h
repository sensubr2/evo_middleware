/*
 * nodefsnode.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined NODEFSNODE_H
#define NODEFSNODE_H

#include <slim/widget/widgetmanager/libamsfs/nodefscommon.h>

/* Public function */
AMSFS_API slim_int
TNodeFSNode_ID(
	TNodeFSNode self
);

AMSFS_API slim_bool
TNodeFSNode_IsApp(
	TNodeFSNode self
);

AMSFS_API slim_bool
TNodeFSNode_IsFolder(
	TNodeFSNode self
);

AMSFS_API slim_int
TNodeFSNode_UserType(
	TNodeFSNode self
);

AMSFS_API TNodeFSFolder
TNodeFSNode_Parent(
	TNodeFSNode self
);

AMSFS_API slim_opaque
TNodeFSNode_UserData(
	TNodeFSNode self
);

AMSFS_API slim_opaque
TNodeFSNode_SetUserData(
	TNodeFSNode self,
	slim_opaque in_userdata
);

AMSFS_API slim_int
TNodeFSNode_DeleteNode(
	TNodeFSNode self
);

#endif /* !NODEFSNODE_H */
