/*
 * fsextchecksummedstream_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSEXTCHECKSUMMEDSTREAM_P_H
#define FSEXTCHECKSUMMEDSTREAM_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsstream_p.h>
#include <slim/widget/widgetmanager/libamsfs/fsextchecksum.h>
#include <slim/widget/widgetmanager/libamsfs/fsextchecksummedstream.h>

#define TFSExtChecksummedStream_Lock(h) ((iTFSExtChecksummedStream *)fs_handle_lock((slim_handle)(h)))
#define TFSExtChecksummedStream_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSExtChecksummedStream_Locate(h) ((iTFSExtChecksummedStream *)fs_handle_locate((slim_handle)(h)))
#define TFSExtChecksummedStream_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

typedef struct iTFSExtChecksummedStream_ {
	iTFSStream fBase;
	TFSStream fTransfer;
	TFSExtChecksum fChecksum;
	TString fFileName;
	slim_word fChecksumVal;
	slim_int fFileSize;
	slim_int fReadSize;
} iTFSExtChecksummedStream;

#endif /* !FSEXTCHECKSUMMEDSTREAM_P_H */
