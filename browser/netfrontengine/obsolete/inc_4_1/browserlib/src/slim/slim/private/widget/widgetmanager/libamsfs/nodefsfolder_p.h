/*
 * nodefsfolder_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined NODEFSFOLDER_P_H
#define NODEFSFOLDER_P_H

#include <slim/widget/widgetmanager/libamsfs/nodefsfolder.h>
#include <slim/private/widget/widgetmanager/libamsfs/nodefsnode_p.h>

#define TNodeFSFolder_Lock(h)     ((iTNodeFSFolder *)fs_handle_lock((slim_handle)(h)))
#define TNodeFSFolder_Unlock(h)   (fs_handle_unlock((slim_handle)(h)))
#define TNodeFSFolder_Locate(h)   ((iTNodeFSFolder *)fs_handle_locate((slim_handle)(h)))
#define TNodeFSFolder_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

/* The folder class of node */
typedef struct iTNodeFSFolder_ {
	iTNodeFSNode fBase;			/* Base class is TNodeFSNode */
	TOpaqueList  fChildList;	/* List of child node */
	TString      fFolderName;	/* Folder name */
} iTNodeFSFolder;

#endif /* !NODEFSFOLDER_P_H */
