/*
 * fsslimfile_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSSLIMFILE_P_H
#define FSSLIMFILE_P_H

#include <slim/private/widget/widgetmanager/libamsfs/fsfile_p.h>
#include <slim/widget/widgetmanager/libamsfs/fsslimfile.h>

#define TFSSLIMFile_Lock(h) ((iTFSSLIMFile *)fs_handle_lock((slim_handle)(h)))
#define TFSSLIMFile_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSSLIMFile_Locate(h) ((iTFSSLIMFile *)fs_handle_locate((slim_handle)(h)))
#define TFSSLIMFile_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))

typedef struct iTFSSLIMFile_ {
	iTFSFile fBase;
	TString fBaseDir;
	TString fBasePrefix;
	TString fFilepath;
} iTFSSLIMFile;

#endif /* !FSSLIMFILE_P_H */
