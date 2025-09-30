/*
	uiconfig.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef INCLUDE_UICONFIG_H
#define INCLUDE_UICONFIG_H

#include <slim/config/config.h>

#define WIN_USE_CONFIGURABLE_SCREEN_SIZE
/* #define WIN_USE_CONFIGURABLE_FONTS */

#ifdef _DEBUG
#define WIN_USE_DEBUG_TOOLKIT
#include "ui/config/dpconfig.h"
/*#define _WIN_USE_MEM_LEAK_CHK*/
#endif

#ifdef WIN_USE_DEBUG_TOOLKIT
/* #define WIN_USE_DEBUG_BAR */
#ifndef SLIM_CONFIG_MEMORY_ALTERNATIVE
#define WIN_USE_DEBUG_MEMORY
#endif
#define WIN_USE_DEBUG_HTTP
#define WIN_USE_DEBUG_SSL
#define WIN_USE_DEBUG_HTTPAUTH
#define WIN_USE_DEBUG_HTTPCACHE
#define WIN_USE_DEBUG_HTTPCOOKIE
#define WIN_USE_DEBUG_CSS
#define WIN_USE_DEBUG_HISTORY
#define WIN_USE_DEBUG_DOM
#define WIN_USE_DEBUG_JS
#endif

//#define WIN_USE_CUSTOM_PANEL

#endif
