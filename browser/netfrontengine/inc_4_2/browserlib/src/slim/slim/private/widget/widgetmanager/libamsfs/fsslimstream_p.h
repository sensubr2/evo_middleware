/*
 * fsslimstream_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSSLIMSTREAM_P_H
#define FSSLIMSTREAM_P_H


#include <slim/widget/widgetmanager/libamsfs/fsslimstream.h>
#include <slim/private/widget/widgetmanager/libamsfs/fsstream_p.h>

#define TFSSLIMStream_Lock(h) ((iTFSSLIMStream *)(fs_handle_lock((slim_handle)(h))))
#define TFSSLIMStream_Unlock(h) (fs_handle_unlock((slim_handle)(h)))

/**
 * slimFileOpenPeer returns a negative value except -1
 * as a valid file descriptor 
 * as of SLIM Peer API Specification rev. 6.0
 */
#if SLIM_VERSION_MAJOR == (3) && SLIM_VERSION_MINOR <= (3)
#define IS_INVALID_DESC(h) (h < 0)
#elif SLIM_VERSION_MAJOR == (4) || SLIM_VERSION_MAJOR == (3) && SLIM_VERSION_MINOR >= (4)
#define IS_INVALID_DESC(h) (h == -1)
#else
#error "amsfs: not supported NF version"
#endif 

typedef struct iTFSSLIMStream_ {
	iTFSStream fBase;
	slim_int fDesc;
} iTFSSLIMStream;

#endif /* !FSSLIMSTREAM_P_H */
