/*
 * wm_volatileappdata_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_VOLATILEAPPDATA_P_H
#define WM_VOLATILEAPPDATA_P_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_appdata_p.h>

SLIM_BEGIN_C_LINKAGE

#define TWMVolatileAppData_Lock(h) ((iTWMVolatileAppData *)wm_handle_lock((slim_handle)(h)))
#define TWMVolatileAppData_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMVolatileAppData_Locate(h) ((iTWMVolatileAppData *)wm_handle_locate((slim_handle)(h)))
#define TWMVolatileAppData_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))

/* TWMVolatileAppData class */
struct iTWMVolatileAppData_ {
	iTWMAppData fBase;
	slim_char       *fPackageChkResult;
	slim_char       *fWDFChkResult;

};
typedef struct iTWMVolatileAppData_ iTWMVolatileAppData;
typedef struct iTWMVolatileAppData_ **TWMVolatileAppData;

/* Protected functions */
WM_PROTECTED void TWMVolatileAppData_Initialize(TWMVolatileAppData self);

SLIM_END_C_LINKAGE

#endif /* !WM_VOLATILEAPPDATA_P_H */
