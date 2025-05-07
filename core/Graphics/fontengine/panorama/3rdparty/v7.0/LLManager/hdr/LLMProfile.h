/*
 * LLMProfile.h
 * $Header: $
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Himanshu
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */
 
#ifndef __LLM_PROFILE_HEADER__
#define __LLM_PROFILE_HEADER__
 
#ifdef ENABLE_PANORAMA_PROFILE
 
/*** #1 ***/
/**
 * Mininum Configuration in which Panorama can render and Layout Indic (Devanagari) and Latin. This is 
 * useful for cases where bare minimum features of Panorama are needed.
 * Note: Cache manager files should not be included while building for Tiny Profile. In MakeFile (layout/demo/lib) change
 * "ff: core cm" to "ff: core"
 * Also disable "ENABLE_NATIVE_TT_HINTS", "ENABLE_CACHING_EBLC", "ENABLE_MEM_VALIDATION", "ENABLE_T2_SEAC", "ENABLE_SBIT" In FF config.h
 * Using OTF BDF font only save 10kb (pls ENABLE_EXTENDED_BDF and disable "ENABLE_TTF_FONT" and "ENABLE_FONT_STRING" in config.h
 */
/* #define ENABLE_TINY_PROFILE */

/*** #2 ***/
/**
 * Configuration for STB boxes, enabling this macro enables script and feature support which is generally used by STB box
 * OEM.
 */
/* #define ENABLE_STB_PROFILE */


/*** #3 ***/
/**
 * Configuration for Normal and smartphone, this enables features, scrippt which are mostly used and required for Applications build for Phone kind of platform.
 */
/* #define ENABLE_PHONE_PROFILE */
 
/*** #4 ***/
/**
 * Deskop profile which enables user to develop high end Applictaion, in this all Macro of Panorama are ON which gives
 * access to all API and advance features to user.
 */
/* #define ENABLE_DESKTOP_PROFILE */

/*** #5 ***/
/**
 * Advance features like Avoid Rectangle, Widget support are defined under this profile. These are not required for normal
 * desktop Applictaions.
 */
/* #define ENABLE_EXTENDED_DESKTOP_PROFILE */



/* -----------------------------------------------------------------------------------
 *     *****    DO NOT MAKE ANY CHANGES BEYOND THIS.     *****
 *            All the definitions further are internal.
 * -----------------------------------------------------------------------------------
 */
 
/*** #1 ***/
#ifdef ENABLE_TINY_PROFILE

#define ENABLE_LLMANAGER_NEWDELETE
#define ENABLE_INDIC_SHAPING
#define ENABLE_SHAPING
//#define LLM_COLOR_FORMAT_MONO
#define ENABLE_OTF_GSUB
#define ENABLE_OTF_GPOS
#define ENABLE_CACHE
#define ENABLE_32BIT_CACHE_TAG

/* Input Format Suported in this Profile */
#define ENABLE_LLE_UNICODE_STRING

/* Script Supported in this profile */
#define ENABLE_DEVANAGIRI_SHAPING

#if (defined ENABLE_STB_PROFILE) || (defined ENABLE_PHONE_PROFILE) || (defined ENABLE_DESKTOP_PROFILE)
	#error COMPILE ERROR: Only One Profile Can be ON at one Time !!!
#endif /* (defined ENABLE_STB_PROFILE) || (defined ENABLE_PHONE_PROFILE) || (defined ENABLE_DESKTOP_PROFILE) */

#endif /* ENABLE_TINY_PROFILE */

/*** #2 ***/
#ifdef ENABLE_STB_PROFILE

#define ENABLE_LLMANAGER_NEWDELETE
#define ENABLE_FONT_FILE_SUPPORT
#define ENABLE_AUTO_GRIDDING_CORE
#define ENABLE_32BIT_CACHE_TAG
#define ENABLE_OTF_PREPROCESSING
#define ENABLE_INDIC_SHAPING
#define ENABLE_SHAPING
#define ENABLE_LLM_TERMINATION_STYLE
#define ENABLE_LLE_STRING_METRICS
#define ENABLE_BIDIR
#define LLM_USE_SEAT_BELTS
#define ENABLE_LLE_UNICODE_STRING
#define ENABLE_SCRIPT_TO_FONT_MAP
#define ENABLE_BIDIR
#define ENABLE_OTF_GSUB
#define ENABLE_OTF_GPOS
#define LLM_COLOR_FORMAT_RGB
#define LLM_COLOR_LAYOUT_R8G8B8
#define ENABLE_CACHE

/* Input Format Suported in this Profile */
#define ENABLE_LLE_UNICODE_STRING
#define ENABLE_LLE_UTF8_STRING

/* Script Supported in this profile */
#define ENABLE_DEVANAGIRI_SHAPING
#define ENABLE_BENGALI_SHAPING
#define ENABLE_GUJRATI_SHAPING
#define ENABLE_GURMUKHI_SHAPING
#define ENABLE_KANNADA_SHAPING
#define ENABLE_MALAYALAM_SHAPING
#define ENABLE_ORIYA_SHAPING
#define ENABLE_TAMIL_SHAPING
#define ENABLE_TELUGU_SHAPING
#define ENABLE_ARABIC_SHAPING

#if (defined ENABLE_TINY_PROFILE) || (defined ENABLE_PHONE_PROFILE) || (defined ENABLE_DESKTOP_PROFILE)
	#error COMPILE ERROR: Only One Profile Can be ON at one Time !!!
#endif /* #if (defined ENABLE_TINY_PROFILE) || (defined ENABLE_PHONE_PROFILE) || (defined ENABLE_DESKTOP_PROFILE) */

#endif /* ENABLE_STB_PROFILE */


/*** #3 ***/
#ifdef ENABLE_PHONE_PROFILE

#define ENABLE_LLMANAGER_NEWDELETE
#define ENABLE_LLE_RUNITER
#define ENABLE_FONT_FILE_SUPPORT
#define ENABLE_AUTO_GRIDDING_CORE
#define ENABLE_32BIT_CACHE_TAG
#define ENABLE_OTF_PREPROCESSING
#define ENABLE_INDIC_SHAPING
#define ENABLE_SHAPING
#define ENABLE_LLM_TERMINATION_STYLE
#define ENABLE_LLE_STRING_METRICS
#define ENABLE_BIDIR
#define LLM_USE_SEAT_BELTS
#define ENABLE_LLE_UNICODE_STRING
#define ENABLE_SCRIPT_TO_FONT_MAP
#define ENABLE_OTF_GSUB
#define ENABLE_OTF_GPOS
#define LLM_COLOR_FORMAT_RGB
#define LLM_COLOR_LAYOUT_R8G8B8
#define ENABLE_BIDIR
#define ENABLE_UDB_SUPPORT
#define ENABLE_NEW_RUN_CALLBACK
#define ENABLE_DYNAMIC_RUNCHANGE
#define ENABLE_INTERCHAR_SPACING
#define ENABLE_DYNAMIC_RUNCHECK
#define ENABLE_DYNAMIC_COLOR
#define ENABLE_ALPHA_CHANNEL
#define ENABLE_LINES_STYLES
#define ENABLE_EXTRA_RUN_PROPS
#define ENABLE_MULTIMODE_GLYPH_CACHING
#define ENABLE_RUNTIME_METRICSCHECK
#define ENABLE_LLM_TERMINATION_STYLE
#define ENABLE_SPACE_WRAP
#define LLM_USE_SEAT_BELTS
#define ENABLE_UNICODE_IMAGE_MAPPING
#define ENABLE_RUN_ANTIALIASED
#define ENABLE_EXTENDED_MIRROR_SUPPORT
#define ENABLE_ACCURATE_DYNAMIC_METRICS
#define ENABLE_CACHE
#define ENABLE_FORMATTING_UNICODE_SUPPORT
#define ENABLE_RUNDATA_CACHE
#define ENABLE_GRACEFUL_HANDLING
#define ENABLE_CACHE

/* Input Format Suported in this Profile */
#define ENABLE_LLE_UNICODE_STRING
#define ENABLE_LLE_ASCII_STRING
#define ENABLE_LLE_UTF8_STRING
#define ENABLE_LLE_UTF16_STRING

/* Script Supported in this profile */
#define ENABLE_DEVANAGIRI_SHAPING
#define ENABLE_BENGALI_SHAPING
#define ENABLE_GUJRATI_SHAPING
#define ENABLE_GURMUKHI_SHAPING
#define ENABLE_KANNADA_SHAPING
#define ENABLE_MALAYALAM_SHAPING
#define ENABLE_ORIYA_SHAPING
#define ENABLE_TAMIL_SHAPING
#define ENABLE_TELUGU_SHAPING
#define ENABLE_ARABIC_SHAPING

#ifndef ENABLE_FRACTIONAL_SIZE
	#error COMPILE ERROR: Macro ENABLE_FRACTIONAL_SIZE should be ON for ENABLE_PHONE_PROFILE
#endif /* ENABLE_FRACTIONAL_SIZE */

#if (defined ENABLE_TINY_PROFILE) || (defined ENABLE_STB_PROFILE) || (defined ENABLE_DESKTOP_PROFILE)
	#error COMPILE ERROR: Only One Profile Can be ON at one Time !!!
#endif /* #if (defined ENABLE_TINY_PROFILE) || (defined ENABLE_STB_PROFILE) || (defined ENABLE_DESKTOP_PROFILE) */

#endif /* ENABLE_PHONE_PROFILE */


/*** #4 ***/
#ifdef ENABLE_DESKTOP_PROFILE

#define ENABLE_LLMANAGER_NEWDELETE
#define ENABLE_LLE_RUNITER
#define ENABLE_FONT_FILE_SUPPORT
#define ENABLE_AUTO_GRIDDING_CORE
#ifndef ENABLE_32BIT_CACHE_TAG
#define ENABLE_32BIT_CACHE_TAG
#endif
#define ENABLE_OTF_PREPROCESSING
#define ENABLE_INDIC_SHAPING
#define ENABLE_SHAPING
#define ENABLE_LLM_TERMINATION_STYLE
#define ENABLE_LLE_STRING_METRICS
#define ENABLE_BIDIR
#define LLM_USE_SEAT_BELTS
#define ENABLE_LLE_UNICODE_STRING
#define ENABLE_SCRIPT_TO_FONT_MAP
#define ENABLE_BIDIR
#define ENABLE_UDB_SUPPORT
#define ENABLE_NEW_RUN_CALLBACK
#define ENABLE_USER_LINEBREAK
#define ENABLE_DYNAMIC_RUNCHANGE
#define ENABLE_INTERCHAR_SPACING
#define ENABLE_DYNAMIC_RUNCHECK
#define ENABLE_DYNAMIC_COLOR
#define ENABLE_ALPHA_CHANNEL
#define ENABLE_PARAGRAPH_SPECIFIC_PROPERTIES
#define ENABLE_LINES_STYLES
#define ENABLE_EXTRA_RUN_PROPS
#define ENABLE_TAB_PROCESSING
#define ENABLE_MULTIMODE_GLYPH_CACHING
#define ENABLE_RUNTIME_METRICSCHECK
#define ENABLE_LLM_TERMINATION_STYLE
#define ENABLE_SPACE_WRAP
#define LLM_USE_SEAT_BELTS
#define ENABLE_UNICODE_IMAGE_MAPPING
#define ENABLE_RUN_ANTIALIASED
#define ENABLE_EXTENDED_MIRROR_SUPPORT
#define ENABLE_ACCURATE_DYNAMIC_METRICS
#define ENABLE_DYNAMIC_BIDI_CONTROL
#define ENABLE_CACHE
#define ENABLE_FORMATTING_UNICODE_SUPPORT
#define ENABLE_RUNDATA_CACHE
#define ENABLE_UNICODE_LINE_BREAKING
#define ENABLE_PREV_LINE_LAYOUT
#define ENABLE_GRACEFUL_HANDLING1
#define ENABLE_OTF_FULL
#define LLM_COLOR_FORMAT_RGB
#define LLM_COLOR_LAYOUT_R8G8B8
#define ENABLE_CACHE

/* Input Format Suported in this Profile */
#define ENABLE_LLE_UNICODE_STRING
#define ENABLE_LLE_ASCII_STRING
#define ENABLE_LLE_UTF8_STRING
#define ENABLE_LLE_UTF16_STRING

/* Script Supported in this profile */
#define ENABLE_DEVANAGIRI_SHAPING
#define ENABLE_BENGALI_SHAPING
#define ENABLE_GUJRATI_SHAPING
#define ENABLE_GURMUKHI_SHAPING
#define ENABLE_KANNADA_SHAPING
#define ENABLE_MALAYALAM_SHAPING
#define ENABLE_ORIYA_SHAPING
#define ENABLE_TAMIL_SHAPING
#define ENABLE_TELUGU_SHAPING
#define ENABLE_TIBETAN_SHAPING
#define ENABLE_SINHALA_SHAPING
#define ENABLE_ARABIC_SHAPING
#define ENABLE_THAI_SHAPING

#if (defined ENABLE_TINY_PROFILE) || (defined ENABLE_STB_PROFILE) || (defined ENABLE_PHONE_PROFILE)
	#error COMPILE ERROR: Only One Profile Can be ON at one Time !!!
#endif /* #if (defined ENABLE_TINY_PROFILE) || (defined ENABLE_STB_PROFILE) || (defined ENABLE_PHONE_PROFILE) */

#endif /* ENABLE_DESKTOP_PROFILE */


/*** #5 ***/
#ifdef ENABLE_EXTENDED_DESKTOP_PROFILE

#define ENABLE_LLM_EXTENSION
#define ENABLE_GLYPH_ITERATOR
#define ENABLE_GLYPH_OBJ
#define ENABLE_MANUAL_OTF
#define ENABLE_CHAR_TRANSFORMATION
#define ENABLE_RUN_LEVEL_OTF
#define ENABLE_RUN_LEVEL_ALPHA
#define ENABLE_USER_FILTERS
#define ENABLE_AVOID_RECTS
#define ENABLE_LLM_WIDGET_SUPPORT
#define ENABLE_LINE_COLOR
#define ENABLE_FLOATING_OBJECT
#define ENABLE_ANCHOR_RUN

#ifndef ENABLE_DESKTOP_PROFILE
	#error COMPILE ERROR: Macro ENABLE_DESKTOP_PROFILE should be ON for ENABLE_EXTENDED_DESKTOP_PROFILE
#endif /* ENABLE_DESKTOP_PROFILE */

#endif /* ENABLE_EXTENDED_DESKTOP_PROFILE */

#endif /* ENABLE_PANORAMA_PROFILE */
#endif /* __LLM_PROFILE_HEADER__ */
 
/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *    $Header: $
 *
 *    $Log: $
 *
 *
 ******************************************************************************/
