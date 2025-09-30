/*
 * fsextchecksummedfile_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSEXTCHECKSUMMEDFILE_P_H
#define FSEXTCHECKSUMMEDFILE_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsfile_p.h>
#include <slim/widget/widgetmanager/libamsfs/fsextchecksummedfile.h>

#define TFSExtChecksummedFile_Lock(h) ((iTFSExtChecksummedFile *)fs_handle_lock((slim_handle)(h)))
#define TFSExtChecksummedFile_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSExtChecksummedFile_Locate(h) ((iTFSExtChecksummedFile *)fs_handle_locate((slim_handle)(h)))
#define TFSExtChecksummedFile_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

/* TFSExtChecksummedFile Class Instance */
typedef struct iTFSExtChecksummedFile_ {
	iTFSFile fBase;
	TFSFile fTransfer;
	TFSExtChecksum fChecksum;
	TString fFileName;
} iTFSExtChecksummedFile;

#endif /* !FSEXTCHECKSUMMEDFILE_P_H */
