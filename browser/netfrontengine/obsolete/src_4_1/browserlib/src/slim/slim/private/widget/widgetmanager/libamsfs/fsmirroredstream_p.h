/*
 * fsmirroredstream_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSMIRROREDSTREAM_P_H
#define FSMIRROREDSTREAM_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsstream_p.h>
#include <slim/widget/widgetmanager/libamsfs/fsmirroredstream.h>

#define TFSMirroredStream_Lock(h)     ((iTFSMirroredStream *)fs_handle_lock((slim_handle)(h)))
#define TFSMirroredStream_Unlock(h)   (fs_handle_unlock((slim_handle)(h)))
#define TFSMirroredStream_Locate(h)   ((iTFSMirroredStream *)fs_handle_locate((slim_handle)(h)))
#define TFSMirroredStream_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

/* The mirroring class for stream */
typedef struct iTFSMirroredStream_ {
	iTFSStream fBase;		/* Base class */
	TFSStream  fTransfer;	/* Transfer class */
	TFSStream  fClone;		/* Transfer class for clone */
	TFSStream  fReadStream;	/* Current stream */
	TFSStream  fSubStream;	/* Sub stream */
	slim_int   fReadLength;	/* Length in which file is read */
} iTFSMirroredStream;

#endif /* !FSMIRROREDSTREAM_P_H */
