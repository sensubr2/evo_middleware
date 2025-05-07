/*
 * LLMFilter.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMFilter.h,v 1.16 2011/04/07 09:51:47 manish Exp $
 * Font Fusion Copyright (c) 1989-2004 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Lokesh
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

#ifndef __LLMFILTER_HEADER__
#define __LLMFILTER_HEADER__



#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include FF_T2K_HEADER
#include FF_CACHEMANAGER_HEADER
#include FF_T2KEXTRA_HEADER
#include LLM_LLMTYPES_HEADER

#ifndef ENABLE_TINY_PROFILE



#ifdef USE_FF_LINE_FILTER
#ifndef ENABLE_UNDERLINEFILTER
#error COMPILE Error: Enable ENABLE_UNDERLINEFILTER from config.h
#endif 
#endif 

typedef struct
{

   
	LLMFontStyle fontStyle;
#ifdef ENABLE_BOLDFILTER
   
	T2K_BoldFilterParams boldParams;
#endif 

#ifdef USE_FF_LINE_FILTER
	T2K_UnderLineFilterParams lineParams;
#endif 

#ifndef LLM_NO_COLOR_LCD_FILTERS

#ifdef ENABLE_T2K_TV_EFFECTS
   
	T2K_TVFilterParams tvfilterParams;
#endif 

#ifdef ENABLE_COLORBORDERS
	T2K_BorderFilerParams borderParams;
#endif 

#endif 

#ifdef ENABLE_OUTLINEFILTER
	T2K_OutlineFilterParams outlineParams;
#endif 

#ifdef ENABLE_GLOWFILTER
	T2K_GlowFilerParams glowParams;
#endif 

#ifdef ENABLE_USER_FILTERS
	LLMUserFilter llmUserFilter;
#endif 

	uint32 filterTag;

} FilterParam;



typedef enum
{
	BoldStyleFilterTagID
#ifdef ENABLE_T2K_TV_EFFECTS
	, LShadowStyleFilterTagID
	, RShadowStyleFilterTagID
	, EmbossedStyleFilterTagID
	, EngravedStyleFilterTagID
#endif 
#ifdef ENABLE_COLORBORDERS
	, BorderStyleFilterTagID
#endif 
#ifdef ENABLE_OUTLINEFILTER
	, OutlineStyleFilterTagID
#endif 
#ifdef ENABLE_GLOWFILTER
	, TextGlowStyleFilterTagID
#endif 
#if USE_FF_LINE_FILTER
#ifdef ENABLE_UNDERLINEFILTER
	, StrikeStyleFilterTagID
	, UnderlineStyleFilterTagID
#endif 
#endif 
#ifdef ENABLE_USER_FILTERS
	, UserStyleFilterTagID
#endif 
#ifdef ENABLE_FLICKER_FILTER
	, FlickerFilterTagID
#endif 
}StyleFilterTagsID;



typedef enum
{
	BoldStyleFilterTag     =  1 << BoldStyleFilterTagID
#ifdef ENABLE_T2K_TV_EFFECTS
	, LShadowStyleFilterTag  =  1 << LShadowStyleFilterTagID
	, RShadowStyleFilterTag  =  1 << RShadowStyleFilterTagID
	, EmbossedStyleFilterTag =  1 << EmbossedStyleFilterTagID
	, EngravedStyleFilterTag =  1 << EngravedStyleFilterTagID
#endif 
#ifdef ENABLE_COLORBORDERS
	, BorderStyleFilterTag  =  1 << BorderStyleFilterTagID
#endif 
#ifdef ENABLE_OUTLINEFILTER
	, OutlineStyleFilterTag	=  1 << OutlineStyleFilterTagID
#endif 

#ifdef ENABLE_GLOWFILTER
	, TextGlowStyleFilterTag = 1 << TextGlowStyleFilterTagID
#endif 

#if USE_FF_LINE_FILTER
#ifdef ENABLE_UNDERLINEFILTER
	, StrikeStyleFilterTag   =  1 << StrikeStyleFilterTagID
	, UnderlineStyleFilterTag=  1 << UnderlineStyleFilterTagID
#endif 
#endif 

#ifdef ENABLE_USER_FILTERS
	, UserStyleFilterTag = 1 << UserStyleFilterTagID
#endif 

#ifdef ENABLE_FLICKER_FILTER
	, FlickerFilterTag       =  1 << FlickerFilterTagID
#endif 

}StyleFilterTags;

#ifdef __cplusplus
extern "C" {
#endif

void LLMFilterFunction( T2K *t, void *params );

#ifdef __cplusplus
}
#endif 

#endif 
#endif 



