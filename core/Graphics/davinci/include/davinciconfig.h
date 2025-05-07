/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciCONFIG.h,v 1.10 2005/11/08 17:29:54 james Exp $

*************************************************************************** */

#ifndef DAVINCICONFIG_H
#define DAVINCICONFIG_H

#include "davincidebug.h"

/* ***************************************************************************
 * The following defines may be overriden on the command line to configure
 * certain areas of daVinci.
 * **************************************************************************/
#if !defined (GRAPHICS_CANVAS_CACHE_RESERVED_SIZE) || !defined (GRAPHICS_CMM_PARTITION_USED)
#ifdef GRAPHICS_CANVAS_CACHE_RESERVED_SIZE
#undef GRAPHICS_CANVAS_CACHE_RESERVED_SIZE
#endif
#define GRAPHICS_CANVAS_CACHE_RESERVED_SIZE (0)
#endif

#if !defined (GRAPHICS_NETFRONT_MEMORY_SIZE) || !defined (GRAPHICS_CMM_PARTITION_USED)
#ifdef GRAPHICS_NETFRONT_MEMORY_SIZE
#undef GRAPHICS_NETFRONT_MEMORY_SIZE
#endif
#define GRAPHICS_NETFRONT_MEMORY_SIZE (0)
#endif

#if !defined (GRAPHICS_WATERMARK_MEMORY_SIZE) || !defined (GRAPHICS_CMM_PARTITION_USED)
#ifdef GRAPHICS_WATERMARK_MEMORY_SIZE
#undef GRAPHICS_WATERMARK_MEMORY_SIZE
#endif
#define GRAPHICS_WATERMARK_MEMORY_SIZE (0)
#endif

#ifndef GRAPHICS_NETFLIX_PIXMAP_CONTIG_MEM_SIZE
#define GRAPHICS_NETFLIX_PIXMAP_CONTIG_MEM_SIZE (0)
#endif

#ifndef GRAPHICS_WEBKIT_PIXMAP_CONTIG_MEM_SIZE
#define GRAPHICS_WEBKIT_PIXMAP_CONTIG_MEM_SIZE (0)
#endif

#ifndef		DAVINCI_HEAP_MAX
/*TODO: verify the size of heap required */
#define		DAVINCI_HEAP_MAX					(12000*1024)
#endif

#ifndef		DAVINCI_HEAP_MIN_RATIO
#define		DAVINCI_HEAP_MIN_RATIO				(50)
#endif

#ifndef		DAVINCI_HEAP_SCRATCH_RATIO
#define		DAVINCI_HEAP_SCRATCH_RATIO			(1)
#endif

#ifndef		DAVINCI_HEAP_SCRATCH_RATIO_FOR_TRUE_COLOR_GLYPH
#define		DAVINCI_HEAP_SCRATCH_RATIO_FOR_TRUE_COLOR_GLYPH			(3)
#endif

#ifndef DAVINCI_USER_PALETTE
#define DAVINCI_USER_PALETTE 256
#endif

/* allow 32bpp osd modes */
#define DAVINCI_32BPP_OSD

/* Adjust the thinkness of underline */
#ifndef GRAPHICS_UNDERLINE_THICKNESS
#define GRAPHICS_UNDERLINE_THICKNESS (1)
#endif

/* Adjust the thinkness of strikethrough */
#ifndef GRAPHICS_STRIKETHROUGH_THICKNESS
#define GRAPHICS_STRIKETHROUGH_THICKNESS (1)
#endif

/* Adjust the underline-offset ie., relative distance between text and underline */
#ifndef GRAPHICS_UNDERLINE_OFFSET
#define GRAPHICS_UNDERLINE_OFFSET (1)
#endif

/* Adjust the refresh task's delay period */
#ifndef GRAPHICS_REFRESH_FORCED_DELAY_IN_TICKS
#define GRAPHICS_REFRESH_FORCED_DELAY_IN_TICKS (1)
#endif


/* allow queuing of events */
#undef DAVINCI_EVENTQUEUE

/* Define to allow transparent blend blitting - where images can be
   overlayed on the same plane */
/* It is very slow, so should only be used as a last resort */
/* #define ALLOW_BLIT_TRANSPARENT_BLEND  */

/* ***************************************************************************
 * The following defines are fixed in this file and cannot be overriden by
 * the make. Changing these may adversly affect daVinci and should be performed
 * as a source checkin.
 * **************************************************************************/

#define 	MAX_STORED_KEY_EVENTS				(16)

#define		EVENTQUEUE_DEPTH					(1024)

/**
 * Maximum limit - since the worst case OSD is 8 bit and we use OSD2
 * as the Z-Buffer.
 */
#define		MAX_WINDOWS							(254)

/**
 * daVinciFM font management config - left in this section for now.
 */
#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED
#define 	MAX_FONT_CACHE_ENTRIES				(512)
#define 	MAX_FONT_CACHE_SIZE					(1024 * 1024) /* 1024kb cache */
#define 	FONT_CACHE_HASH_SIZE				(512)
#else
/* TODO - fine-tune cache size limitations */
#define 	MAX_FONT_CACHE_ENTRIES				(256)
#define 	MAX_FONT_CACHE_SIZE					(512 * 1024) /* 512kb cache */
/* TODO - fine-tune hash table size */
#define 	FONT_CACHE_HASH_SIZE				(128)

#endif
/* JPEG support required? */
#ifndef DAVINCI_SUPPORT_JPEG		/*To remove warning because of redefinition*/
#define DAVINCI_SUPPORT_JPEG
#endif

/* The maximum number of window manager clients */
#define DAVINCI_MAX_CLIENTS                     (16)

/* PALETTE mode   */
#define OSD_PIXEL_FORMAT_PALETTE (8)

/***********Graphics Benchmarking Report*************/

#ifdef GRAPHICS_PERFORMANCE_REPORT
#define    GRAPHICS_PERFORMANCE_REPORT_SET_BLITTER_USAGE(useBlitter) useBlitter = guseBlitter

#define    GRAPHICS_PERFORMANCE_REPORT_TRIGGER   do { \
            static uint32_t ticks = 0;\
            static BOOLEAN  trigger_flag = TRUE;\
            APIGetOSTime(&ticks);\
            if(ticks > 2*60*100 && trigger_flag)\
            {\
                testing();\
                trigger_flag = FALSE;\
            }\
        }while(0);
#define DEBUG_INFO(X) printf X;


extern BOOLEAN  guseBlitter;
void testing(void);
static void Blitter_Vs_SoftwareResizing_Test(ULONG zoom_percent);
static void fillTest(void);
static void Blitter_Vs_SoftwareBlitting_Test(void);
static void copyTest(void);
#else/*GRAPHICS_PERFORMANCE_REPORT*/
#define    GRAPHICS_PERFORMANCE_REPORT_SET_BLITTER_USAGE(useBlitter)
#define    GRAPHICS_PERFORMANCE_REPORT_TRIGGER
#define    DEBUG_INFO(X)
#endif

#ifdef GRAPHICS_BLITTER_DIMENSIONS_TEST

void BlitterCopyAreaRectWidthThresholdTest(void);

void BlitterCopyAreaRectHeightThresholdTest(void);

#endif
/***************************************************/
#endif /* DAVINCICONFIG_H */


