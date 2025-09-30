/*
 * fsserializedstream_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
 
#if !defined FSSERIALIZEDSTREAM_P_H
#define FSSERIALIZEDSTREAM_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsstream_p.h>
#include <slim/widget/widgetmanager/libamsfs/fsserializedstream.h>

#define TFSSerializedStream_Lock(h) ((iTFSSerializedStream *)fs_handle_lock((slim_handle)(h)))
#define TFSSerializedStream_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSSerializedStream_Locate(h) ((iTFSSerializedStream *)fs_handle_locate((slim_handle)(h)))
#define TFSSerializedStream_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

typedef struct iTFSSerializedStream_ {
	iTFSStream fBase;
	TFSStream fTransfer;
} iTFSSerializedStream;

#endif /* !FSSERIALIZEDSTREAM_P_H */
