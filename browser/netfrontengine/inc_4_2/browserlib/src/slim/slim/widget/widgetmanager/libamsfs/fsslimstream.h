/* 
 * fsslimstream.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSSLIMSTREAM_H
#define FSSLIMSTREAM_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>

/* TFSSLIMStream Class Instance  */
typedef struct iTFSSLIMStream_ **TFSSLIMStream;

/* API */ 
AMSFS_PROTECTED TFSSLIMStream FSSLIMStream_New(slim_int in_desc, slim_int in_mode);

#endif /* !FSSLIMSTREAM_H */
