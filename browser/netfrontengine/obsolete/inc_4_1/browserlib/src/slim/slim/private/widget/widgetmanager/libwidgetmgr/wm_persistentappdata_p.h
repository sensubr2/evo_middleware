/*
 * wm_persistentappdata_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WM_PERSISTENTAPPDATA_P_H
#define WM_PERSISTENTAPPDATA_P_H

#include <slim/widget/widgetmanager/libwidgetmgr/wm.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_storage_p.h>
#include <slim/private/widget/widgetmanager/libwidgetmgr/wm_appdata_p.h>

SLIM_BEGIN_C_LINKAGE

#define TWMPersistentAppData_Lock(h) ((iTWMPersistentAppData *)wm_handle_lock((slim_handle)(h)))
#define TWMPersistentAppData_Unlock(h) (wm_handle_unlock((slim_handle)(h)))
#define TWMPersistentAppData_Locate(h) ((iTWMPersistentAppData *)wm_handle_locate((slim_handle)(h)))
#define TWMPersistentAppData_Unlocate(h) (wm_handle_unlocate((slim_handle)(h)))

/* TWMVolatileAppData class */
struct iTWMPersistentAppData_ {
	iTWMAppData fBase;
	TWMStorage fStorage;
	TWMStorageNode fNode;
};
typedef struct iTWMPersistentAppData_ iTWMPersistentAppData;
typedef struct iTWMPersistentAppData_ **TWMPersistentAppData;

/* Protected functions */
WM_PROTECTED TWMAppData WMPersistentAppData_New(TWMStorage in_storage, TWMStorageNode in_node);
WM_PROTECTED TWMAppData WMPersistentAppData_NewByNodeID(TWMStorage in_storage, slim_int  in_node_id);

SLIM_END_C_LINKAGE

#endif /* !WM_PERSISTENTAPPDATA_P_H */
