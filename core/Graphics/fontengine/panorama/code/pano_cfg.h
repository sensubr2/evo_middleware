

#ifndef __PANO_CFG_H__

#define __PANO_CFG_H__



/**
 * This file contains the configuration macros for FFManager. Remember
 * this configuration is additional to what is in config.h.
 */


/*--------------- KBR - added as per demo code <START>------------------*/
/* font fuion layer */
#ifndef PANORAMAV7FONT_USED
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
#ifdef GRAPHICS_PANORAMA_RIGHT_TO_LEFT_LANG_SUPPORT
#define ENABLE_ARABIC_SHAPING
#define ENABLE_HEBREW_SHAPING
#define ENABLE_BIDIR
#endif
#define ENABLE_INDIC_SHAPING
#define ENABLE_SHAPING
#define ENABLE_BOLDFILTER
#define ENABLE_LCD_OPTION
#define ENABLE_OTF
/*#define ENABLE_CFF*/
#define ENABLE_EXTENDED_LCD_OPTION
#define ENABLE_T2K_TV_EFFECTS
#define ENABLE_SCRIPT_TO_FONT_MAP

#define PALETTE_BASED_SYSTEM /* KBR */
#define ENABLE_THAI_SHAPING
#define LLM_MAX_NUM_FONTS GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS
#ifdef GRAPHICS_SET_AUTO_KERNING
#define ENABLE_AUTO_KERNING
#endif
#define ENABLE_OTF_PREPROCESSING

#else /* Panorama V7 Configuration. */

#define ENABLE_PANORAMA_PROFILE
#define ENABLE_TTF_FONT
#define ENABLE_OTF
#define ENABLE_SCRIPT_TO_FONT_MAP
#define PALETTE_BASED_SYSTEM /* KBR */
#define ENABLE_DROPOUT_ADAPTATION 0
#define ENABLE_LLM_TERMINATION_STYLE
#define ENABLE_LLE_STRING_METRICS
#define ENABLE_TELUGU_SHAPING
#define ENABLE_TAMIL_SHAPING
#define ENABLE_OTF_PREPROCESSING
#define ENABLE_CHARACTER_DYNAMIC_COMPOSITION
#ifdef GRAPHICS_PANORAMA_RIGHT_TO_LEFT_LANG_SUPPORT
#define ENABLE_ARABIC_SHAPING
#define ENABLE_HEBREW_SHAPING
#define ENABLE_BIDIR
#endif //end of ifdef GRAPHICS_PANORAMA_RIGHT_TO_LEFT_LANG_SUPPORT

#ifndef ENABLE_TRUE_COLOR_GLYPH
/*Panorama V7 TINY_PROFILE configuration is below */
#define ENABLE_TINY_PROFILE
#define LLM_COLOR_FORMAT_GRAY

#else /* ENABLE_TRUE_COLOR_GLYPH*/

/*Panorama V7 configuration for Outline/Border support is below */
//Border will not work in TINY PROFILE(ENABLE_TINY_PROFILE must be disabled for outline)

#define ENABLE_CFF /* Defining this to enable OTF font support. This define is not related to border, but enabling this may result in more memory requirement. so not not enabling it for TINY_PROFILE  */

#define ENABLE_AUTO_GRIDDING_CORE
#define ENABLE_NEW_RUN_CALLBACK
#define ENABLE_KERNING
#define ENABLE_FONT_STRING
#define ENABLE_SBIT
#define ENABLE_LLE_UNICODE_STRING
#define ENABLE_LLE_ASCII_STRING
#define ENABLE_LLMANAGER_NEWDELETE
#define ENABLE_INDIC_SHAPING
#define ENABLE_SHAPING
#define ENABLE_OTF_GSUB
#define ENABLE_OTF_GPOS
#define ENABLE_CACHE
#define ENABLE_32BIT_CACHE_TAG
#define ENABLE_DEVANAGIRI_SHAPING
#define ENABLE_COLORBORDERS
#define ENABLE_BDF
#define ENABLE_T1
#define ENABLE_STRKCONV 32 /* KBR */
#define ENABLE_T2KS
#define ENABLE_PFR
#define ENABLE_SPD
#define COMPRESSED_INPUT_STREAM
#define ENABLE_BOLDFILTER
#define ENABLE_LCD_OPTION
#define ENABLE_EXTENDED_LCD_OPTION
/* below is needed for border */
#define ENABLE_T2K_TV_EFFECTS
#define ENABLE_EXTRA_RUN_PROPS
#define ENABLE_LLE_RUNITER
#define ENABLE_OUTLINEFILTER
/*Define below ones for 4 byte buffer */
#define LLM_COLOR_LAYOUT_A8R8G8B8
#define LLM_COLOR_FORMAT_RGB
/* Define below one to set set alpha/transparency level in panorama while generating glyph */
#define ENABLE_RUN_LEVEL_ALPHA
/* Define below one to remove background from Glyph */
#define GLYPH_WITHOUT_BACKGROUND

#endif /*End: ENABLE_TRUE_COLOR_GLYPH*/

#endif
/*--------------- KBR - added as per demo code <END>------------------*/

#endif /* __PANO_CFG_H__ */



/* PANORAMAFONT_USED */
