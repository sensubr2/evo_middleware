/*
 * fsfile_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSFILE_P_H
#define FSFILE_P_H

#include <slim/widget/widgetmanager/libamsfs/fsfile.h>

#define TFSFile_Lock(h)     ((iTFSFile *)fs_handle_lock((slim_handle)(h)))
#define TFSFile_Unlock(h)   (fs_handle_unlock((slim_handle)(h)))
#define TFSFile_Locate(h)   ((iTFSFile *)fs_handle_locate((slim_handle)(h)))
#define TFSFile_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

/* Virtual function table */
typedef struct TFSFileVFuncTbl_ {
	void     (*fFinalize)(TFSFile self);					/* TFSFile_Finalize() */
	slim_int (*fSetFileName)(TFSFile self,
							 const slim_char *in_filename);	/* TFSFile_SetFileName() */
	slim_int (*fExist)(TFSFile self);						/* TFSFile_Exist() */
	slim_int (*fOpen)(TFSFile self,
					  slim_int in_mode,
					  TFSStream *out_stream);				/* TFSFile_Open() */
	slim_int (*fSize)(TFSFile self);						/* TFSFile_Size() */
	slim_int (*fDeleteFile)(TFSFile self);					/* TFSFile_DeleteFile() */
	TFSFile  (*fClone)(TFSFile self);						/* TFSFile_Clone() */
} TFSFileVFuncTbl;

/* The abstract base class for file */
typedef struct iTFSFile_ {
	TFSFileVFuncTbl fVTable;	/* Virtual function table */
	slim_int        fClsID;		/* File Class ID */
} iTFSFile;

#define FSFILE_ASSERT_CLASS_ID(self, in_clsid) \
{	iTFSFile *iself; \
	slim_int ClsID; \
	iself = (iTFSFile *)fs_handle_locate((slim_handle)(self)); \
	ClsID = iself->fClsID; \
	fs_handle_unlocate((slim_handle)(self)); \
	SLIM_ASSERT(ClsID == (in_clsid)); \
}

#endif /* !FSFILE_P_H */
