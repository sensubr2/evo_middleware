/*
 * fsfile.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSFILE_H
#define FSFILE_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>
#include <slim/widget/widgetmanager/libamsfs/fsstream.h>

/* The abstract base class for file */
typedef struct iTFSFile_ **TFSFile;

/* Public function */
AMSFS_API slim_int TFSFile_SetFileName(TFSFile self, const slim_char *in_filename);
AMSFS_API slim_int TFSFile_Exist(TFSFile self);
AMSFS_API slim_int TFSFile_Open(TFSFile self, slim_int in_mode, TFSStream *out_stream);
AMSFS_API slim_int TFSFile_Size(TFSFile self);
AMSFS_API slim_int TFSFile_DeleteFile(TFSFile self);
AMSFS_API TFSFile  TFSFile_Clone(TFSFile self);
AMSFS_API void     TFSFile_Delete(TFSFile self);

#endif /* !FSFILE_H */
