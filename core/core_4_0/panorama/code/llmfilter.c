/*
 * LLMFilter.c
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMFilter.c,v 1.11 2007/09/13 09:18:14 ljoshi Exp $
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

#include "pano_cfg.h"
#ifndef LLM_LLCONFIG_HEADER
#include "llconfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_LLMFILTER_HEADER

void
LLMFilterFunction( T2K *t2k, void *param )
{

	register FilterParam * filterParam = (FilterParam*)param;
	uint8 fTag = filterParam->filterTag;

	if(fTag != 0)
	{
		register int lastVal;
		
		lastVal = t2k->okForFilterToTalkToCache;
		t2k->okForFilterToTalkToCache = 0;
		
		if( filterParam->fontStyle & LLMFontBold)
		{
			fTag &= ~BoldStyleFilterTag;
			
			
			if(fTag == 0)
			{
				t2k->okForFilterToTalkToCache = lastVal;
			}
			
			T2K_CreateBoldCharacter(t2k, &filterParam->boldParams);
		}
		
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
		
#endif 
	}

}



