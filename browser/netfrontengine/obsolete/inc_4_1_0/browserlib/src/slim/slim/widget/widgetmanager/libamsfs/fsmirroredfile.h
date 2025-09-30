/*
 * fsmirroredfile.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSMIRROREDFILE_H
#define FSMIRROREDFILE_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>
#include <slim/widget/widgetmanager/libamsfs/fsfile.h>

/* The mirroring class for file */
typedef struct iTFSMirroredFile_ **TFSMirroredFile;

/* Public function */
AMSFS_API TFSMirroredFile FSMirroredFile_New(TFSFile in_file);

#endif /* !FSMIRROREDFILE_H */
