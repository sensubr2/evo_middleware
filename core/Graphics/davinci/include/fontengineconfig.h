/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:			daVinci CDI
  Component:		daVinci Graphics Library for CDI Builds
  CVS Module		middleware/davinciCDI

  $Id: daVinciCONFIG.h,v 1.10 2005/11/08 17:29:54 james Exp $

*************************************************************************** */

#ifndef FONTENGINECONFIG_H
#define FONTENGINECONFIG_H

#include "davinciconfig.h"

/* ***************************************************************************
 * The following defines may be overriden on the command line to configure
 * certain areas of daVinci.
 * **************************************************************************/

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

#ifndef DAVINCI_USER_PALETTE
#define DAVINCI_USER_PALETTE 256
#endif

/* enable window manager */
//sujay - commented WM
//#define DAVINCI_WM

/* allow 32bpp osd modes */
#define DAVINCI_32BPP_OSD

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
/* TODO - fine-tune cache size limitations */
#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED

#define DAVINCI_GLYPH_CACHE_PRIME (509) /* 131 or 509 , 1021 are prime numbers */

#define CALC_L1_CACHE_HASH_INDEX(character,textColor) (uint16_t)( (character + (textColor)%131 )%MAX_FONT_GLYPH_BITMAP_CACHE_SIZE) /* UNIFORMLY DISTRIBUTED */

#define 	MAX_FONT_CACHE_ENTRIES				(256)
#define 	MAX_FONT_CACHE_SIZE					(512 * 1024) /* 512kb cache */
#define     MAX_FONT_GLYPH_BITMAP_CACHE_SIZE    (512)
/* TODO - fine-tune hash table size */
#define 	FONT_CACHE_HASH_SIZE				(128)
#else
#define CALC_L1_CACHE_HASH_INDEX(character,textColor) (0)

#define 	MAX_FONT_CACHE_ENTRIES				(256)
#define 	MAX_FONT_CACHE_SIZE					(512 * 1024) /* 512kb cache */
#define     MAX_FONT_GLYPH_BITMAP_CACHE_SIZE    (128)
/* TODO - fine-tune hash table size */
#define 	FONT_CACHE_HASH_SIZE				(128)

#endif
 

/* JPEG support required? */
//sujay
//#undef DAVINCI_SUPPORT_JPEG

#define DAVINCI_SUPPORT_JPEG

/* The maximum number of window manager clients */
#define DAVINCI_MAX_CLIENTS                     (16)

/********************************************************************
    Hinting Configuration in FontFusion Engine
    define the switch GRAPHICS_FONT_HINTING_AUTO to enable 
    auto hinting for Font Fusion
*********************************************************************/
/* The point size below which font hinting will be enabled in Font Fusion Engine */
#ifndef GRAPHICS_FONT_HINTING_LIMIT
#define GRAPHICS_FONT_HINTING_LIMIT             (12)
#endif

#endif /* FONTENGINECONFIG_H */
