/*
 * fschecksummedstream_p.h
 * Copyright (C) 2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSCHECKSUMMEDSTREAM_P_H
#define FSCHECKSUMMEDSTREAM_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsstream_p.h>
#include <slim/widget/widgetmanager/libamsfs/fschecksummedstream.h>

#define TFSChecksummedStream_Lock(h) ((iTFSChecksummedStream *)fs_handle_lock((slim_handle)(h)))
#define TFSChecksummedStream_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSChecksummedStream_Locate(h) ((iTFSChecksummedStream *)fs_handle_locate((slim_handle)(h)))
#define TFSChecksummedStream_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

#define FSChecksummedStream_Half2Byte(b, h) \
{	(b)[0] = (slim_byte)((h) >> 8); \
	(b)[1] = (slim_byte)((h) & 0xff); \
}
#define FSChecksummedStream_Byte2Half(b) (((b)[0] << 8) & 0xff00 | (b)[1])

typedef struct iTFSChecksummedStream_ {
	iTFSStream fBase;
	TFSStream fTransfer;
	slim_int fBlockSize;
	slim_handle fChecksumBuf;
	slim_int fCurrentPos;
	slim_int fReadBlockNum;
	slim_int fChecksumDataLen;
	slim_int fRealBlockNum;
	slim_int fFileSize;
} iTFSChecksummedStream;

#endif /* !FSCHECKSUMMEDFILE_P_H */
