/*
 * nodefsfolder.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined NODEFSFOLDER_H
#define NODEFSFOLDER_H

#include <slim/widget/widgetmanager/libamsfs/nodefscommon.h>

typedef TListVisit TNodeFSFolderVisit;

/* Public function */
AMSFS_API TString
TNodeFSFolder_Name(TNodeFSFolder self);

AMSFS_API slim_int
TNodeFSFolder_ChildrenCount(TNodeFSFolder self);

AMSFS_API slim_bool
TNodeFSFolder_BeginVisit(TNodeFSFolder self, TNodeFSFolderVisit *out_visit);

AMSFS_API TNodeFSNode
TNodeFSFolder_VisitFirst(TNodeFSFolder self, TNodeFSFolderVisit *inout_visit);

AMSFS_API TNodeFSNode
TNodeFSFolder_VisitLast(TNodeFSFolder self, TNodeFSFolderVisit *inout_visit);

AMSFS_API TNodeFSNode
TNodeFSFolder_VisitNext(TNodeFSFolder self, TNodeFSFolderVisit *inout_visit);

AMSFS_API TNodeFSNode
TNodeFSFolder_VisitPrev(TNodeFSFolder self, TNodeFSFolderVisit *inout_visit);

AMSFS_API void
TNodeFSFolder_EndVisit(TNodeFSFolder self, TNodeFSFolderVisit *in_visit);

AMSFS_API slim_int
TNodeFSFolder_CreateAppNode(TNodeFSFolder self, slim_int in_type, TNodeFSNode in_base_pos,
	TNodeFSNode *out_node);

AMSFS_API slim_int
TNodeFSFolder_CreateFolder(TNodeFSFolder self, slim_char *in_name, slim_int in_name_len,
	slim_int in_type, TNodeFSNode in_base_pos, TNodeFSFolder *out_node);

AMSFS_API slim_int
TNodeFSFolder_Rename(TNodeFSFolder self, slim_char *in_name, slim_int in_name_len);

AMSFS_API slim_int
TNodeFSFolder_DeleteFolder(TNodeFSFolder self);

AMSFS_API slim_int
TNodeFSFolder_Reorder(TNodeFSFolder self, slim_int in_order_map[], slim_int in_order_map_len);

AMSFS_API slim_int
TNodeFSFolder_Move(TNodeFSFolder self, TNodeFSNode in_node, TNodeFSNode in_base_pos);

AMSFS_PROTECTED slim_int
TNodeFSFolder_AddChildList(TNodeFSFolder self, TNodeFSNode in_node, TNodeFSNode in_base_pos);

#endif /* !NODEFSFOLDER_H */
