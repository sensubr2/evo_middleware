/*
	eblconfig.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef EBL_CONFIG_H
#define EBL_CONFIG_H

#include <slim/config/config.h>

#ifdef STB_PATCHES_106
#define EBL_USE_CUSTOM_FOCUSHANDLER
#endif

#define EBL_USE_MULTIPLE_THREADS

#define EBL_USE_HBBTV_LATE_OBJECT_RELEASE

/*#define EZB_DISABLE_SCROLLING */
#define EBL_USE_BOOKMARK_MANAGER
#define EBL_USE_SECUREFILE_MANAGER
#define EBL_USE_SETTINGS_MANAGER
#define EBL_USE_FILE_UPLOAD
#define EBL_USE_COOKIE_MANAGER

#ifdef SLIM_CONFIG_USE_WEBDATA_MANAGER
#define EBL_USE_WEBDATA_MANAGER
#endif

#define EBL_USE_DOWNLOADER
#define EBL_USE_SCHEMEMANAGER

/*
	W3C requirement:
	Fix for XML parsing when reading sizes with non-digit characters after digit characters.
*/
#define EBL_PATCHES_BUG1437
#define EBL_USE_CERTIFICATE_MANAGER
#ifdef SLIM_CONFIG_USE_WML
#define EBL_USE_WML
#endif

#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
/* #define EBL_USE_EVENTLISTENER */
#endif

#define EBL_USE_PLATFORM_EDITOR

/* #define EBL_USE_SKINCONVERTER */

/*#define EBL_LOAD_INI_FILE_AUTOMATICALLY*/
/*#define EBL_SAVE_INI_FILE_AUTOMATICALLY*/

#define EBL_USE_AUTH_SPLIT_IN_URL

#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
#define EBL_USE_DRAWATONCE
#endif

/* use plate zoom */
#ifdef SLIM_CONFIG_USE_PLATE
#define EBL_USE_PLATE_ZOOM
#endif

#ifdef SLIM_CONFIG_USE_JAVASCRIPT_EXT
/* #define EBL_USE_JAVASCRIPT_EXT */
#endif

#ifdef ASE_SLIM_CONFIG_USE_ARGB4444_PIXELMAP_CLASS
#define EBL_USE_ARGB4444_PIXELMAP_CLASS
#endif

#define EBL_USE_TRANSPARENT_BACKGROUND
/*	The complete API of EBL has changed. But it is possible to use the old
	signatures by using a compatibility layer. */
/* #define EBL_USE_OLD_API */
#define EBL_USE_EVENTLISTENER
#define EBL_PATCHES_Bug902
#define EBL_PATCHES_Bug722
#define EBL_PATCHES_Bug912
/*
	W3C requirement:
	Fix for XML parsing when reading sizes with non-digit characters after digit characters.
*/
#define EBL_PATCHES_BUG1437

#ifndef MEMORY_CRISIS_STB_PATCHES
#define EBL_OUTPUT
#endif

/*Arabic font*/
#define EBL_ARABIC_FONT

/* iplayer */
#ifdef SLIM_CONFIG_WEB_MODE_IPLAYER
#define EBL_WEB_MODE_IPLAYER
#endif

#define EBL_USE_MEDIAPLAYER_MANAGER

#endif /*EBL_CONFIG_H*/
