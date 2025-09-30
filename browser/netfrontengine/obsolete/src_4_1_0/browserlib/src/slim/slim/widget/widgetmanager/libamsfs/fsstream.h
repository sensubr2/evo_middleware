/*
 * fsstream.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSSTREAM_H
#define FSSTREAM_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>

/* The abstract base class for stream */
typedef struct iTFSStream_ **TFSStream;

/* Public function */
AMSFS_API slim_int TFSStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len);
AMSFS_API slim_int TFSStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin);
AMSFS_API slim_int TFSStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len);
AMSFS_API slim_int TFSStream_Close(TFSStream self);
AMSFS_API void     TFSStream_Delete(TFSStream self);

#endif /* !FSSTREAM_H */
