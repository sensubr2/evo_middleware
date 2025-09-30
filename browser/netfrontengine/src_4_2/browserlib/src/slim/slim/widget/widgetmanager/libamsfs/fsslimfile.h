/*
 * fsslimfile.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSSLIMFILE_H
#define FSSLIMFILE_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>
#include <slim/widget/widgetmanager/libamsfs/fsfile.h>

/* TFSSLIMFile Class Instance */
typedef struct iTFSSLIMFile_ **TFSSLIMFile;

/* API */
AMSFS_API TFSSLIMFile FSSLIMFile_New(const slim_char *in_base_dir, const slim_char *in_base_prefix);

#endif /* !FSSLIMFILE_H */
