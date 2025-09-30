/*
 * fschecksummedfile_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSCHECKSUMMEDFILE_P_H
#define FSCHECKSUMMEDFILE_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsfile_p.h>
#include <slim/widget/widgetmanager/libamsfs/fschecksummedfile.h>

#define TFSChecksummedFile_Lock(h) (iTFSChecksummedFile *)fs_handle_lock((slim_handle)(h))
#define TFSChecksummedFile_Unlock(h) fs_handle_unlock((slim_handle)(h))
#define TFSChecksummedFile_Locate(h) (iTFSChecksummedFile *)fs_handle_locate((slim_handle)(h))
#define TFSChecksummedFile_Unlocate(h) fs_handle_unlocate((slim_handle)(h))

typedef struct iTFSChecksummedFile_ {
	iTFSFile fBase;
	TFSFile fTransfer;
	slim_int fBlockSize;
} iTFSChecksummedFile;

#endif /* !FSCHECKSUMMEDFILE_P_H */
