/*
 * fschecksummedfile.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSCHECKSUMMEDFILE_H
#define FSCHECKSUMMEDFILE_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>
#include <slim/widget/widgetmanager/libamsfs/fsfile.h>

/* TFSChecksummedFile Class Instance */
typedef struct iTFSChecksummedFile_ **TFSChecksummedFile;

/* API */
AMSFS_API TFSChecksummedFile FSChecksummedFile_New(TFSFile in_file, slim_int in_block_size);

#endif /* !FSCHECKSUMMEDFILE_H */
