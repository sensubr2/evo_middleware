
#ifndef __PANO_CFG_H__

#define __PANO_CFG_H__



/**
 * This file contains the configuration macros for FFManager. Remember
 * this configuration is additional to what is in config.h.
 */


/*--------------- KBR - added as per demo code <START>------------------*/
/* font fuion layer */
#define ENABLE_T1
#define ENABLE_KERNING
#define ENABLE_STRKCONV 32 /* KBR */
#define ENABLE_AUTO_GRIDDING_CORE
#define ENABLE_T2KS
#define ENABLE_PFR
#define ENABLE_SPD
#define COMPRESSED_INPUT_STREAM
#define ENABLE_SBIT
#define ENABLE_COLORBORDERS
#define ENABLE_BDF
#define ENABLE_32BIT_CACHE_TAG


/* panorama  layer */
#define ENABLE_DYNAMIC_RUNCHANGE
/*#define ENABLE_ARABIC_SHAPING*/
/*#define ENABLE_HEBREW_SHAPING*/
#define ENABLE_INDIC_SHAPING
/*#define ENABLE_BIDIR*/

#define ENABLE_SHAPING

#define ENABLE_BOLDFILTER
#define ENABLE_LCD_OPTION
#define ENABLE_OTF

/* KBR enable when we use *.CFF font files */
/*#define ENABLE_CFF*/
#define ENABLE_EXTENDED_LCD_OPTION
#define ENABLE_T2K_TV_EFFECTS
#define ENABLE_SCRIPT_TO_FONT_MAP

#define PALETTE_BASED_SYSTEM /* KBR */

/*--------------- KBR - added as per demo code <END>------------------*/

#endif /* __PANO_CFG_H__ */

