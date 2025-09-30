/*
 * fstransactedfile_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSTRANSACTEDFILE_P_H
#define FSTRANSACTEDFILE_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsslimfile_p.h>
#include <slim/widget/widgetmanager/libamsfs/fstransactedfile.h>
#include <slim/widget/widgetmanager/libamsfs/fstransaction.h>

#define TFSTransactedFile_Lock(h) ((iTFSTransactedFile *)(fs_handle_lock((slim_handle)(h))))
#define TFSTransactedFile_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSTransactedFile_Locate(h) ((iTFSTransactedFile *)(fs_handle_locate((slim_handle)(h))))
#define TFSTransactedFile_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

typedef struct iTFSTransactedFile_ {
	iTFSFile  fBase;
	TFSFile   fOldFile;
	TFSFile   fNewFile;
	TString   fFileName;
	TString   fOldFileName;
	TString   fNewFileName;
	TFSTransaction fTransaction;
	slim_int  fParam;
} iTFSTransactedFile;

#define FSTRANSACTEDFILE_ASSERT_TRANSACTION(self) \
{	iTFSTransactedFile *iself;  \
	TFSTransaction  tra;  \
	iself = TFSTransactedFile_Locate(self);  \
	tra = iself->fTransaction; \
	TFSTransactedFile_Unlocate(self);  \
	SLIM_ASSERT(tra != slim_nil);  \
}

#endif /* !FSTRANSACTEDFILE_P_H */
