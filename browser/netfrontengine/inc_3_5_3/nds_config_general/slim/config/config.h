/*
	config.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CONFIG_H
#define SLIM_CONFIG_H

#include <slim/config/nds_config.h>


#ifdef WIN32
/*
	4127: conditional expression is constant
	4699: Note: pre-compiled header usage information message
	4705: statement has no effect
	4100: 'identifier' : unreferenced formal parameter
	4701: local variable 'name' may be used without having been initialized
	4206: nonstandard extension used : translation unit is empty
*/
#pragma warning(disable:4127 4699 4705 4100 4018 4701 4206 4786)
#endif

/*
	SLIM_CONFIG_CC_32BIT
		Define if int is 32 bit long and short is 16 bit long on your compiler.
*/
#define SLIM_CONFIG_CC_32BIT

/* #define SLIM_CONFIG_CC_X86 */
/* #define SLIM_CONFIG_CC_SH_BE */
/* #define SLIM_CONFIG_CC_ARM_LE */
/* #define SLIM_CONFIG_CC_ARM_BE */

#include <slim/config/stb_patches.h>
#include <slim/config/ccconfig.h>

/* NOTE: DO NOT use #undef for disabling any configuration macro.
 * Because some configuration macros may be defined as a compiler option.
 */


/* color */
#define SLIM_CONFIG_COLOR_RGB
/* #define SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT */
#define SLIM_CONFIG_COLOR_ALPHA_OPAQUE


/*
 * focus highlighting
 */

/* #define CUSTOM_FOCUS_BACKGROUND_COLOR	0xFF0000FF */
/* #define CUSTOM_FOCUS_TEXT_COLOR			0xFFFFFFFF */

/*
 * debug
 */
#ifdef _DEBUG
#define SLIM_CONFIG_DEBUG
#endif

/*
 * memory debug
 */
#ifdef _DEBUG
/* #define SLIM_CONFIG_MEMORY_DEBUG
#define SLIM_CONFIG_MEMNODE_DEBUG
#define SLIM_CONFIG_MEMORY_CHECKOW_DEBUG */
#endif

/* Enable logging also in release library */
#ifdef LOGGING_ON
#define SLIM_CONFIG_LOG_IN_RELEASE
#endif

/*
 * debug log
 */
#if (defined _DEBUG && defined LOGGING_ON) || defined SLIM_CONFIG_LOG_IN_RELEASE
#ifdef STB_PATCHES_146
#define SLIM_CONFIG_DEBUG_LOG
#else
/* #define SLIM_CONFIG_DEBUG_LOG */
#endif /* STB_PATCHES_146 */
#endif

/*
 * other config
 */
#define SLIM_CONFIG_MORESPEED
#define SLIM_CONFIG_NOMULTITHREAD
	/* Do not undefine this configuration. Multi-threading will be supported some time or other */

/* #define SLIM_CONFIG_MEMORY_ALTERNATIVE */ /*Do not define this here it will be defined in the makefile*/
/* #define SLIM_CONFIG_MEMORY_PROTECT_DEBUG */ /* add slim_memory_protect.c to makefile */

/* modules */
/* #define SLIM_CONFIG_MOD_MEMORY */ /*Do not define this here it will be defined in the makefile*/

/*
 * value limit
 */
#ifndef SLIM_CONFIG_WWW_VALUE_MAX
#define SLIM_CONFIG_WWW_VALUE_MAX SLIM_INT_MAX
#endif
#ifndef SLIM_CONFIG_WWW_VALUE_MIN
#define SLIM_CONFIG_WWW_VALUE_MIN SLIM_INT_MIN
#endif

/*
 * log output
 */
#if defined _DEBUG || defined SLIM_CONFIG_HTTP_INFO
/* #define SLIM_CONFIG_HTTP_STREAM_DEBUG */
#endif
#ifdef _DEBUG
#define SLIM_CONFIG_SSL_DEBUG
#define SLIM_CONFIG_TICKCOUNT_DEBUG
#endif

/* FixedString */
/* #define SLIM_CONFIG_FIXEDSTRING_REPLACE_STRING */

/*                 */
/* behavior config */
/*                 */

/* Peer */
#define SLIM_CONFIG_ENABLE_FILESYSTEM_PEER
/*#define SLIM_CONFIG_USE_ALT_MEMORY_PEER*/ /*Do not define this here it will be defined in the makefile*/

/* I18N */
/* if you want to be disable specific languages, please comment out */
/* #define SLIM_CONFIG_USE_JAPANESE */
/* #define SLIM_CONFIG_USE_KOREAN */
/* #define SLIM_CONFIG_USE_SIMPLIFIED_CHINESE */
/* #define SLIM_CONFIG_USE_TRADITIONAL_CHINESE */
/* #define SLIM_CONFIG_USE_BALTIC */
/* #define SLIM_CONFIG_USE_CENTRAL_EUROPEAN */
/* #define SLIM_CONFIG_USE_CYRILLIC */
/* #define SLIM_CONFIG_USE_GREEK */
/* #define SLIM_CONFIG_USE_NORDIC */
/* #define SLIM_CONFIG_USE_SOUTH_EUROPEAN */
/* #define SLIM_CONFIG_USE_THAI */
/* #define SLIM_CONFIG_USE_TURKISH */
/* #define SLIM_CONFIG_USE_ARABIC */
/* #define SLIM_CONFIG_USE_HEBREW */
#define SLIM_CONFIG_USE_VIETNAMESE


/* for compatibility and convenience */
/* #define SLIM_CONFIG_DISABLE_CJK */

/* if you want to use UTF-8 as architecture charset of all languages */
#define SLIM_CONFIG_ARCHCHARSET_UTF_8
/* #define SLIM_CONFIG_COMPAT_ARCHCHARSET */

/* R to L */
/* #define SLIM_CONFIG_USE_RTL */
/* #define SLIM_CONFIG_USE_BIDI */
/* #define SLIM_CONFIG_BIDI_PEER_CHARSET	SLIM_CHARSET_UCS_2BE */

/* font */
#define SLIM_CONFIG_FONTFAMILY_IGNORECASE

/* Unicode Case Mapping */
#define SLIM_CONFIG_USE_UNICODE_CASE_MAPPING


/* DNS */
#define SLIM_CONFIG_USE_DNS
/* #define SLIM_CONFIG_USE_DNSPEER */

/* Server Peer */
#define SLIM_CONFIG_USE_TCP_SERVER

/* HTTP */
#define SLIM_CONFIG_USE_HTTP
#define SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
#define SLIM_CONFIG_USE_L2CACHE

/* SSL */
#define SLIM_CONFIG_USE_SSL

#ifdef USE_ASYNC_SOCKET
/* for extending keep-alive check interval */
#define SLIM_CONFIG_EXTEND_KEEPALIVE_CHECK_INTERVAL
#endif /* USE_ASYNC_SOCKET */

/* CE-HTML */
#define SLIM_CONFIG_CEA_2014_A_EXTENSION /*Do not define this here it will be defined in the makefile*/

/* HbbTV */
#define SLIM_CONFIG_USE_HBBTV /*Do not define this here it will be defined in the makefile*/

/* datap */
#define SLIM_CONFIG_USE_DATAP

/* CSS */
#define SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
#define SLIM_CONFIG_CSS_LEVEL_2
#define SLIM_CONFIG_CSS_NOSUPPORT_FONT_FACE
#define SLIM_CONFIG_CSS_LEVEL_3
#define SLIM_CONFIG_CSS_LEVEL_3_OPACITY
#define SLIM_CONFIG_USE_COMPUTEDSTYLE

/* NSPlug-in */
#define SLIM_CONFIG_USE_NSPLUGIN
/* Make Plugin Window focusable depending on object/embed attribute tabbable */
#define SLIM_CONFIG_USE_CUSTOM_PLUGINFH
#ifdef SLIM_CONFIG_USE_CUSTOM_PLUGINFH
/* Make Plugin Window focusable only depending on customer's defined object tag parsing rules */
#define SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES
#endif

/* DOM */
#define SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_DOM
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPCODENAME		SLIM_T("Mozilla")
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPNAME			SLIM_T("ACCESS NetFront")
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPVERSION		SLIM_T("3.5")
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_APPMINORVERSION	SLIM_T("") */
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_OSCPU			SLIM_T("Windows NT 5.1") */
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_CPUCLASS			SLIM_T("x86") */
#define SLIM_CONFIG_DOM0_NAVIGATOR_PLATFORM			SLIM_T("Linux")
#define SLIM_CONFIG_DOM0_NAVIGATOR_LANGUAGE			SLIM_T("en")
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_BROWSERLANGUAGE	SLIM_T("en") */
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_SYSTEMLANGUAGE	SLIM_T("en") */
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_USERLANGUAGE		SLIM_T("en") */
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_VENDOR			SLIM_T("ACCESS") */
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_VENDORSUB		SLIM_T("") */
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_PRODUCT			SLIM_T("NetFront") */
/* #define SLIM_CONFIG_DOM0_NAVIGATOR_PRODUCTSUB		SLIM_T("") */
#endif

/* Crypto Object */
/* #define SLIM_CONFIG_USE_DOM_CRYPTO */

/* External Object */
#define SLIM_CONFIG_USE_DOM_EXTERNAL

/* JavaScript */
#if defined _DEBUG || defined SLIM_CONFIG_JS_INFO
/*#define SLIM_CONFIG_JS_DEBUG */
/*#define STB_JS_DEBUG_MSG_IN_EBLLIB*/
#endif

/* for reduce memory consumption */
/* #define SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT */
/* for external dtoi() implementation */
/* #define SLIM_CONFIG_JS_USE_EXTERNAL_DTOI */
/* UserScript */
#define SLIM_CONFIG_USE_USERSCRIPT


/* Markup language */
/* #define SLIM_CONFIG_USE_RSS */
/* #define SLIM_CONFIG_USE_ATOM */
/* #define SLIM_CONFIG_USE_WML */
/* #define SLIM_CONFIG_USE_SMIL */
/* #define SLIM_CONFIG_USE_SVG */
#define SLIM_CONFIG_USE_XML_WRITER
#define SLIM_CONFIG_USE_TINYHTML
/* #define SLIM_CONFIG_USE_WMLSCRIPT */

/* SVG configs  */
/* #define SLIM_CONFIG_SVG_USE_DOM */
/* #define SLIM_CONFIG_SVG_USE_DOM_INTERFACE */
/* #define SLIM_CONFIG_SVG_USE_CSS */
/* #define SLIM_CONFIG_SVG_USE_RGB32 */
/* #define SLIM_CONFIG_SVG_USE_RGB12 */
/* #define SLIM_CONFIG_SVG_USE_RGB16 */
/* #define SLIM_CONFIG_SVG_USE_ARGB16 */
/* #define SLIM_CONFIG_SVG_USE_SPECIAL16 */

/* PictP */
#define SLIM_CONFIG_USE_PICTP

/* Media Scheme */
#define SLIM_CONFIG_USE_MEDIA_SCHEME

#ifdef SLIM_CONFIG_USE_HBBTV
/* DVB/DSMCC scheme */
#define SLIM_CONFIG_USE_DVB_SCHEME
#endif /* SLIM_CONFIG_USE_HBBTV */

/* image decoder */
#define SLIM_CONFIG_USE_GIF
#define SLIM_CONFIG_USE_JPEG
#define SLIM_CONFIG_USE_PNG
#define SLIM_CONFIG_USE_MNG
#define SLIM_CONFIG_USE_WBMP
#define SLIM_CONFIG_USE_BMP
/* #define SLIM_CONFIG_USE_ICO */
#define SLIM_CONFIG_USE_ZLIB /* PNG requires Zlib, HTTP Deflate/Gzip requires Zlib */
/* #define SLIM_CONFIG_GIF_NOINLINING */
/* #define SLIM_CONFIG_BMP_NOINLINING */

/* image encoder */
/* #define SLIM_CONFIG_USE_IMAGE_ENCODER */

/* #define SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
#undef SLIM_CONFIG_USE_PNG
#endif /*SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER*/

/* #define SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
#undef SLIM_CONFIG_USE_GIF
#endif /*SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER*/

/* #define SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
#undef SLIM_CONFIG_USE_JPEG
#undef SLIM_CONFIG_USE_MNG
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER */

 #ifdef SLIM_CONFIG_USE_IMAGE_ENCODER
 #define SLIM_CONFIG_USE_PNG_ENCODER
 #endif /* SLIM_CONFIG_USE_IMAGE_ENCODER */

/* page save */
#define SLIM_CONFIG_USE_PAGESAVE_SLIM
#define SLIM_CONFIG_USE_PAGESAVE_MHT
#define SLIM_CONFIG_USE_PAGESAVE_CACHE

/* Netscape Plug-in */
/* #define SLIM_CONFIG_NSPLUGIN_UNIX */
#ifdef SLIM_CONFIG_MEMORY_ALTERNATIVE
#ifdef SLIM_CONFIG_USE_ALT_MEMORY_PEER
#define SLIM_CONFIG_NSPLUGIN_MEMALLOC(size) slimMemoryAltMallocPeer((size))
#define SLIM_CONFIG_NSPLUGIN_MEMFREE(ptr) slimMemoryAltFreePeer((ptr))
#else
#define SLIM_CONFIG_NSPLUGIN_MEMALLOC(size) slim_alt_memory_alloc((size))
#define SLIM_CONFIG_NSPLUGIN_MEMFREE(ptr) slim_alt_memory_free((ptr))
#endif
#else
#define SLIM_CONFIG_NSPLUGIN_MEMALLOC(size) slim_memory_alloc((size))
#define SLIM_CONFIG_NSPLUGIN_MEMFREE(ptr) slim_memory_free((ptr))
#endif

/* pixmap */
#define SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
#define SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
#define SLIM_CONFIG_PIXMAP_USE_SPECIAL

/* Cryptography */
/* #define SLIM_CONFIG_CRYPT_EXPORT_RESTRICTION */	/* undef SLIM_CONFIG_CRYPT_USE_XXX except message digests */
#define SLIM_CONFIG_CRYPT_USE_PRBG					/* pseudo-random byte generator */
#define SLIM_CONFIG_CRYPT_USE_MD2					/* message digest */
#define SLIM_CONFIG_CRYPT_USE_MD5					/* message digest */
#define SLIM_CONFIG_CRYPT_USE_SHA1					/* message digest */
/* #define SLIM_CONFIG_CRYPT_USE_SHA256 */			/* message digest */
#define SLIM_CONFIG_CRYPT_USE_MD					/* abstract message digest class */
#define SLIM_CONFIG_CRYPT_USE_HMAC					/* HMAC - depend on USE_MD */
#define SLIM_CONFIG_CRYPT_USE_RC4					/* stream cipher */
#define SLIM_CONFIG_CRYPT_USE_RC2					/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_DES					/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_2KEYDES3				/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_DES3					/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_AES					/* block cipher */
/* #define SLIM_CONFIG_CRYPT_USE_ECB_MODE */		/* block cipher mode - ecb */
#define SLIM_CONFIG_CRYPT_USE_CBC_MODE				/* block cipher mode - cbc */
#define SLIM_CONFIG_CRYPT_USE_STRM					/* abstract stream cipher class */
#define SLIM_CONFIG_CRYPT_USE_BLK					/* abstract block cipher class */
#define SLIM_CONFIG_CRYPT_USE_SYM					/* abstract symmetic cipher class - depend on USE_STRM and USE_BLK */
/* #define SLIM_CONFIG_CRYPT_USE_CUSTOM */
#define SLIM_CONFIG_CRYPT_USE_RSA

/* PKCS */
#define SLIM_CONFIG_USE_PKCS7
#define SLIM_CONFIG_USE_PKCS10
#define SLIM_CONFIG_USE_PKCS12

/* Rapid Rendering */
#define SLIM_CONFIG_USE_RAPID_RENDERING

/* PostData */
#ifdef _DEBUG
/* #define SLIM_CONFIG_POSTDATA_DEBUG */
#endif

/* VirusChecker */
#define SLIM_CONFIG_USE_VIRUSCHECKER

/* WebDataManager */
#define SLIM_CONFIG_USE_WEBDATA_MANAGER

/* QueryFormatter */
#define SLIM_CONFIG_USE_QUERY_FORMATTER

/* Favicon */
#define SLIM_CONFIG_USE_FAVICON

/* Prefetch */
#define SLIM_CONFIG_USE_PREFETCH

/* WAP Push */
/* #define SLIM_CONFIG_USE_WAPPUSH */

/* plate */
#define SLIM_CONFIG_USE_PLATE
#define SLIM_CONFIG_USE_PWSPATCH
#define PLATE_CONFIG_TEST_CURSOR
/* #define SLIM_CONFIG_USE_PLATE_DEFAULT_SKIN */
#define SLIM_CONFIG_USE_PLATE_CUSTOM_SKIN
#ifdef SLIM_CONFIG_USE_PLATE_CUSTOM_SKIN
#define SLIM_CONFIG_USE_PLATE_DEFAULT_SKIN
#endif

#define SLIM_CONFIG_USE_WAVE_AWS_MOUSE
#define WAVE_PEER_CONFIG_USE_CURSOR
#ifdef WAVE_PEER_CONFIG_USE_CURSOR
#define WAVE_PEER_CONFIG_USE_SYSTEM_CURSOR
#endif

/* offscreen */
#define SLIM_CONFIG_USE_OFFSCREEN

/* draw optimization (experimental) */
#define SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL
#define SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG

/* Virtual Pointer */
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
#define SLIM_CONFIG_USE_VIRTUALPOINTER
#endif

/* version extension */
#define SLIM_CONFIG_VERSION_EXTENSION __DATE__

/* WAVE Support UI Guidance */
/* #define SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE */

/* UI eventhandler - activate for Virtual Pointer */
#define SLIM_CONFIG_USE_UIEVENTHANDLER

/* #define BROWSERLIB_CONFIG_USE_SWIFTNAVI */

/* BrowserLIB */
/* #define BROWSERLIB_CONFIG_USE_PAGETHUMBNAIL */
/* #define BROWSERLIB_CONFIG_USE_BGSOUND */

#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
#define BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
#endif

#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER
#define BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER
#endif

/* Uncommenting here is not necessary, this is handled in the Makefile */
/* #define SLIM_CONFIG_USE_IS_YIELDING_PEER */

#define STANDARD_CONFIG_SYSTEM_FONT_SIZE	20
#define WIRELESS_CONFIG_SYSTEM_FONT_SIZE	20
#define AGW_CONFIG_PANE_USE_HSCROLLBAR
#define AGW_CONFIG_PANE_USE_VSCROLLBAR
#define WIRELESS_AWS_TEXTBOX_LIMIT_LENGTH	256


/*#define SLIM_CONFIG_DISABLE_COUNT_SCRIPT_EOL*/

/* debug dump tree */
#define SLIM_CONFIG_EDITOR_DEBUG_DUMPTREE
#define SLIM_CONFIG_OUTLINE_DEBUG_DUMPTREE

#define SLIM_CONFIG_DEPOT_DEBUG_DUMPTREE

/* memory limitation for yahoo */
/*#define SLIM_CONFIG_DRAWBACKGROUND_TILECACHELIMIT (1700 * 32)*/

/* prefetch inclusions in HTML (not only for RapidRender) */
#define SLIM_CONFIG_USE_PREFETCH_INCLUSION

/* recover memory-crisis from JSGC*/
/*#define SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC*/

/*#define SLIM_CONFIG_DELAY_COLLECT_ALL_JSGC*/
/* hook for JSGC */
/*#define SLIM_CONFIG_USE_HOOK_FOR_JSGC*/

/* for performance(trade-off) */
/* #define SLIM_CONFIG_MOUSE_MOVE_FROM_EVENTTARGET */

#include <slim/config/config0.h>
/* eagle */
#define SLIM_CONFIG_USE_EAGLE
#define SLIM_CONFIG_EAGLE_USE_ARGB32
#define SLIM_CONFIG_EAGLE_USE_RGB32
#define SLIM_CONFIG_EAGLE_USE_RGB12
#define SLIM_CONFIG_EAGLE_USE_RGB16
#define SLIM_CONFIG_EAGLE_USE_ARGB16
#define SLIM_CONFIG_EAGLE_USE_SPECIAL16

/* canvas */
#define SLIM_CONFIG_USE_CANVAS

#include <slim/config/config_patch.h>

#if defined SLIM_CONFIG_USE_HBBTV || defined SLIM_CONFIG_CEA_2014_A_EXTENSION
#include <slim/config/config_hbbtv.h>
#endif /* SLIM_CONFIG_USE_HBBTV */

#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#include <slim/config/sdkconf.h>
#endif

#endif /* SLIM_CONFIG_H */
