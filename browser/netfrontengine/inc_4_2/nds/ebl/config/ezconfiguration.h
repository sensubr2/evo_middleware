/*
	ezconfiguration.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef EZFRONT_CONFIG_H
#define EZFRONT_CONFIG_H

#include <slim/config/config.h>

/* #define EZB_USE_CUSTOM_FOCUSHANDLER */
#define EZB_USE_MULTIPLE_THREADS

#define EZB_USE_BOOKMARK_MANAGER
#ifndef STB_PATCHES_138
/* #define EZB_USE_HISTORY_MANAGER */
#else
#define EZB_USE_HISTORY_MANAGER
#endif /* STB_PATCHES_138 */
#define EZB_USE_SECUREFILE_MANAGER
#define EZB_USE_SETTINGS_MANAGER
#define EZB_USE_FILE_UPLOAD
#define EZB_USE_COOKIE_MANAGER

#ifdef SLIM_CONFIG_USE_WEBDATA_MANAGER
#define EZB_USE_WEBDATA_MANAGER
#endif

#define EZB_USE_DOWNLOADER
#define EZB_USE_SCHEMEMANAGER
#define EZB_USE_CERTIFICATE_MANAGER
#ifdef SLIM_CONFIG_USE_WML
#define EZB_USE_WML
#endif

#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
/*#define EZB_USE_EVENTLISTENER*/
#endif

#define EZB_USE_PLATFORM_EDITOR

/* #define EBL_USE_SKINCONVERTER */

#define EZB_LOAD_INI_FILE_AUTOMATICALLY
#define EZB_SAVE_INI_FILE_AUTOMATICALLY

#define EZBFRONT_CONFIG_PANE_USE_HSCROLLBAR
#define EZBFRONT_CONFIG_PANE_USE_VSCROLLBAR

#define EZB_USE_AUTH_SPLIT_IN_URL

#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
#define EZB_USE_DRAWATONCE
#endif

#ifdef SLIM_CONFIG_USE_JAVASCRIPT_EXT
/* #define EZB_USE_JAVASCRIPT_EXT */
#endif

#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
#define EZB_USE_ARGB4444_PIXELMAP_CLASS
#endif

#endif
