/*
 * fstream_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSSTREAM_P_H
#define FSSTREAM_P_H

#include <slim/widget/widgetmanager/libamsfs/fsstream.h>

#define TFSStream_Lock(h)     ((iTFSStream *)fs_handle_lock((slim_handle)(h)))
#define TFSStream_Unlock(h)   (fs_handle_unlock((slim_handle)(h)))
#define TFSStream_Locate(h)   ((iTFSStream *)fs_handle_locate((slim_handle)(h)))
#define TFSStream_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

/* Virtual function table */
typedef struct TFSStreamVFuncTbl_ {
	void     (*fFinalize)(TFSStream self);	/* TFSStream_Finalize() */
	slim_int (*fRead)(TFSStream self,
					  slim_byte *out_buf,
					  slim_int in_len);		/* TFSStream_Read() */
	slim_int (*fSeek)(TFSStream self,
					  slim_int in_offset,
					  slim_int in_origin);	/* TFSStream_Seek() */
	slim_int (*fWrite)(TFSStream self,
					   slim_byte *in_buf,
					   slim_int in_len);	/* TFSStream_Write() */
	slim_int (*fClose)(TFSStream self);		/* TFSStream_Close() */
} TFSStreamVFuncTbl;

/* The abstract base class for stream */
typedef struct iTFSStream_ {
	TFSStreamVFuncTbl fVTable;	/* Virtual function table */
	slim_int          fClsID;	/* File Class ID */
	slim_int          fMode;	/* File Access Mode */
} iTFSStream;

#define FSSTREAM_ASSERT_CLASS_ID(self, in_clsid) \
{	iTFSStream *iself; \
	slim_int ClsID; \
	iself = (iTFSStream *)fs_handle_locate((slim_handle)(self)); \
	ClsID = iself->fClsID; \
	fs_handle_unlocate((slim_handle)(self)); \
	SLIM_ASSERT(ClsID == (in_clsid)); \
}

#endif /* !FSSTREAM_P_H */
