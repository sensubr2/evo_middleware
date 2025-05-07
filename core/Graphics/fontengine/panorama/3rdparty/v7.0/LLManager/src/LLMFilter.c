/*
 * LLMFilter.c
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMFilter.c,v 1.16 2011/04/15 12:40:09 manish Exp $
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

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_LLMFILTER_HEADER

#ifndef ENABLE_TINY_PROFILE
void
LLMFilterFunction( T2K *t2k, void *param )
{

	register FilterParam * filterParam = (FilterParam*)param;
	uint32 fTag = filterParam->filterTag;

	if(fTag != 0)
	{
		register int lastVal;
		
		lastVal = t2k->okForFilterToTalkToCache;
		t2k->okForFilterToTalkToCache = 0;

#ifdef ENABLE_FLICKER_FILTER
		
		if(filterParam->fontStyle & LLMFontFlickerFilter)
		{
			fTag &= ~FlickerFilterTag;

			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}

			T2K_FlickerFilterExample(t2k, (void *) (NULL));
		}
#endif 

#ifdef ENABLE_BOLDFILTER
		if( filterParam->fontStyle & LLMFontBold)
		{
			fTag &= ~BoldStyleFilterTag;
			
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			T2K_CreateBoldCharacter(t2k, &filterParam->boldParams);
		}
#endif 
#ifdef USE_FF_LINE_FILTER
		if( filterParam->fontStyle & FontUnderlined)
		{
			fTag &= ~StrikeStyleFilterTag;
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			filterParam->lineParams.isUnderline = 1;
			T2K_CreateUnderlineCharacter(t2k, &filterParam->lineParams);
		}
		
		if( filterParam->fontStyle & FontStrikethrough)
		{
			fTag &= ~UnderlineStyleFilterTag;
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			filterParam->lineParams.isUnderline = 0;
			T2K_CreateUnderlineCharacter(t2k, &filterParam->lineParams);
		}
#endif 

#ifdef ENABLE_OUTLINEFILTER
		
		if(filterParam->fontStyle & LLMFontOutlined)
		{
			fTag &= ~OutlineStyleFilterTag;
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			T2K_CreateOutlineCharacter (t2k, &filterParam->outlineParams);
			
		}
#endif 

#ifdef ENABLE_USER_FILTERS
		if((filterParam->fontStyle & LLMFontUserFilter) && (filterParam->llmUserFilter.filterMethod != NULL))
		{
			fTag &= ~UserStyleFilterTag;
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			filterParam->llmUserFilter.filterMethod(t2k, filterParam->llmUserFilter.param);
		}
#endif 
		
#ifndef LLM_NO_COLOR_LCD_FILTERS
#ifdef ENABLE_T2K_TV_EFFECTS
		if((filterParam->fontStyle & (LLMFontLeftShadowed | LLMFontRightShadowed | LLMFontEmbossed | LLMFontEngraved )))
		{
			fTag &= ~(LShadowStyleFilterTag | RShadowStyleFilterTag | EmbossedStyleFilterTag | EngravedStyleFilterTag);
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			T2K_TV_Effects(t2k, &filterParam->tvfilterParams);
		}
#endif 
#ifdef ENABLE_COLORBORDERS
		if(filterParam->fontStyle & LLMFontBordered)
		{
			fTag &= ~BorderStyleFilterTag;
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			T2K_CreateBorderedCharacter (t2k, &filterParam->borderParams);
			
		}
#endif 

#ifdef ENABLE_GLOWFILTER
		if(filterParam->fontStyle & LLMFontGlow)
		{
			fTag &= ~TextGlowStyleFilterTag;
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			T2K_CreateGlowCharacter (t2k, &filterParam->glowParams);
			
		}
#endif 
		
#endif 

	}

}
#endif 


