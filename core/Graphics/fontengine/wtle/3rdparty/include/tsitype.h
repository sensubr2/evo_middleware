/*****************************************************************************
 *
 *  tsitype.h - Defines for accessing iType library
 *
 *  Copyright (C) 2003-2006, 2011, 2012, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSITYPE_H
#define TSITYPE_H

#include "tsproj.h"

/* iType API is defined in fs_api.h (iType 2.3 and later).
 * As of iType 4.0 fs_api.h just includes the new file fs_itype.h,
 * which now defines the API. This was done to avoid a namespace collision
 * with fs_api.h. If fs_api.h will cause a namespace collision then define
 * TS_INCLUDE_FS_ITYPE in tsport.h. Don't define it here because that macro
 * is also needed in tsfixed.c.
 */

/*lint save */ /* save our normal lint settings before temporarily disabling some messages for iType */
/*lint -e704 */ /* Shift right of signed quantity (long) [iType allows this in their lint configuration] */
#ifdef TS_INCLUDE_FS_ITYPE
#include "fs_itype.h"           /* this file was introduced in iType 4.0 */
#else
#include "fs_api.h"             /* this file is present in iType 2.3 and later */
#endif
/*lint restore */ /* restore our normal lint settings */


TS_BEGIN_HEADER

#ifndef FS_INVALID_CMAP_PLATFORM
#define FS_INVALID_CMAP_PLATFORM    (0xFFFF)
#endif

#ifndef FS_INVALID_CMAP_ENCODING
#define FS_INVALID_CMAP_ENCODING    (0xFFFF)
#endif


/*****************************************************************************
 Determine what features are available given iType version and build options.
 ****************************************************************************/

/* WTLE does not support iType versions prior to 2.3.0 */
#if (MAJOR_VERSION <= 2 && MINOR_VERSION < 300)
#pragma message("\n***********************************************")
#pragma message("\n iType Version error.")
#pragma message("\n WorldType Layout Engine requires")
#pragma message("\n iType Version 2.3+patch or later.")
#pragma message("\n***********************************************")
#endif


/* iType Versions 2.3 has a bug in which it reports an error upon deleting
 * the current font. Define a macro so that message can be suppressed. */
#if (MAJOR_VERSION == 2 && MINOR_VERSION == 300)
#define TS_ITYPE_REPORTS_ERROR_WHEN_DELETING_CURRENT_FONT
#endif

/* iType Versions 2.3 does not support FS_get_heap_used() */
#if (MAJOR_VERSION == 2 && MINOR_VERSION <= 300)
#undef TS_ITYPE_SUPPORTS_FS_GET_HEAP_USED
#else
#define TS_ITYPE_SUPPORTS_FS_GET_HEAP_USED
#endif


/* iType 2.4.2 and 3.1.0 and higher support FS_load_font_with_offset() */
#if (MAJOR_VERSION == 2 && MINOR_VERSION == 402)
#define TS_ITYPE_SUPPORTS_FS_LOAD_FONT_WITH_OFFSET
#elif (MAJOR_VERSION == 3 && MINOR_VERSION >= 100) || (MAJOR_VERSION >= 4)
#define TS_ITYPE_SUPPORTS_FS_LOAD_FONT_WITH_OFFSET
#else
#undef  TS_ITYPE_SUPPORTS_FS_LOAD_FONT_WITH_OFFSET
#endif

/* iType and higher support outline width */
#if ((MAJOR_VERSION == 3 && MINOR_VERSION >= 100) || (MAJOR_VERSION >= 4))
#define TS_ITYPE_SUPPORTS_OUTLINE_WIDTH
#else
#undef  TS_ITYPE_SUPPORTS_OUTLINE_WIDTH
#endif

/*****************************************************************************
 The default stroke_pct should be set to 3% prior to iType 3.0
 and 5% for iType 3.0 and later.
 ****************************************************************************/
#if (MAJOR_VERSION > 2)
#define IT_DEFAULT_STROKE_PCT (3277)  /* 3277 = 5% of em = (.05 * 65536) */
#else
#define IT_DEFAULT_STROKE_PCT (1966)  /* 1966 = 3% of em = (.03 * 65536) */
#endif


/* iType 3.1.0 added the 'FS_' prefix to most build option names ************/
#if (MAJOR_VERSION == 3 && MINOR_VERSION >= 100) || (MAJOR_VERSION >= 4)

/* iType build must be reentrant in order for WTLE to work with it **********/
#ifdef FS_REENTRANT
#define TS_ITYPE_REENTRANT
#else
#undef  TS_ITYPE_REENTRANT
#pragma message("\n***********************************************")
#pragma message("\n iType configuration error.")
#pragma message("\n WorldType Layout Engine requires")
#pragma message("\n that iType be built with FS_REENTRANT option.")
#pragma message("\n***********************************************")
#endif


/* Is pseudo bold supported? */
#ifdef FS_PSEUDO_BOLD
#define TS_ITYPE_SUPPORTS_PSEUDO_BOLD
#else
#undef  TS_ITYPE_SUPPORTS_PSEUDO_BOLD
#endif

/* Multiprocess builds should also have FS_MULTI_THREAD defined */
#ifdef FS_MULTI_PROCESS
#if defined(FS_MULTI_THREAD) && defined(FS_INT_MEM)
#define TS_ITYPE_SUPPORTS_MULTI_PROCESS
#else
#undef TS_ITYPE_SUPPORTS_MULTI_PROCESS
#pragma message("\n*****************************************************")
#pragma message("\n iType configuration error.")
#pragma message("\n If iType FS_MULTI_PROCESS is defined then")
#pragma message("\n FS_MULTI_THREAD and FS_INT_MEM must also be defined.")
#pragma message("\n*****************************************************")
#endif
#else
#undef TS_ITYPE_SUPPORTS_MULTI_PROCESS
#endif

/* Multithread-only builds should not have FS_MULTI_PROCESS defined */
#if defined (FS_MULTI_THREAD) && !defined(FS_MULTI_PROCESS)
#define TS_ITYPE_MULTI_THREAD_BUILD
#else
#undef TS_ITYPE_MULTI_THREAD_BUILD
#endif

/* We need to know if multi-thread option is defined */
#ifdef FS_MULTI_THREAD
#define TS_ITYPE_SUPPORTS_MULTI_THREAD
#else
#undef  TS_ITYPE_SUPPORTS_MULTI_THREAD
#endif

/* Determine if this is an internal memory build */
#ifdef FS_INT_MEM
#define TS_ITYPE_INT_MEM
#else
#undef TS_ITYPE_INT_MEM
#endif


#else /* Before iType 3.1 the build options did not have "FS_" prefix */


/* iType build must be reentrant in order for WTLE to work with it */
#ifdef REENTRANT
#define TS_ITYPE_REENTRANT
#else
#undef  TS_ITYPE_REENTRANT
#pragma message("\n***********************************************")
#pragma message("\n iType configuration error.")
#pragma message("\n WorldType Layout Engine requires")
#pragma message("\n that iType be built with REENTRANT option.")
#pragma message("\n***********************************************")
#endif


/* Is psuedo bold supported? */
#ifdef PSEUDO_BOLD
#define TS_ITYPE_SUPPORTS_PSEUDO_BOLD
#else
#undef  TS_ITYPE_SUPPORTS_PSEUDO_BOLD
#endif


/* Multiprocess builds should also have FS_MULTI_THREAD defined */
#ifdef MULTI_PROCESS
#if defined(MULTI_THREAD) && defined(INT_MEM)
#define TS_ITYPE_SUPPORTS_MULTI_PROCESS
#else
#undef TS_ITYPE_SUPPORTS_MULTI_PROCESS
#pragma message("\n*****************************************************")
#pragma message("\n iType configuration error.")
#pragma message("\n If iType MULTI_PROCESS is defined then")
#pragma message("\n MULTI_THREAD and INT_MEM must also be defined.")
#pragma message("\n*****************************************************")
#endif
#else
#undef TS_ITYPE_SUPPORTS_MULTI_PROCESS
#endif


/* Multithread-only builds should not have MULTI_PROCESS defined */
#if defined(MULTI_THREAD) && !defined(MULTI_PROCESS)
#define TS_ITYPE_MULTI_THREAD_BUILD
#else
#undef TS_ITYPE_MULTI_THREAD_BUILD
#endif

/* We need to know if multi-thread option is defined */
#ifdef MULTI_THREAD
#define TS_ITYPE_SUPPORTS_MULTI_THREAD
#else
#undef  TS_ITYPE_SUPPORTS_MULTI_THREAD
#endif

/* Determine if this is an internal memory build */
#ifdef INT_MEM
#define TS_ITYPE_INT_MEM
#else
#undef TS_ITYPE_INT_MEM
#endif

#endif


/*****************************************************************************
 * iType 3.1.0 and lower versions have a bug ITP-697 that requires a work-around
 * The problem occurs only when (1) multithreading is defined and (2) when using
 * FS_get_table and (3) when the table that is queried exists.
 * A reference count is incremented improperly causing problems upon shutdown.
 * The work around is to use FS_get_table in normal mode, followed by FS_free_table.
 * Keep this check after the definition of TS_ITYPE_SUPPORTS_MULTI_THREAD
 ****************************************************************************/
#if ((MAJOR_VERSION == 3 && MINOR_VERSION <= 100) || (MAJOR_VERSION < 3))
#ifdef TS_ITYPE_SUPPORTS_MULTI_THREAD
#define TS_ITYPE_DO_NOT_USE_TBL_QUERY
#endif
#endif


/* iType Version 3.0 introduced support for CCC8 */
#if MAJOR_VERSION >= 3
#define TS_ITYPE_SUPPORTS_CCC8
#endif


/* iType Version 4.0 introduced support for FS_GLYPHMAP */
#if MAJOR_VERSION >= 4
#define TS_ITYPE_SUPPORTS_GLYPHMAP

#if MAJOR_VERSION == 4
/* iType Version 4.0.x does not allow control of Edge bit depth so set these to default */
#if MINOR_VERSION < 100
#define FS_MAP_EDGE_GRAYMAP2    FS_MAP_EDGE_TECH
#define FS_MAP_EDGE_GRAYMAP4    FS_MAP_EDGE_TECH
#define FS_MAP_EDGE_GRAYMAP8    FS_MAP_EDGE_TECH
#endif
#endif

#else
typedef FS_BITMAP FS_GET_GLYPHMAP;
#undef TS_ITYPE_SUPPORTS_GLYPHMAP
#endif


/* iType Version 4.1 supports FS_new_client in all builds -
 * Each client has a "current" font - but only the current client
 * is fully protected when a memory recovery ("get_some_back") operation
 * is needed. One client per font is Ok. This improves performance
 * by reducing the number of times setup is done.
 */
#if  ((MAJOR_VERSION == 4 && MINOR_VERSION >= 100) || MAJOR_VERSION > 4)
#define TS_ITYPE_SUPPORTS_NEW_CLIENT

/* iType Version 4.0 supports FS_new_client in all builds -
 * Each client has a "current" font - the current font of all clients
 * are protected when a memory recovery ("get_some_back") operation
 * is needed. Don't have too many clients, i.e. don't have one client per font.
 * Just have one client per font engine.
 */
#elif (MAJOR_VERSION == 4)
#define TS_ITYPE_PARTIALLY_SUPPORTS_NEW_CLIENT

/* Prior to Version 4.0 FS_new_client was only supported in multithread builds.
 * Make one client per font engine.
 */
#else
#undef TS_ITYPE_SUPPORTS_NEW_CLIENT
#ifdef TS_ITYPE_MULTI_THREAD_BUILD
#define TS_ITYPE_PARTIALLY_SUPPORTS_NEW_CLIENT
#endif
#endif

/* iType Versions 4.0 and higher have FS_VERSION_STRING defined */
#if  MAJOR_VERSION >= 4
#define TS_ITYPE_SUPPORTS_FS_VERSION_STRING
#else
#undef TS_ITYPE_SUPPORTS_FS_VERSION_STRING
#endif

/* iType Versions 4.1 and higher FS_GET_ADVANCE defined */
#if  ((MAJOR_VERSION == 4 && MINOR_VERSION >= 100) || MAJOR_VERSION > 4)
#define TS_ITYPE_SUPPORTS_FS_GET_ADVANCE
#else
#undef TS_ITYPE_SUPPORTS_FS_GET_ADVANCE
#endif

/* iType Versions 4.1 and higher supports bold method flags */
#if  ((MAJOR_VERSION == 4 && MINOR_VERSION >= 100) || MAJOR_VERSION > 4)
#define TS_ITYPE_SUPPORTS_BOLD_METHOD_FLAGS
#else
#undef TS_ITYPE_SUPPORTS_BOLD_METHOD_FLAGS
#endif

/* iType Versions 4.3 and higher support FLAGS_OUTLINED_SOFT */
#if  ((MAJOR_VERSION == 4 && MINOR_VERSION >= 300) || MAJOR_VERSION > 4)
#define TS_ITYPE_SUPPORTS_FS_OUTLINED_SOFT
#else
#undef TS_ITYPE_SUPPORTS_FS_OUTLINED_SOFT
#endif

/* iType Versions 4.4 and higher support auto hinting flags */
#if  ((MAJOR_VERSION == 4 && MINOR_VERSION >= 400) || MAJOR_VERSION > 4)
#define TS_ITYPE_SUPPORTS_AUTOHINT_FLAGS
#define TS_ITYPE_SUPPORTS_CLIENT_HEAP
#else
#undef TS_ITYPE_SUPPORTS_AUTOHINT_FLAGS
#undef TS_ITYPE_SUPPORTS_CLIENT_HEAP
#endif

/* iType Versions 4.4 and higher support using a client supplied heap
 * when using internal memory (but not supported with multithread or multiprocess builds) */
#if  ((MAJOR_VERSION == 4 && MINOR_VERSION >= 400) || MAJOR_VERSION > 4) && defined(FS_INT_MEM) && \
    !defined(FS_MULTI_THREAD) && !defined(FS_MULTI_PROCESS)     
#define TS_ITYPE_SUPPORTS_CLIENT_HEAP
#else
#undef TS_ITYPE_SUPPORTS_CLIENT_HEAP
#endif

/* iType Version 5 introduced cmap format 14 variation selector support */
#if MAJOR_VERSION >= 5
#define TS_ITYPE_SUPPORTS_MAP_CHAR_VARIANT
#endif

/* iType Version 5 introduced distance field glyph type */
#if MAJOR_VERSION >= 5
#define TS_ITYPE_SUPPORTS_DISTANCE_FIELD
#endif

#if (((MAJOR_VERSION == 5) && (MINOR_VERSION >= 100)) || (MAJOR_VERSION > 5))
#ifdef TS_RUNTIME_EDGE_RENDER
#ifndef FS_EDGE_RENDER
#pragma message("\n*****************************************************")
#pragma message("\n configuration error.")
#pragma message("\n If TS_RUNTIME_EDGE_RENDER is defined then")
#pragma message("\n FS_EDGE_RENDER must be defined in the iType config file.")
#pragma message("\n*****************************************************")
#error configuration error
#endif
#endif
#else
#ifdef TS_RUNTIME_EDGE_RENDER
#pragma message("\n*****************************************************")
#pragma message("\n configuration error.")
#pragma message("\n itype version does not support run time edge rendering ")
#pragma message("\n TS_RUNTIME_EDGE_RENDER must be undefined in the WTLE config file.")
#pragma message("\n*****************************************************")
#error configuration error
#endif
#endif

/* iType 5.1.2 added new API call FS_get_gpos_scale() */
#if ((MAJOR_VERSION * 1000) + MINOR_VERSION) >= 5102

#define TS_ITYPE_SUPPORTS_FS_GET_GPOS_SCALE

#endif

/* iType 5.2.0 added deferred loading and CMAP fallback support */
#if ((MAJOR_VERSION * 1000) + MINOR_VERSION) >= 5200

#define TS_ITYPE_SUPPORTS_CMAP_FALLBACK

#endif

#if ((MAJOR_VERSION * 1000) + MINOR_VERSION) < 5200

#ifndef TS_DISABLE_CFR
#define TS_DISABLE_CFR
#endif

#endif


#ifdef TS_ENABLE_OPENVG
#ifndef FS_OPENVG
#pragma message("\n*****************************************************")
#pragma message("\n configuration error.")
#pragma message("\n If TS_ENABLE_OPENVG is defined then")
#pragma message("\n FS_OPENVG must be defined in the iType config file.")
#pragma message("\n*****************************************************")
#error configuration error
#else
#include "fs_openvg.h"
#endif
#endif


TS_END_HEADER


#endif /* TSITYPE_H */
