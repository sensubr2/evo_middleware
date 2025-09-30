/*
 * fsmirroredfile_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSMIRROREDFILE_P_H
#define FSMIRROREDFILE_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsfile_p.h>
#include <slim/widget/widgetmanager/libamsfs/fsmirroredfile.h>

#define TFSMirroredFile_Lock(h)     ((iTFSMirroredFile *)fs_handle_lock((slim_handle)(h)))
#define TFSMirroredFile_Unlock(h)   (fs_handle_unlock((slim_handle)(h)))
#define TFSMirroredFile_Locate(h)   ((iTFSMirroredFile *)fs_handle_locate((slim_handle)(h)))
#define TFSMirroredFile_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

/* The mirroring class for file */
typedef struct iTFSMirroredFile_ {
	iTFSFile fBase;		/* Base class */
	TFSFile  fTransfer;	/* Transfer class */
	TFSFile  fClone;	/* Transfer class for clone */
} iTFSMirroredFile;

#endif /* !FSMIRROREDFILE_P_H */
