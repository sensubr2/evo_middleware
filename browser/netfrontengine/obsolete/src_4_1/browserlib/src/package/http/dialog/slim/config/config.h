/*
	config.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_CONFIG_H
#define SLIM_CONFIG_H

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

#define SLIM_CONFIG_CC_X86
/* #define SLIM_CONFIG_CC_SH_BE */
/* #define SLIM_CONFIG_CC_ARM_LE */
/* #define SLIM_CONFIG_CC_ARM_BE */

#include <slim/config/ccconfig.h>

/* NOTE: DO NOT use #undef for disabling any configuration macro. 
 * Because some configuration macros may be defined as a compiler option.
 */
 
/* color */
#define SLIM_CONFIG_COLOR_RGB
#define SLIM_CONFIG_COLOR_ALPHA_TRANSPARENT

/*
 * debug
 */

/*#define SLIM_CONFIG_DEBUG*/

/*
 * memory debug
 */
/*#define SLIM_CONFIG_MEMORY_DEBUG
#define SLIM_CONFIG_MEMNODE_DEBUG
#define SLIM_CONFIG_MEMORY_CHECKOW_DEBUG */

/*
 * other config
 */
#define SLIM_CONFIG_MORESPEED
#define SLIM_CONFIG_NOMULTITHREAD
	/* Do not undefine this configuration. Multi-threading will be supported some time or other */
/* #define SLIM_CONFIG_MEMORY_ALTERNATIVE */
/* #define SLIM_CONFIG_MEMORY_PROTECT_DEBUG */ /* add slim_memory_protect.c to makefile */


/*
 * value limit
 */
#ifndef SLIM_CONFIG_WWW_VALUE_MAX
#define SLIM_CONFIG_WWW_VALUE_MAX SLIM_SHORT_MAX
#endif
#ifndef SLIM_CONFIG_WWW_VALUE_MIN
#define SLIM_CONFIG_WWW_VALUE_MIN SLIM_SHORT_MIN
#endif

/*
 * log output
 */
/*#define SLIM_CONFIG_HTTP_STREAM_DEBUG*/
/*#define SLIM_CONFIG_SSL_DEBUG*/
/*#define SLIM_CONFIG_TICKCOUNT_DEBUG*/

/* FixedString */
/* #define SLIM_CONFIG_FIXEDSTRING_REPLACE_STRING */

/*                 */
/* behavior config */
/*                 */

/* Peer */
/* #define SLIM_CONFIG_ENABLE_FILESYSTEM_PEER */
#define SLIM_CONFIG_USE_ALT_MEMORY_PEER

/* I18N */
/* if you want to be disable specific languages, please comment out */
#define SLIM_CONFIG_USE_JAPANESE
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
#define SLIM_CONFIG_USE_HEBREW

/* for compatibility and convenience */
/* #define SLIM_CONFIG_DISABLE_CJK */

/* if you want to use UTF-8 as architecture charset of all languages */
/* #define SLIM_CONFIG_ARCHCHARSET_UTF_8 */

/* R to L */
/*#define SLIM_CONFIG_USE_RTL*/

/* DNS */
#define SLIM_CONFIG_USE_DNS

/* Server Peer */
/*#define SLIM_CONFIG_USE_TCP_SERVER*/

/* HTTP */
#define SLIM_CONFIG_USE_HTTP
#define SLIM_CONFIG_HTTP_STREAM_USE_PIPELINE
/*#define SLIM_CONFIG_USE_L2CACHE*/

/* SSL */
#define SLIM_CONFIG_USE_SSL

/* datap */
/*#define SLIM_CONFIG_USE_DATAP*/

/* CSS */
/*#define SLIM_CONFIG_CSS_LEVEL_1_POSITIONING
#define SLIM_CONFIG_CSS_LEVEL_2
#define SLIM_CONFIG_CSS_NOSUPPORT_FONT_FACE*/

/* NSPlug-in */
/*#define SLIM_CONFIG_USE_NSPLUGIN*/

/* DOM */
/*#define SLIM_CONFIG_DOM*/
#ifdef SLIM_CONFIG_DOM
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPCODENAME	SLIM_T("Mozilla")
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPNAME		SLIM_T("ACCESS NetFront")
#define SLIM_CONFIG_DOM0_NAVIGATOR_APPVERSION	SLIM_T("3.0")
#define SLIM_CONFIG_DOM0_NAVIGATOR_LANGUAGE		SLIM_T("ja-JP")
#define SLIM_CONFIG_DOM0_NAVIGATOR_PLATFORM		SLIM_T("Win32")
#define	SLIM_CONFIG_DOM0_SCREEN_WIDTH		640
#define	SLIM_CONFIG_DOM0_SCREEN_HEIGHT		400
#define	SLIM_CONFIG_DOM0_SCREEN_AVAILTOP	0
#define	SLIM_CONFIG_DOM0_SCREEN_AVAILLEFT	0
#define	SLIM_CONFIG_DOM0_SCREEN_AVAILWIDTH	640
#define	SLIM_CONFIG_DOM0_SCREEN_AVAILHEIGHT	400
#define	SLIM_CONFIG_DOM0_SCREEN_COLORDEPTH	32
#define	SLIM_CONFIG_DOM0_SCREEN_PIXELDEPTH	32
#endif

/* JavaScript */

/*#define SLIM_CONFIG_JS_DEBUG*/
/* for reduce memory consumption */
/* #define SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT */

/* Markup language */
/*#define SLIM_CONFIG_USE_RSS
#define SLIM_CONFIG_USE_ATOM
#define SLIM_CONFIG_USE_WML 
#define SLIM_CONFIG_USE_SMIL
#define SLIM_CONFIG_USE_SVG
#define SLIM_CONFIG_USE_TINYHTML*/

/* PictP */
/*#define SLIM_CONFIG_USE_PICTP*/

/* image decoder */
/*#define SLIM_CONFIG_USE_GIF
#define SLIM_CONFIG_USE_JPEG
#define SLIM_CONFIG_USE_PNG
#define SLIM_CONFIG_USE_MNG
#define SLIM_CONFIG_USE_WBMP
#define SLIM_CONFIG_USE_BMP*/
#define SLIM_CONFIG_USE_ZLIB /* PNG requires Zlib, HTTP Deflate/Gzip requires Zlib */
/* #define SLIM_CONFIG_GIF_NOINLINING */
/* #define SLIM_CONFIG_BMP_NOINLINING */

/* page save */
/*#define SLIM_CONFIG_USE_PAGESAVE_SLIM
#define SLIM_CONFIG_USE_PAGESAVE_MHT
#define SLIM_CONFIG_USE_PAGESAVE_CACHE*/

/* Netscape Plug-in */
/* #define SLIM_CONFIG_NSPLUGIN_UNIX */
#define SLIM_CONFIG_NSPLUGIN_MEMALLOC(size) slimMemoryAltMallocPeer((size))
#define SLIM_CONFIG_NSPLUGIN_MEMFREE(ptr) slimMemoryAltFreePeer((ptr))

/* pixmap */
/*#define SLIM_CONFIG_USE_RGB16_PIXELMAP_CLASS
#define SLIM_CONFIG_USE_RGB8_PIXELMAP_CLASS
#define SLIM_CONFIG_PIXMAP_USE_SPECIAL*/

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
/* #define SLIM_CONFIG_CRYPT_USE_2KEYDES3 */		/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_DES3					/* block cipher */
#define SLIM_CONFIG_CRYPT_USE_AES					/* block cipher */
/* #define SLIM_CONFIG_CRYPT_USE_ECB_MODE */		/* block cipher mode - ecb */
#define SLIM_CONFIG_CRYPT_USE_CBC_MODE				/* block cipher mode - cbc */
#define SLIM_CONFIG_CRYPT_USE_STRM					/* abstract stream cipher class */
#define SLIM_CONFIG_CRYPT_USE_BLK					/* abstract block cipher class */
#define SLIM_CONFIG_CRYPT_USE_SYM					/* abstract symmetic cipher class - depend on USE_STRM and USE_BLK */
/* #define SLIM_CONFIG_CRYPT_USE_CUSTOM */
#define SLIM_CONFIG_CRYPT_USE_RSA

#define SLIM_CONFIG_USE_ASN1

/* PKCS */
/*#define SLIM_CONFIG_USE_PKCS7
#define SLIM_CONFIG_USE_PKCS10
#define SLIM_CONFIG_USE_PKCS12*/

/* Rapid Rendering */
/*#define SLIM_CONFIG_USE_RAPID_RENDERING*/

/* PostData */
/* #define SLIM_CONFIG_POSTDATA_DEBUG */

/* WebDataManager */
/*#define SLIM_CONFIG_USE_WEBDATA_MANAGER
#define SLIM_CONFIG_WEBDATA_DEBUG*/

/* QueryFormatter */
/*#define SLIM_CONFIG_USE_QUERY_FORMATTER
#define SLIM_CONFIG_QUERY_FORMATTER_DEBUG*/

#include <slim/config/config0.h>

#endif
