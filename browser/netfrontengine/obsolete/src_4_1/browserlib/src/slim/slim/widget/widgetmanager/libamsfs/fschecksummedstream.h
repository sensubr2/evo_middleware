/* 
 * fschecksummedstream.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSCHECKSUMMEDSTREAM_H
#define FSCHECKSUMMEDSTREAM_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>

#define AMSFS_CRC16_CHECKSUM_SIZE 2 /* Size of checksum(CRC16) */

/* TFSChecksummedStream Class Instance */
typedef struct iTFSChecksummedStream_ **TFSChecksummedStream;

/* API */ 
AMSFS_API TFSChecksummedStream FSChecksummedStream_New(TFSStream in_stream, slim_int in_block_size);

#endif /* !FSCHECKSUMMEDSTREAM_H */
