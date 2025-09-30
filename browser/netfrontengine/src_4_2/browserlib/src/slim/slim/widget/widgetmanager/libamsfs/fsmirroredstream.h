/*
 * fsmirroredstream.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSMIRROREDSTREAM_H
#define FSMIRROREDSTREAM_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>
#include <slim/widget/widgetmanager/libamsfs/fsstream.h>

/* The mirroring class for stream */
typedef struct iTFSMirroredStream_ **TFSMirroredStream;

/* Public function */
AMSFS_PROTECTED TFSMirroredStream
FSMirroredStream_New(TFSStream in_stream1, TFSStream in_stream2, slim_int in_mode);

#endif /* !FSMIRROREDSTREAM_H */
