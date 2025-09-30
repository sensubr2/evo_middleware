/*
 * wmconfig.c
 * Copyright (C) 2007 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO., LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/widget/widgetmanager/libwidgetmgr/wmconfig.h>
#include <slim/widget/widgetmanager/libwidgetmgr/widgetmgr_lib_peer.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/*
 * @brief Set configuration to TWMStorageConfig struct.
 *
 * This function calls wmlibGetInitConfigPeer().
 */
void
WMUtil_GetStorageConfig(TWMStorageConfig *out_config)
{
	TWMLibInitConfig ini_config;

	SLIM_ASSERT(out_config);

	wmlibGetInitConfigPeer(&ini_config);

	out_config->fBaseDir = ini_config.fRootDir;
	out_config->fSystemDir = ini_config.fSystemRootDir;
	out_config->fBasePrefix = WM_CONFIG_STORAGE_BASEPREFIX;
	out_config->fMaxAppCount = WM_CONFIG_STORAGE_MAX_APP_COUNT;
	out_config->fMaxFolderCount = WM_CONFIG_STORAGE_MAX_DIR_COUNT;
	out_config->fMaxAppNameLen = WM_CONFIG_STORAGE_MAX_APPNAME_LEN;
	out_config->fMaxFolderNameLen = WM_CONFIG_STORAGE_MAX_DIRNAME_LEN;	
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */
