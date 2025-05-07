/*
 * LLMFilter.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMFilter.h,v 1.11 2007/11/12 04:47:57 himanshu Exp $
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
#include "llconfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include FF_T2K_HEADER
#include FF_CACHEMANAGER_HEADER
#include FF_T2KEXTRA_HEADER
#include LLM_LLMTYPES_HEADER





#ifdef USE_FF_LINE_FILTER
#ifndef ENABLE_UNDERLINEFILTER
#error COMPILE Error: Enable ENABLE_UNDERLINEFILTER from config.h
#endif 
#endif 

typedef struct
{

   
	LLMFontStyle fontStyle;

   
	T2K_BoldFilterParams boldParams;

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
	uint8 filterTag;

} FilterParam;



typedef enum
{
	BoldStyleFilterTag     =  1 << 0
#ifdef ENABLE_T2K_TV_EFFECTS
	, LShadowStyleFilterTag  =  1 << 1
	, RShadowStyleFilterTag  =  1 << 2
	, EmbossedStyleFilterTag =  1 << 3
	, EngravedStyleFilterTag =  1 << 4
#endif 
#ifdef ENABLE_COLORBORDERS
	, BorderStyleFilterTag  =  1 << 5
#endif 
#ifdef ENABLE_OUTLINEFILTER
	, OutlineStyleFilterTag	=  1 << 6
#endif 
#if USE_FF_LINE_FILTER
#ifdef ENABLE_UNDERLINEFILTER
	, StrikeStyleFilterTag   =  1 << 7
	, UnderlineStyleFilterTag=  1 << 8
#endif 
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



