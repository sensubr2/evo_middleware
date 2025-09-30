/*
 * jamdownloaderlib_p.h
 * Copyright (C) 2006-2007 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined JAMDOWNLOADERLIB_P_H
#define JAMDOWNLOADERLIB_P_H

#include <slim/private/widget/widgetmanager/libwidgetmgr/jamdownloaderlib.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/appjam_p.h>

SLIM_BEGIN_C_LINKAGE


#define TJamDownloaderLib_Lock(h) ((iTJamDownloaderLib *)appjam_handle_lock((slim_handle)(h)))
#define TJamDownloaderLib_Unlock(h) (appjam_handle_unlock((slim_handle)(h)))
#define TJamDownloaderLib_Locate(h) ((iTJamDownloaderLib *)appjam_handle_locate((slim_handle)(h)))
#define TJamDownloaderLib_Unlocate(h) (appjam_handle_unlocate((slim_handle)(h)))

typedef struct iTJamDownloaderLib_{
	slim_opaque fContext;

	TWMNet fWMNet;
	TWMNetClass *fWMNetClass;

	slim_int fSize;
	
	slim_char *fUrl;
	slim_int fUrlLen;
	TJamDownloaderLib_NotifyProc fNotifyProc;

	slim_int fStatusCode;
	slim_int fResult;
	
	slim_int fState;

	

}iTJamDownloaderLib;

SLIM_END_C_LINKAGE

#endif /* JAMDOWNLOADERLIB_P_H */
