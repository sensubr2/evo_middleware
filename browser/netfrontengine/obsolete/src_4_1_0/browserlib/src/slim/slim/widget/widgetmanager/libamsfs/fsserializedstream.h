/*
 * fsserializedstream.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSSERIALIZEDSTREAM_H
#define FSSERIALIZEDSTREAM_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>

typedef struct iTFSSerializedStream_ **TFSSerializedStream;

AMSFS_API TFSSerializedStream FSSerializedStream_New(TFSStream in_stream);
AMSFS_API slim_int TFSSerializedStream_ReadInt32(TFSSerializedStream self, slim_int *out_value);
AMSFS_API slim_int TFSSerializedStream_ReadNewTS(TFSSerializedStream self, TString *out_value);
AMSFS_API slim_int TFSSerializedStream_WriteInt32(TFSSerializedStream self, slim_int in_value);
AMSFS_API slim_int TFSSerializedStream_WriteTS(TFSSerializedStream self, TString in_value);

#endif /* !FSSERIALIZEDSTREAM_H */
