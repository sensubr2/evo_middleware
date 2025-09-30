/*
 * fsextchecksummedfile.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSEXTCHECKSUMMEDFILE_H
#define FSEXTCHECKSUMMEDFILE_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>
#include <slim/widget/widgetmanager/libamsfs/fsfile.h>
#include <slim/widget/widgetmanager/libamsfs/fsextchecksum.h>

/* TFSExtChecksummedFile Class Instance */
typedef struct iTFSExtChecksummedFile_ **TFSExtChecksummedFile;

/* API */
AMSFS_API TFSExtChecksummedFile FSExtChecksummedFile_New(TFSFile in_file, TFSExtChecksum in_checksum);

#endif /* !FSEXTCHECKSUMMEDFILE_H */
