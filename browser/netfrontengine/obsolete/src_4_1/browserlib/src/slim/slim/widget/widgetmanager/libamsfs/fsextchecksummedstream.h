/* 
 * fsextchecksummedstream.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSEXTCHECKSUMMEDSTREAM_H
#define FSEXTCHECKSUMMEDSTREAM_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>

#define AMSFS_CRC32_CHECKSUM_SIZE 4 /* Size of checksum(CRC32) */

/* TFSExtChecksummedStream Class Instance */
typedef struct iTFSExtChecksummedStream_ **TFSExtChecksummedStream;

/* API */ 
AMSFS_PROTECTED TFSExtChecksummedStream FSExtChecksummedStream_New(
	TFSStream in_stream,
	TFSExtChecksum in_checksum,
	TString in_filename,
	slim_int in_filesize
);

#endif /* !FSEXTCHECKSUMMEDSTREAM_H */
