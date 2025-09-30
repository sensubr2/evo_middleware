/*
 * wmconfig.h
 * Copyright (C) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined WMCONFIG_H
#define WMCONFIG_H

#include <slim/libcore.h>
#include <slim/widget/widgetmanager/libwidgetmgr/wm_storage.h>

SLIM_BEGIN_C_LINKAGE

/* Storage config */

#define WM_CONFIG_STORAGE_BASEPREFIX		SLIM_T("wm")
#ifdef SLIM_CONFIG_WM_STORAGE_MAX_APP_COUNT
#define WM_CONFIG_STORAGE_MAX_APP_COUNT SLIM_CONFIG_WM_STORAGE_MAX_APP_COUNT
#else /* SLIM_CONFIG_WM_STORAGE_MAX_APP_COUNT */
#define WM_CONFIG_STORAGE_MAX_APP_COUNT		100
#endif /* SLIM_CONFIG_WM_STORAGE_MAX_APP_COUNT */
#define WM_CONFIG_STORAGE_MAX_DIR_COUNT		1
#define WM_CONFIG_STORAGE_MAX_APPNAME_LEN	64
#define WM_CONFIG_STORAGE_MAX_DIRNAME_LEN	64

void WMUtil_GetStorageConfig(TWMStorageConfig *out_config);

SLIM_END_C_LINKAGE

#endif /* !WMCONFIG_H */
