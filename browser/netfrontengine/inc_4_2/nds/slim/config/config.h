/*
	config.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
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
	4996: '_snprintf': This function or variable may be unsafe
*/
#pragma warning(disable:4127 4699 4705 4100 4018 4701 4206 4786 4996)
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
/* #define SLIM_CONFIG_CC_POWERPC_BE */

#include <slim/config/stb_patches.h>
#include <slim/config/ccconfig.h>

/* NOTE: DO NOT use #undef for disabling any configuration macro.
 * Because some configuration macros may be defined as a compiler option.
 */

/* color */
#define SLIM_CONFIG_COLOR_RGB
#ifdef _ALPHA_TRANSPARENT
#define SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT
#else
#define SLIM_CONFIG_COLOR_ALPHA_OPAQUE
#endif


/*
 * focus highlighting
 */

/* #define CUSTOM_FOCUS_BACKGROUND_COLOR	0xFF0000FF */
/* #define CUSTOM_FOCUS_TEXT_COLOR			0xFFFFFFFF */

/*
 * debug
 */
#ifdef _DEBUG
/*#define SLIM_CONFIG_DEBUG*/
/*#define SLIM_CONFIG_LOOM_DEBUG*/
#endif

/*
 * memory debug
 */
#ifdef _DEBUG
/*#define SLIM_CONFIG_MEMORY_DEBUG*/
/*#define SLIM_CONFIG_MEMNODE_DEBUG*/
/* #define SLIM_CONFIG_MEMORY_CHECKOW_DEBUG */
#endif

/* Enable logging also in release library */
#ifdef LOGGING_ON
#define SLIM_CONFIG_LOG_IN_RELEASE
#endif

/*
 * debug log
 */
#if (defined _DEBUG && defined LOGGING_ON) || (defined SLIM_CONFIG_LOG_IN_RELEASE)

#ifdef STB_PATCHES_146
/*#define SLIM_CONFIG_DEBUG_LOG*/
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
/*#define SLIM_CONFIG_HTTP_STREAM_DEBUG*/
#endif
#ifdef _DEBUG
/*#define SLIM_CONFIG_SSL_DEBUG*/
/*#define SLIM_CONFIG_TICKCOUNT_DEBUG*/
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
/* #define SLIM_CONFIG_USE_JAPANESE
#define SLIM_CONFIG_USE_KOREAN
#define SLIM_CONFIG_USE_SIMPLIFIED_CHINESE
#define SLIM_CONFIG_USE_TRADITIONAL_CHINESE
#define SLIM_CONFIG_USE_BALTIC
#define SLIM_CONFIG_USE_CENTRAL_EUROPEAN
#define SLIM_CONFIG_USE_CYRILLIC
#define SLIM_CONFIG_USE_GREEK
#define SLIM_CONFIG_USE_NORDIC
#define SLIM_CONFIG_USE_SOUTH_EUROPEAN
#define SLIM_CONFIG_USE_THAI
#define SLIM_CONFIG_USE_TURKISH
#define SLIM_CONFIG_USE_ARABIC
#define SLIM_CONFIG_USE_HEBREW */
#define SLIM_CONFIG_USE_VIETNAMESE

/* for compatibility and convenience */
/* #define SLIM_CONFIG_DISABLE_CJK */

/* if you want to use UTF-8 as architecture charset of all languages */
#define SLIM_CONFIG_ARCHCHARSET_UTF_8
/* #define SLIM_CONFIG_COMPAT_ARCHCHARSET */

#ifndef SLIM_CONFIG_ARCHCHARSET_UTF_8
#define SLIM_CONFIG_CUSTOM_ARCHCHARSET
#endif

/* R to L */
/*#define SLIM_CONFIG_USE_RTL
#define SLIM_CONFIG_USE_BIDI
#define SLIM_CONFIG_BIDI_PEER_CHARSET	SLIM_CHARSET_UCS_2BE*/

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

/* for extending keep-alive check interval */
#define SLIM_CONFIG_EXTEND_KEEPALIVE_CHECK_INTERVAL

/* CE-HTML */
/* #define SLIM_CONFIG_CEA_2014_A_EXTENSION */ /*Do not define this here it will be defined in the makefile*/

/* HbbTV */
/* #define SLIM_CONFIG_USE_HBBTV */ /*Do not define this here it will be defined in the makefile*/

/*WebGL*/
/* #define SLIM_CONFIG_USE_WEBGL */
/*#define SLIM_CONFIG_USE_GLES2*/
/* datap */
#define SLIM_CONFIG_USE_DATAP

/* CSS */
#define SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
#define SLIM_CONFIG_CSS_LEVEL_2
#define SLIM_CONFIG_CSS_NOSUPPORT_FONT_FACE
#define SLIM_CONFIG_CSS_LEVEL_3
#define SLIM_CONFIG_CSS_LEVEL_3_OPACITY

/* NSPlug-in */
#define SLIM_CONFIG_USE_NSPLUGIN
/* Make Plugin Window focusable depending on object/embed attribute tabbable */
#define SLIM_CONFIG_USE_CUSTOM_PLUGINFH

/* #define SLIM_CONFIG_USE_WMP_PLUGIN */	/* for windows media player*/

#ifdef SLIM_CONFIG_USE_CUSTOM_PLUGINFH
/* Make Plugin Window focusable only depending on customer's defined object tag parsing rules */
#define SLIM_CONFIG_USE_CUSTOM_PLUGINFH_RULES
#endif

/* DOM */
#define SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_DOM
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPCODENAME		SLIM_T("Mozilla")
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPNAME			SLIM_T("ACCESS NetFront")
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPVERSION		SLIM_T("4.2")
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
#define	SLIM_CONFIG_DOM0_SCREEN_WIDTH		1280
#define	SLIM_CONFIG_DOM0_SCREEN_HEIGHT		720
#define	SLIM_CONFIG_DOM0_SCREEN_AVAILTOP	0
#define	SLIM_CONFIG_DOM0_SCREEN_AVAILLEFT	0
#define	SLIM_CONFIG_DOM0_SCREEN_AVAILWIDTH	1280
#define	SLIM_CONFIG_DOM0_SCREEN_AVAILHEIGHT	720
#define	SLIM_CONFIG_DOM0_SCREEN_COLORDEPTH	32
#define	SLIM_CONFIG_DOM0_SCREEN_PIXELDEPTH	32
#endif

/* Crypto Object */
/* #define SLIM_CONFIG_USE_DOM_CRYPTO */

/* External Object */
#define SLIM_CONFIG_USE_DOM_EXTERNAL

/* Geolocation */
/* #define SLIM_CONFIG_USE_GEOLOCATION */

/* JavaScript */
#if defined _DEBUG || defined SLIM_CONFIG_JS_INFO
/*#define SLIM_CONFIG_JS_DEBUG*/
#endif
/* for reduce memory consumption */
/* #define SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT */
/* for external dtoi() implementation */
#define SLIM_CONFIG_JS_USE_EXTERNAL_DTOI

/* UserScript */
/* support NFBv4.0 */
#define SLIM_CONFIG_USE_USERSCRIPT
#define STB_PATCHES_PERFORMANCE_UPGRADE

/* Markup language */
/* #define SLIM_CONFIG_USE_RSS */
/* #define SLIM_CONFIG_USE_ATOM */
/* #define SLIM_CONFIG_USE_WML*/
/* #define SLIM_CONFIG_USE_SMIL */
/* #define SLIM_CONFIG_USE_SVG */
#define SLIM_CONFIG_USE_XML_WRITER
#define SLIM_CONFIG_USE_TINYHTML
/* #define SLIM_CONFIG_USE_WMLSCRIPT */

/* SVG configs  */
/* currently not supported in NFBv4.0 */
/* #define SLIM_CONFIG_SVG_USE_DOM */
/* #define SLIM_CONFIG_SVG_USE_DOM_INTERFACE */

/* #define SLIM_CONFIG_SVG_USE_CSS */
/*
#define SLIM_CONFIG_SVG_USE_RGB32
#define SLIM_CONFIG_SVG_USE_RGB12
#define SLIM_CONFIG_SVG_USE_RGB16
#define SLIM_CONFIG_SVG_USE_ARGB16
#define SLIM_CONFIG_SVG_USE_SPECIAL16
*/
/* PictP */
#define SLIM_CONFIG_USE_PICTP

/* Media Scheme */
#define SLIM_CONFIG_USE_MEDIA_SCHEME

#define SLIM_CONFIG_OBJECT_FOCUS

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

/* #define SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER */ /* Set this in Makefile.inc */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
#undef SLIM_CONFIG_USE_PNG
#endif /*SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER*/

/* #define SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER */ /* Set this in Makefile.inc */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
#undef SLIM_CONFIG_USE_GIF
#endif /*SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER*/

/* #define SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER */ /* Set this in Makefile.inc */
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
#undef SLIM_CONFIG_USE_JPEG
#undef SLIM_CONFIG_USE_MNG
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER */

#ifdef STB_EXT_IMAGE_DECODE
#define SLIM_CONFIG_USE_EXT_IMAGE_JPEG_DECODER
#define SLIM_CONFIG_USE_EXT_IMAGE_PNG_DECODER
#endif /* STB_EXT_IMAGE_DECODE */

/* image encoder */
/* #define SLIM_CONFIG_USE_IMAGE_ENCODER */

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
#define ASE_SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
#define SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
#define SLIM_CONFIG_PIXMAP_USE_SPECIAL

/* Cryptography */
/* #define SLIM_CONFIG_CRYPT_EXPORT_RESTRICTION */	/* undef SLIM_CONFIG_CRYPT_USE_XXX except message digests */
#define SLIM_CONFIG_CRYPT_USE_PRBG					/* pseudo-random byte generator */
#define SLIM_CONFIG_CRYPT_USE_MD2					/* message digest */
#define SLIM_CONFIG_CRYPT_USE_MD5					/* message digest */
#define SLIM_CONFIG_CRYPT_USE_SHA1					/* message digest */
#define SLIM_CONFIG_CRYPT_USE_SHA256				/* message digest */
#define SLIM_CONFIG_CRYPT_USE_MD					/* abstract message digest class */
#define SLIM_CONFIG_CRYPT_USE_HMAC					/* HMAC - depend on USE_MD */
#define SLIM_CONFIG_CRYPT_USE_RC4					/* stream cipher */
#define SLIM_CONFIG_CRYPT_USE_RC2					/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_DES					/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_2KEYDES3				/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_DES3					/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_AES					/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_CAMELLIA				/* block cipher */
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
#define SLIM_CONFIG_USE_PLATE_DEFAULT_SKIN
#define SLIM_CONFIG_USE_PLATE_DEFAULT_STYLE
#define SLIM_CONFIG_USE_PWSPATCH

#define SLIM_CONFIG_USE_WAVE_AWS_MOUSE
#define WAVE_PEER_CONFIG_USE_CURSOR
#ifdef WAVE_PEER_CONFIG_USE_CURSOR
#define WAVE_PEER_CONFIG_USE_SYSTEM_CURSOR
#endif

/* offscreen */
#define SLIM_CONFIG_USE_OFFSCREEN

/* draw optimization (experimental) */
#define SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL

/* draw optimization (experimental) using rewind-flag */
#define SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG

/* input line-height (experimental) */
/*#define SLIM_CONFIG_USE_INPUT_LINEHEIGHT_EXPERIMENTAL*/

/* TAR */
#define SLIM_CONFIG_USE_TAR

#define SLIM_CONFIG_USE_UIEVENTHANDLER

/* Virtual Pointer */
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
#define SLIM_CONFIG_USE_VIRTUALPOINTER
#endif


/* version extension */
#define SLIM_CONFIG_VERSION_EXTENSION __DATE__

/* WAVE Support UI Guidance */
/* #define SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE */


/*#define BROWSERLIB_CONFIG_USE_SWIFTNAVI*/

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
#define WIRELESS_AWS_TEXTBOX_LIMIT_LENGTH	256


/* memory limitation for yahoo */
/*#define SLIM_CONFIG_DRAWBACKGROUND_TILECACHELIMIT (1700 * 32)*/

/* prefetch inclusions in HTML (not only for RapidRender) */
#define SLIM_CONFIG_USE_PREFETCH_INCLUSION

/* recover memory-crisis from JSGC*/
/* #define SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC */

/* not supported in NFBv4.0 */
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
/* support from NFBv4.1 */
#define SLIM_CONFIG_USE_CANVAS

/* video audio */
/* support from NFBv4.2 */
#define SLIM_CONFIG_USE_MEDIA
/*EXTNDSNF-24*/
#define ASE_SLIM_CONFIG_USE_SOURCEELEMENT_SRC
#define SLIM_CONFIG_GETVIDEOINSTANCE_OLD_METHOD

/* version extension */
#define SLIM_CONFIG_VERSION_EXTENSION __DATE__

/*#define SLIM_CONFIG_DISABLE_COUNT_SCRIPT_EOL*/

/* debug dump tree */
/*#define SLIM_CONFIG_EDITOR_DEBUG_DUMPTREE*/
/*#define SLIM_CONFIG_OUTLINE_DEBUG_DUMPTREE*/
/*#define SLIM_CONFIG_DEPOT_DEBUG_DUMPTREE*/

/* NFBv4 JavaScript Engine progress limitation */
#define SLIM_CONFIG_NF4_JS_MAXPROGRESS 3000

/* NFBv4 debug function */
/*#define SLIM_CONFIG_NF4_DEBUG*/
/*#define SLIM_CONFIG_NF4_MEMORY_DEBUG*/
/* #define SLIM_CONFIG_NF4_STOP_JSGC */

/* for widget */

/* Widget Player */
/* #define SLIM_CONFIG_USE_WIDGET */ /*Do not define this here it will be defined in the makefile*/
#ifdef SLIM_CONFIG_USE_WIDGET
/*#define SLIM_CONFIG_USE_WIDGET_LOG*/
#define SLIM_CONFIG_WIDGET_USE_UCM
/* When using SLIM_CONFIG_USE_BONDI_SECURITY, pref size is 105KB */
#define SLIM_CONFIG_WIDGET_MAX_PREF_FILE_SIZE	(100 * 1024)
#define SLIM_CONFIG_WIDGET_IMP_PEER_WITH_UCM	/* to implement the "hybrid" widget manager */
/* #define SLIM_CONFIG_WIDGET_IMP_PEER_WITH_EXTERNAL */
#define SLIM_CONFIG_USE_JS_CUSTOM
/* #define SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL */	/* experimental */
#define SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
#define SLIM_CONFIG_USE_WIDGET_UPDATE

/*#ifdef SLIM_CONFIG_DEBUG
#define SLIM_CONFIG_DEBUG_WIDGET
#endif*/


/* Bondi */
/* #define SLIM_CONFIG_USE_BONDI */ /*Do not define this here it will be defined in the makefile*/

#ifdef SLIM_CONFIG_USE_BONDI
/* Do not define BONDI_SECURITY without defining BONDI. */
/* #define SLIM_CONFIG_USE_BONDI_SECURITY */
#endif /* SLIM_CONFIG_USE_BONDI */

#ifdef SLIM_CONFIG_USE_BONDI
/* Use SLIM_CONFIG_BONDI_PREF_SIZE bytes for BONDI in SLIM_CONFIG_WIDGET_MAX_PREF_FILE_SIZE */
#define SLIM_CONFIG_BONDI_PREF_SIZE	(5 * 1024)

/* extend 5kb for BONDI pref */
#undef SLIM_CONFIG_WIDGET_MAX_PREF_FILE_SIZE
#define SLIM_CONFIG_WIDGET_MAX_PREF_FILE_SIZE (105 * 1024)
#endif

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#ifndef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
/* WIDGET_XML_SIGNATURE must be defined for BONDI_SECURITY */
#define SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
#endif
#ifndef SLIM_CONFIG_USE_JS_CUSTOM
/* JS_CUSTOM must be defined for BONDI_SECURITY */
#define SLIM_CONFIG_USE_JS_CUSTOM
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#ifdef SLIM_CONFIG_USE_WIDGET_XML_SIGNATURE
#ifndef SLIM_CONFIG_USE_XML_WRITER
/* XML_WRITER and SHA256 must be defined for WIDGET_XML_SIGNATURE  */
#define SLIM_CONFIG_USE_XML_WRITER
#define SLIM_CONFIG_CRYPT_USE_SHA256
#endif
#endif


/* JIL */

#define SLIM_CONFIG_USE_JIL_BRONZE

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
/* Do not define JIL_SILVER without defining JIL_BRONZE. */
/*#define SLIM_CONFIG_USE_JIL_SILVER*/
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */


/* JSCustom (JS APIs) */
#ifdef SLIM_CONFIG_USE_JS_CUSTOM

/* for NetFront Widgets */
#define SLIM_CONFIG_USE_JS_CUSTOM_SYSTEM
/* #define SLIM_CONFIG_USE_JS_CUSTOM_POWER
#define SLIM_CONFIG_USE_JS_CUSTOM_WIRELESS
#define SLIM_CONFIG_USE_JS_CUSTOM_SOUND
#define SLIM_CONFIG_USE_JS_CUSTOM_DATA_FOLDER
#define SLIM_CONFIG_USE_JS_CUSTOM_IMAGE_FOLDER
#define SLIM_CONFIG_USE_JS_CUSTOM_MOVIE_FOLDER
#define SLIM_CONFIG_USE_JS_CUSTOM_MUSIC_FOLDER
#define SLIM_CONFIG_USE_JS_CUSTOM_CALENDAR
#define SLIM_CONFIG_USE_JS_CUSTOM_LOCATION */

/* for BONDI */
#ifdef SLIM_CONFIG_USE_BONDI
/*#define SLIM_CONFIG_USE_BONDI_UI
#define SLIM_CONFIG_USE_BONDI_GALLERY
#define SLIM_CONFIG_USE_BONDI_GEOLOCATION
#define SLIM_CONFIG_USE_BONDI_PIM
#define SLIM_CONFIG_USE_BONDI_CONTACT
#define SLIM_CONFIG_USE_BONDI_APPLAUNCHER
#define SLIM_CONFIG_USE_BONDI_CALENDAR
#define SLIM_CONFIG_USE_BONDI_TASK*/
#endif /* SLIM_CONFIG_USE_BONDI */

/* for JIL Silver */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
#define SLIM_CONFIG_USE_JIL_DEVICE
#ifdef SLIM_CONFIG_USE_JIL_DEVICE
#define SLIM_JIL_WIDGETENGINE_NAME		SLIM_T("NetFront Widgets")
#define SLIM_JIL_WIDGETENGINE_PROVIDER	SLIM_T("ACCESS CO., LTD.")
#define SLIM_JIL_WIDGETENGINE_VERSION	SLIM_T("NetFront Widgets/1.1 (JIL/1.2/S)")
#define SLIM_CONFIG_USE_JIL_FILE
#define SLIM_CONFIG_USE_JIL_DEVICEINFO
#define SLIM_CONFIG_USE_JIL_ACCOUNTINFO
#define SLIM_CONFIG_USE_JIL_DATANETWORKINFO
#define SLIM_CONFIG_USE_JIL_RADIOINFO
#define SLIM_CONFIG_USE_JIL_DEVICESTATEINFO
#ifdef SLIM_CONFIG_USE_JIL_DEVICESTATEINFO
#define SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO
#endif /* SLIM_CONFIG_USE_JIL_DEVICESTATEINFO */
#endif /* SLIM_CONFIG_USE_JIL_DEVICE */
#define SLIM_CONFIG_USE_JIL_MULTIMEDIA
#ifdef SLIM_CONFIG_USE_JIL_MULTIMEDIA
#define SLIM_CONFIG_USE_JIL_AUDIOPLAYER
#endif /* SLIM_CONFIG_USE_JIL_MULTIMEDIA */
#define SLIM_CONFIG_USE_JIL_MESSAGING
#define SLIM_CONFIG_USE_JIL_PIM
#ifdef SLIM_CONFIG_USE_JIL_PIM
#define SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
#endif /* SLIM_CONFIG_USE_JIL_PIM */
#define SLIM_CONFIG_USE_JIL_CAMERA
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

#if defined(SLIM_CONFIG_CUSTOMIZED_RELEASE) || defined(SLIM_CONFIG_DEBUG)
#define SLIM_CONFIG_WM_STORAGE_MAX_APP_COUNT	1000
#endif /* SLIM_CONFIG_CUSTOMIZED_RELEASE || SLIM_CONFIG_DEBUG */

/* widget manager */
#define SLIM_CONFIG_USE_WIDGETMANAGER
/* AppLog */
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
#define SLIM_CONFIG_USE_APPLOG
#endif /* SLIM_CONFIG_USE_WIDGET_LOG */

#endif /* SLIM_CONFIG_USE_WIDGET */

#include <slim/config/config0.h>

#include <slim/config/config_patch.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/config/config_hbbtv.h>
#endif /* SLIM_CONFIG_USE_HBBTV */

/* Defines for the CE-HTML implementation */
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
#define SLIM_CONFIG_USE_TPLUGINMANAGER
#define SLIM_CONFIG_USE_TCPWRAPPER
#undef SLIM_CONFIG_CEA_2014_A_SUPPORT_DOWNLOAD_HTTP
#undef SLIM_CONFIG_CEA_2014_A_SUPPORT_DOWNLOAD_FTP
#define SLIM_CONFIG_CEA_2014_A_SUPPORT_NOTIFICATIONS
#undef SLIM_CONFIG_CEA_2014_A_SUPPORT_SAVERESTORE
#undef SLIM_CONFIG_CEA_2014_A_IGNORE_CONTENT_TYPE


#undef SLIM_CONFIG_CEA_3PN
/* set retry limit when timeout occured in http process, default is NO limit */
/* #define SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT */
#ifdef SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT
#define SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_LIMIT 5
#endif/* SLIM_CONFIG_3PN_POLLING_TIMEOUT_RETRY_COUNT */

#define SLIM_CONFIG_3PN_POLLING_LIMIT 10

#define SLIM_CONFIG_OBJECT_FOCUS

#include <slim/config/sdkconf.h>
#endif /* SLIM_CONFIG_CEA_2014_A_EXTENSION */

/* #define SLIM_CONFIG_SUPPORT_FULL_CEA */ /* not needed for hbbtv */


#endif /* SLIM_CONFIG_H */
