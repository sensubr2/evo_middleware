/*
 * nodefscommon.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined NODEFSCOMMON_H
#define NODEFSCOMMON_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>

/* The file system class for node */
typedef struct iTNodeFS_ **TNodeFS;

/* The substance class of node */
typedef struct iTNodeFSNode_ **TNodeFSNode;

/* The folder class of node */
typedef struct iTNodeFSFolder_ **TNodeFSFolder;

/* Node Nil */
#define NODEFS_NODE_NIL slim_nil

#endif /* !NODEFSCOMMON_H */
