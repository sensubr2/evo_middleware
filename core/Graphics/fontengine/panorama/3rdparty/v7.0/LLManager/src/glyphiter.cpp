/*
 * glyphiter.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/glyphiter.cpp,v 1.12 2012/02/06 06:58:14 mgupta Exp $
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
#include LLM_GLYPHITER_HEADER
#include LLM_LLMANAGER_HEADER

#if defined (ENABLE_LLE) && defined ENABLE_GLYPH_ITERATOR

#ifdef ENABLE_DYNAMIC_COLOR

uint32 GlyphIter::getColorValARGB(uint8 oldR, uint8 oldG, uint8 oldB, uint32 alpha, uint32 baseARGB)
{
	uint32 color = 0x00ffffff; 

	if(this->llManager->colorLayout == LLMColorLayout_R8G8B8)																																		
	{																																													
		LLM_MEM_BUF_TYPE_888 newColor;																																					
		LLM_MEM_BUF_TYPE_888 oldColor;																																					
	
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_888 tempForeColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_888 tempBackColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(oldR, oldG, oldB);
			color = (uint32)oldColor;
		
			if(alpha != 0)
			{				
				newColor = (LLM_MEM_BUF_TYPE_888) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 888, RGB);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,888,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,888,RGB))))										
				{																																											
					color =  (uint32)newColor;																																				
				} 	
			}
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_888 tempForeColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_888 tempBackColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(oldR, oldG, oldB);																									
			color = (uint32)oldColor;
		
			if(alpha != 0)
			{				
				newColor = (LLM_MEM_BUF_TYPE_888) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 888, BGR);											
				
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,888,BGR) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,888,BGR))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			} 																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R6G6B6)																																	
	{																																													
		LLM_MEM_BUF_TYPE_666 newColor;																																					
		LLM_MEM_BUF_TYPE_666 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_666 tempForeColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_666 tempBackColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(oldR, oldG, oldB);
			color = (uint32)oldColor;
			
			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_666) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 666, RGB);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,666,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,666,RGB))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			} 																																										
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_666 tempForeColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_666 tempBackColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(oldR, oldG, oldB);																									
			color = (uint32)oldColor;

			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_666) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundB, alpha), 666, BGR);											
				
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,666,BGR) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,666,BGR))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R5G6B5)																																	
	{																																													
		LLM_MEM_BUF_TYPE_565 newColor;																																					
		LLM_MEM_BUF_TYPE_565 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_565 tempForeColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_565 tempBackColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(oldR, oldG, oldB);																									
			color = (uint32)oldColor;

			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_565) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 565, RGB);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,565,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,565,RGB))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_565 tempForeColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_565 tempBackColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(oldR, oldG, oldB);																									
			color = (uint32)oldColor;

			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_565) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 565, BGR);											
				
		
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,565,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,565,BGR))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R5G5B5)																																	
	{																																													
		LLM_MEM_BUF_TYPE_555 newColor;																																					
		LLM_MEM_BUF_TYPE_555 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_555 tempForeColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_555 tempBackColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(oldR, oldG, oldB);
			color = (uint32)oldColor;
			
			if(alpha != 0)
			{				
				newColor = (LLM_MEM_BUF_TYPE_555) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 555, RGB);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,555,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,555,RGB))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_555 tempForeColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_555 tempBackColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(oldR, oldG, oldB);																									
			color = (uint32)oldColor;
			
			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_555) GET_FINAL_COLOR_VALUE(BlendAlpha128(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha128(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha128(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 555, BGR);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,555,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,555,BGR))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R3G3B2)																																	
	{																																													
		LLM_MEM_BUF_TYPE_332 newColor;																																					
		LLM_MEM_BUF_TYPE_332 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_332 tempForeColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_332 tempBackColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(oldR, oldG, oldB);																									
			color = (uint32)oldColor;
		
			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_332) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 332, RGB);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,332,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,332,RGB))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_332 tempForeColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_332 tempBackColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(oldR, oldG, oldB);																									
			color = (uint32)oldColor;

			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_332) GET_FINAL_COLOR_VALUE(BlendAlpha128(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha128(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha128(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 332, BGR);											
				
			
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,332,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,332,BGR))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R3G2B3)																																	
	{																																													
		LLM_MEM_BUF_TYPE_323 newColor;																																					
		LLM_MEM_BUF_TYPE_323 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_323 tempForeColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_323 tempBackColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(oldR, oldG, oldB);																									
			color = (uint32)oldColor;
			
			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_323) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 323, RGB);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,323,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,323,RGB))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_323 tempForeColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_323 tempBackColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(oldR, oldG, oldB);																									
			color = (uint32)oldColor;

			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_323) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 323, BGR);											
			
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,323,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,323,BGR))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R2G3B3)																																	
	{																																													
		LLM_MEM_BUF_TYPE_233 newColor;																																					
		LLM_MEM_BUF_TYPE_233 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_233 tempForeColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_233 tempBackColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(oldR, oldG, oldB);																									
			color = (uint32)oldColor;
			
			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_233) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 233, RGB);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,233,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,233,RGB))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_233 tempForeColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_233 tempBackColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(oldR, oldG, oldB);																									
			color = (uint32)oldColor;

			if(alpha != 0)
			{
				newColor = (LLM_MEM_BUF_TYPE_233) GET_FINAL_COLOR_VALUE(BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha) ,									
					BlendAlpha(((baseARGB >> 8) & 0xff), this->llManager->backGroundG, alpha),														
					BlendAlpha(((baseARGB     ) & 0xff), this->llManager->backGroundB, alpha), 233, BGR);											
				
				if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
					(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,233,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,233,BGR))))										
				{																																											
					color = (uint32)newColor;																																				
				}																																											
			}																																											
		}																																												
	}
	
	else if(this->llManager->colorLayout == LLMColorLayout_A8R8G8B8)
	{
		color = (LLM_MEM_BUF_TYPE_A888)((uint32)(alpha << 24) | LLM_GET_COLOR_888_RGB(((baseARGB >> 16) & 0xff), ((baseARGB >>  8) & 0xff), (baseARGB & 0xff)));

		
																																											
	}

	return color;
} 


uint32 GlyphIter::getColorValLcd(uint8 oldR, uint8 oldG, uint8 oldB, LLM_ARGB_BUF_TYPE realBackColor, uint32 argb)
{
	uint32 color = 0x00ffffff;
	
	if(this->llManager->colorLayout == LLMColorLayout_R8G8B8)
	{
		LLM_MEM_BUF_TYPE_888 oldColor;			
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{
			LLM_MEM_BUF_TYPE_888 tempForeColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_888 tempBackColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 888, RGB) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 888, RGB)))))		
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 888, RGB); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}																																												
		else																																											
		{
			LLM_MEM_BUF_TYPE_888 tempForeColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_888 tempBackColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 888, BGR) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 888, BGR)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 888, BGR); 	
			}
			else
			{
				color = oldColor;
			} 			
			
		}
	}
	else if(this->llManager->colorLayout == LLMColorLayout_R6G6B6)
	{
		LLM_MEM_BUF_TYPE_666 oldColor;		
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{
			LLM_MEM_BUF_TYPE_666 tempForeColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_666 tempBackColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 666, RGB) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 666, RGB)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 666, RGB); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}																																												
		else																																											
		{
			LLM_MEM_BUF_TYPE_666 tempForeColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_666 tempBackColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) &&  ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 666, BGR) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 666, BGR)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 666, BGR); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}
	}
	else if(this->llManager->colorLayout == LLMColorLayout_R5G6B5)
	{
		LLM_MEM_BUF_TYPE_565 oldColor;		
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{
			LLM_MEM_BUF_TYPE_565 tempForeColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_565 tempBackColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 565, RGB) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 565, RGB)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 565, RGB); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}																																												
		else																																											
		{
			LLM_MEM_BUF_TYPE_565 tempForeColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_565 tempBackColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) &&  ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 565, BGR) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 565, BGR)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 565, BGR); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}
	}
	else if(this->llManager->colorLayout == LLMColorLayout_R5G5B5)
	{
		LLM_MEM_BUF_TYPE_555 oldColor;		
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{
			LLM_MEM_BUF_TYPE_555 tempForeColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_555 tempBackColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 555, RGB) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 555, RGB)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 555, RGB); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}																																												
		else																																											
		{
			LLM_MEM_BUF_TYPE_555 tempForeColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_555 tempBackColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) &&  ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 555, BGR) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 555, BGR)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 555, BGR); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}
	}
	else if(this->llManager->colorLayout == LLMColorLayout_R3G3B2)
	{
		LLM_MEM_BUF_TYPE_332 oldColor;		
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{
			LLM_MEM_BUF_TYPE_332 tempForeColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_332 tempBackColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 332, RGB) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 332, RGB)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 332, RGB); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}																																												
		else																																											
		{
			LLM_MEM_BUF_TYPE_332 tempForeColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_332 tempBackColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) &&  ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 332, BGR) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 332, BGR)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 332, BGR); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}
	}
	else if(this->llManager->colorLayout == LLMColorLayout_R3G2B3)
	{
		LLM_MEM_BUF_TYPE_323 oldColor;		
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{
			LLM_MEM_BUF_TYPE_323 tempForeColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_323 tempBackColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 323, RGB) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 323, RGB)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 323, RGB); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}																																												
		else																																											
		{
			LLM_MEM_BUF_TYPE_323 tempForeColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_323 tempBackColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) &&  ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 323, BGR) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 323, BGR)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 323, BGR); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}
	}
	else if(this->llManager->colorLayout == LLMColorLayout_R2G3B3)
	{
		LLM_MEM_BUF_TYPE_233 oldColor;		
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{
			LLM_MEM_BUF_TYPE_233 tempForeColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_233 tempBackColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 233, RGB) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 233, RGB)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 233, RGB); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}																																												
		else																																											
		{
			LLM_MEM_BUF_TYPE_233 tempForeColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_233 tempBackColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(oldR, oldG, oldB);
			
			if(((argb & 0xffffff) != realBackColor) &&  ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
				(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 233, BGR) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 233, BGR)))))
			{																																				
				color = (uint32)GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 233, BGR); 	
			}
			else
			{
				color = oldColor;
			} 
			
		}
	}
	else if(this->llManager->colorLayout == LLMColorLayout_A8R8G8B8)
	{
		LLM_MEM_BUF_TYPE_888 oldColor;
		
		LLM_MEM_BUF_TYPE_888 tempForeColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
		LLM_MEM_BUF_TYPE_888 tempBackColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
		oldColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(oldR, oldG, oldB);
		
		if(((argb & 0xffffff) != realBackColor) && ((oldColor == tempBackColor) ||	((oldColor != tempForeColor) &&																					
			(GET_FINAL_COMP_DIST(oldColor, this->llManager->foreGroundG, 888, RGB) > GET_FINAL_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG, 888, RGB)))))		
		{																																				
			color = (uint32)(0xFF000000 | GET_FINAL_COLOR_VALUE((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff, 888, RGB)); 	
		}
		else
		{
			color = (0xFF000000 | oldColor);
		} 	
		
	}
	
	return color;
	
} 


uint32 GlyphIter::getColorValGray(uint8 oldR, uint8 oldG, uint8 oldB, uint8 alpha)
{
	uint32 color = 0x00ffffff; 

	if(this->llManager->colorLayout == LLMColorLayout_R8G8B8)																																		
	{																																													
		LLM_MEM_BUF_TYPE_888 newColor;																																					
		LLM_MEM_BUF_TYPE_888 oldColor;																																					
	
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_888 tempForeColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_888 tempBackColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(oldR, oldG, oldB);																									
			
			
			newColor = (LLM_MEM_BUF_TYPE_888) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 888, RGB);											
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,888,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,888,RGB))))										
			{																																											
				color =  (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_888 tempForeColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_888 tempBackColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_BGR(oldR, oldG, oldB);																									
			
			newColor = (LLM_MEM_BUF_TYPE_888) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 888, BGR);											
		
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,888,BGR) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,888,BGR))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R6G6B6)																																	
	{																																													
		LLM_MEM_BUF_TYPE_666 newColor;																																					
		LLM_MEM_BUF_TYPE_666 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_666 tempForeColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_666 tempBackColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_RGB(oldR, oldG, oldB);																									
			
			
			newColor = (LLM_MEM_BUF_TYPE_666) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 666, RGB);											
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,666,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,666,RGB))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_666 tempForeColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_666 tempBackColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_666)LLM_GET_COLOR_666_BGR(oldR, oldG, oldB);																									
			
			newColor = (LLM_MEM_BUF_TYPE_666) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 666, BGR);											
			
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,666,BGR) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,666,BGR))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R5G6B5)																																	
	{																																													
		LLM_MEM_BUF_TYPE_565 newColor;																																					
		LLM_MEM_BUF_TYPE_565 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_565 tempForeColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_565 tempBackColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_RGB(oldR, oldG, oldB);																									
			
			newColor = (LLM_MEM_BUF_TYPE_565) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 565, RGB);											
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,565,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,565,RGB))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_565 tempForeColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_565 tempBackColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_565)LLM_GET_COLOR_565_BGR(oldR, oldG, oldB);																									
			
			newColor = (LLM_MEM_BUF_TYPE_565) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 565, BGR);											
			
			
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,565,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,565,BGR))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R5G5B5)																																	
	{																																													
		LLM_MEM_BUF_TYPE_555 newColor;																																					
		LLM_MEM_BUF_TYPE_555 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_555 tempForeColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_555 tempBackColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_RGB(oldR, oldG, oldB);																									
			
			
			newColor = (LLM_MEM_BUF_TYPE_555) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 555, RGB);											
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,555,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,555,RGB))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_555 tempForeColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_555 tempBackColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_555)LLM_GET_COLOR_555_BGR(oldR, oldG, oldB);																									
			
			newColor = (LLM_MEM_BUF_TYPE_555) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 555, BGR);											
			
			
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,555,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,555,BGR))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R3G3B2)																																	
	{																																													
		LLM_MEM_BUF_TYPE_332 newColor;																																					
		LLM_MEM_BUF_TYPE_332 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_332 tempForeColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_332 tempBackColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_RGB(oldR, oldG, oldB);																									
			
			
			newColor = (LLM_MEM_BUF_TYPE_332) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 332, RGB);											
		
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,332,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,332,RGB))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_332 tempForeColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_332 tempBackColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_332)LLM_GET_COLOR_332_BGR(oldR, oldG, oldB);																									
			
			newColor = (LLM_MEM_BUF_TYPE_332) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 332, BGR);											
			
			
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,332,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,332,BGR))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R3G2B3)																																	
	{																																													
		LLM_MEM_BUF_TYPE_323 newColor;																																					
		LLM_MEM_BUF_TYPE_323 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_323 tempForeColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_323 tempBackColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_RGB(oldR, oldG, oldB);																									
			
			
			newColor = (LLM_MEM_BUF_TYPE_323) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 323, RGB);											
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,323,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,323,RGB))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_323 tempForeColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_323 tempBackColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_323)LLM_GET_COLOR_323_BGR(oldR, oldG, oldB);																									
			
			newColor = (LLM_MEM_BUF_TYPE_323) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 323, BGR);											
			
			
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,323,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,323,BGR))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
	}																																													
	else if(this->llManager->colorLayout == LLMColorLayout_R2G3B3)																																	
	{																																													
		LLM_MEM_BUF_TYPE_233 newColor;																																					
		LLM_MEM_BUF_TYPE_233 oldColor;																																					
		
		if(this->llManager->colorFormat == LLMColorFormat_RGB)																																			
		{																																												
			LLM_MEM_BUF_TYPE_233 tempForeColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_233 tempBackColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_RGB(oldR, oldG, oldB);																									
			
			
			newColor = (LLM_MEM_BUF_TYPE_233) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 233, RGB);											
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,233,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,233,RGB))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
		else																																											
		{																																												
			LLM_MEM_BUF_TYPE_233 tempForeColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
			LLM_MEM_BUF_TYPE_233 tempBackColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(this->llManager->backGroundR, this->llManager->backGroundG, this->llManager->backGroundB);	
			oldColor = (LLM_MEM_BUF_TYPE_233)LLM_GET_COLOR_233_BGR(oldR, oldG, oldB);																									
			
			newColor = (LLM_MEM_BUF_TYPE_233) GET_FINAL_COLOR_VALUE(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,									
				BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),														
				BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha), 233, BGR);											
			
			if((oldColor == tempBackColor) || ((oldColor != tempForeColor) &&																											
				(GET_FINAL_COLOR_DIST(oldColor, tempForeColor,233,RGB) > GET_FINAL_COLOR_DIST(newColor, tempForeColor,233,BGR))))										
			{																																											
				color = (uint32)newColor;																																				
			}																																											
			else																																										
			{																																											
				color = (uint32)oldColor;																																				
			}																																											
		}																																												
	}
	

	else if(this->llManager->colorLayout == LLMColorLayout_GRAY)
	{
		if(alpha > oldR)
		{
			color = alpha;
		}
		else
		{
			color = oldR;
		}
	}
	else if(this->llManager->colorLayout == LLMColorLayout_A8R8G8B8)
	{
		LLM_MEM_BUF_TYPE_888 tempForeColor = (LLM_MEM_BUF_TYPE_888)LLM_GET_COLOR_888_RGB(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);	
		color = (LLM_MEM_BUF_TYPE_A888)((uint32)(alpha << 24) | tempForeColor);

		
																																														
	}

	return color;
} 
#endif 

void
GlyphIter::GlyphIterCtor(const LLManager *llManager, int32 origX, int32 origY)
{
	this->llManager = llManager;
	this->origX = origX;
	this->origY = origY;

	if(this->flag == 0)
	{
		this->width  = (uint16)this->llManager->fontInst.scaler->width;
		this->height = (uint16)this->llManager->fontInst.scaler->height;
	}

	
	xIndex = -1;
	yIndex = 0;
}


uint16
GlyphIter::getX()
{

	return (uint16)(this->origX + this->xIndex);

}


uint16
GlyphIter::getY()
{

	return (uint16)(this->origY + this->yIndex);

}


int
GlyphIter::next()
{

	if(flag == 0)
	{
		register uint32 k;

		if(this->llManager->fontInst.scaler->baseARGB == NULL)
		{
			k = this->yIndex * this->llManager->fontInst.scaler->rowBytes;
		}
		else
		{
			k = this->yIndex * this->llManager->fontInst.scaler->width;
		}

#ifndef LLM_COLOR_FORMAT_MONO

	if(this->llManager->fontInst.scaler->baseARGB != NULL)
	{
		register uint32 alpha;
		register uint32 * baseARGB = this->llManager->fontInst.scaler->baseARGB;

		while(this->xIndex < this->width &&
			this->yIndex < this->height)
		{
			this->xIndex ++;

			if(this->xIndex >= this->width)
			{
				this->yIndex ++;
				this->xIndex = 0;

				k += (this->llManager->fontInst.scaler->width);

				if(this->yIndex >= this->height)
				{
					return 0;
				}
			}

			alpha = ((baseARGB[ k + xIndex ] >> 24) & 0xff);

			if(alpha != 0)
			{
				return 1;
			}

		}
	}
	else
	{
		if(this->llManager->aliasMode == LLMNoAntialias)
		{
			register uint8 pixel;

			while(this->xIndex < this->width &&
				this->yIndex < this->height)
			{
				this->xIndex ++;

				if(this->xIndex >= this->width)
				{
					this->yIndex ++;
					this->xIndex = 0;
					k += this->llManager->fontInst.scaler->rowBytes;

					if(this->yIndex >= this->height)
					{
						return 0;
					}
				}

				pixel = (uint8)((this->llManager->fontInst.scaler->baseAddr[ k + (this->xIndex >> 3) ] & (0x80 >> (this->xIndex & 7)) ) ? 1 : 0);

				if(pixel)
				{
					return 1;
				}

			}
		}
		else if(this->llManager->aliasMode == LLMGrayScaleAlias)
		{
			register uint8 alpha;

			while(this->xIndex < this->width &&
				this->yIndex < this->height)
			{
				this->xIndex ++;

				if(this->xIndex >= this->width)
				{
					this->yIndex ++;
					this->xIndex = 0;

					k += this->llManager->fontInst.scaler->rowBytes;

					if(this->yIndex >= this->height)
					{
						return 0;
					}
				}

				alpha = (uint8)(this->llManager->fontInst.scaler->baseAddr[ k + xIndex ] + 1);

				if(alpha != 0)
				{
					return 1;
				}

			}

		}
#ifdef ENABLE_LCD_SUPPORT
		else if( this->llManager->aliasMode == LLMSubPixelAlias )
		{
			register LLM_MEM_BUF_TYPE backColor =
				(LLM_MEM_BUF_TYPE) LLM_GET_COLOR(this->llManager->backGroundR,
				                         this->llManager->backGroundG,
				                         this->llManager->backGroundB);

			register uint32 argb;

			while(this->xIndex < this->width &&
				this->yIndex < this->height)
			{
				this->xIndex ++;

				if(this->xIndex >= this->width)
				{
					this->yIndex ++;
					this->xIndex = 0;

					k += this->llManager->fontInst.scaler->rowBytes;

					if(this->yIndex >= this->height)
					{
						return 0;
					}
				}

				
				argb = this->llManager->colorTable->ARGB[this->llManager->fontInst.scaler->baseAddr[ k + xIndex ]] ;

				if((argb & (0xffffff)) != backColor)
				{
					return 1;
				}

			}

		}
#endif 
	}
#else
	
	register uint8 pixel;

	while(this->xIndex < this->width &&
		this->yIndex < this->height)
	{
		this->xIndex ++;

		if(this->xIndex >= this->width)
		{
			this->yIndex ++;
			this->xIndex = 0;
			k += this->llManager->fontInst.scaler->rowBytes;

			if(this->yIndex >= this->height)
			{
				return 0;
			}
		}

		pixel = (uint8)((this->llManager->fontInst.scaler->baseAddr[ k + (this->xIndex >> 3) ] & (0x80 >> (this->xIndex & 7)) ) ? 1 : 0);

		if(pixel)
		{
			return 1;
		}

	}

#endif 

	}
	else
	{
		this->xIndex ++;

		if(this->xIndex >= this->width)
		{
			this->yIndex ++;
			this->xIndex = 0;

			if(this->yIndex >= this->height)
			{
				return 0;
			}

			return 1;

		}
		else
		{
			return 1;
		}

	}

	return 0;

}


#ifndef LLM_COLOR_FORMAT_MONO

LLM_MEM_BUF_TYPE
GlyphIter::getColor()
{

	if(this->flag == 0)
	{
#ifndef LLM_COLOR_FORMAT_GRAY
	if(this->llManager->fontInst.scaler->baseARGB != NULL)
	{
		register uint32 baseARGB = this->llManager->fontInst.scaler->baseARGB[ this->yIndex * (this->llManager->fontInst.scaler->width) + xIndex ];
		register uint32 alpha = (( baseARGB >> 24) & 0xff);

		return (LLM_MEM_BUF_TYPE)LLM_GET_COLOR( BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha),
						                BlendAlpha(((baseARGB >>  8) & 0xff), this->llManager->backGroundG, alpha),
						                BlendAlpha(((baseARGB      ) & 0xff), this->llManager->backGroundB, alpha));
	}
	else
#endif 
	{

		if(this->llManager->aliasMode == LLMNoAntialias)
		{
#ifndef LLM_COLOR_FORMAT_GRAY
			return (LLM_MEM_BUF_TYPE) LLM_GET_COLOR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);
#else
			return (LLM_MEM_BUF_TYPE)0xFF;
#endif  
		}
		else if(this->llManager->aliasMode == LLMGrayScaleAlias)
		{
#ifndef LLM_COLOR_FORMAT_GRAY
			register uint8 alpha = (uint8)(this->llManager->fontInst.scaler->baseAddr[ this->yIndex * this->llManager->fontInst.scaler->rowBytes + xIndex ] + 1);

			return (LLM_MEM_BUF_TYPE) LLM_GET_COLOR(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,
				                            BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),
				                            BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha));
#else
			register uint8 alpha = (uint8)(this->llManager->fontInst.scaler->baseAddr[ this->yIndex * this->llManager->fontInst.scaler->rowBytes + xIndex ]);
			alpha = (uint8)(alpha + alpha + (alpha >> 5));
			return (LLM_MEM_BUF_TYPE)alpha;
#endif 
		}
#ifdef ENABLE_LCD_SUPPORT
		else if( this->llManager->aliasMode == LLMSubPixelAlias )
		{

			register uint32 argb = this->llManager->colorTable->ARGB[this->llManager->fontInst.scaler->baseAddr[ this->yIndex * this->llManager->fontInst.scaler->rowBytes + xIndex ]] ;
			return (LLM_MEM_BUF_TYPE)LLM_GET_COLOR((argb >> 16) & 0xff, (argb >> 8) & 0xff, (argb) & 0xff);

		}
#endif 
	}
	}
	else
	{
#ifndef LLM_COLOR_FORMAT_GRAY
#ifndef ENABLE_LINE_COLOR
		return (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(this->llManager->foreGroundR, 
			                           this->llManager->foreGroundG, 
									   this->llManager->foreGroundB);
#else
		
		return (LLM_MEM_BUF_TYPE)llManager->lineColorArray[(flag >> 1) - 1];
#endif 
#else
		return (LLM_MEM_BUF_TYPE)0xFF;
#endif 
	}

	
	return 0;

}


ABSCOLOR_RETURNTYPE
GlyphIter::getAbsColor(uint8 oldR, uint8 oldG, uint8 oldB)
{
	
#ifdef LLM_COLOR_FORMAT_GRAY
	UNUSED(oldR);
	UNUSED(oldG);
	UNUSED(oldB);
#endif 

	if(this->flag == 0)
	{
#ifndef LLM_COLOR_FORMAT_GRAY
	if(this->llManager->fontInst.scaler->baseARGB != NULL)
	{

		register uint32 baseARGB = this->llManager->fontInst.scaler->baseARGB[ this->yIndex * (this->llManager->fontInst.scaler->width) + xIndex ];
		register uint32 alpha = (( baseARGB >> 24) & 0xff);
#ifndef ENABLE_DYNAMIC_COLOR		
		register LLM_MEM_BUF_TYPE newColor;
		register LLM_MEM_BUF_TYPE oldColor;
		
		oldColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(oldR, oldG, oldB);
		newColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR( BlendAlpha(((baseARGB >> 16) & 0xff), this->llManager->backGroundR, alpha),
						                BlendAlpha(((baseARGB >>  8) & 0xff), this->llManager->backGroundG, alpha),
						                BlendAlpha(((baseARGB      ) & 0xff), this->llManager->backGroundB, alpha));
		if((oldColor == this->llManager->backColor) ||
							   ((oldColor != this->llManager->foreColor) && (LLM_GET_COLOR_DIST(oldColor, this->llManager->foreColor) > LLM_GET_COLOR_DIST(newColor, this->llManager->foreColor))))
		{
			return (ABSCOLOR_RETURNTYPE)(newColor);
		}
		else
		{
			return (ABSCOLOR_RETURNTYPE)(oldColor);
		}
#else
		return (ABSCOLOR_RETURNTYPE)(this->getColorValARGB(oldR, oldG, oldB, alpha, baseARGB));
		
#endif 
	}
	else
#endif 
	{
		if(this->llManager->aliasMode == LLMNoAntialias)
		{
#ifndef LLM_COLOR_FORMAT_GRAY
#ifdef ENABLE_DYNAMIC_COLOR
			if(this->llManager->colorLayout == LLMColorLayout_A8R8G8B8)
			{
				return (ABSCOLOR_RETURNTYPE)(0xFF000000 | this->llManager->foreColor);
			}
			else
#endif 

			return (ABSCOLOR_RETURNTYPE) LLM_GET_COLOR(this->llManager->foreGroundR, this->llManager->foreGroundG, this->llManager->foreGroundB);
#else
			return (ABSCOLOR_RETURNTYPE)0xFF;
#endif  
		}
		else if(this->llManager->aliasMode == LLMGrayScaleAlias)
		{
#ifndef LLM_COLOR_FORMAT_GRAY
			register uint8 alpha = (uint8)(this->llManager->fontInst.scaler->baseAddr[ this->yIndex * this->llManager->fontInst.scaler->rowBytes + xIndex ] + 1);

#ifndef ENABLE_DYNAMIC_COLOR			
			register LLM_MEM_BUF_TYPE oldColor;
			register LLM_MEM_BUF_TYPE newColor;

			oldColor = (LLM_MEM_BUF_TYPE) LLM_GET_COLOR(oldR, oldG, oldB);
			
			newColor = (LLM_MEM_BUF_TYPE) LLM_GET_COLOR(BlendAlpha128(this->llManager->foreGroundR, this->llManager->backGroundR, alpha) ,
				                            BlendAlpha128(this->llManager->foreGroundG, this->llManager->backGroundG, alpha),
				                            BlendAlpha128(this->llManager->foreGroundB, this->llManager->backGroundB, alpha));

			if((oldColor == this->llManager->backColor) ||
			  ((oldColor != this->llManager->foreColor) && (LLM_GET_COLOR_DIST(oldColor, this->llManager->foreColor) > LLM_GET_COLOR_DIST(newColor, this->llManager->foreColor))))
			{
				return (ABSCOLOR_RETURNTYPE)newColor;
			}
			else
			{
				return (ABSCOLOR_RETURNTYPE)oldColor;
			}
#else			
			return (ABSCOLOR_RETURNTYPE)(this->getColorValGray(oldR, oldG, oldB,  alpha));
		
#endif 
			
#else
			register uint8 alpha = (uint8)(this->llManager->fontInst.scaler->baseAddr[ this->yIndex * this->llManager->fontInst.scaler->rowBytes + xIndex ]);
			alpha = (uint8)(alpha + alpha + (alpha >> 5));
			return (ABSCOLOR_RETURNTYPE)alpha;
#endif 
		}
#ifdef ENABLE_LCD_SUPPORT
		else if( this->llManager->aliasMode == LLMSubPixelAlias )
		{
			register uint32 argb = this->llManager->colorTable->ARGB[this->llManager->fontInst.scaler->baseAddr[ this->yIndex * this->llManager->fontInst.scaler->rowBytes + xIndex ]] ;

#ifndef ENABLE_DYNAMIC_COLOR			
			register LLM_MEM_BUF_TYPE oldColor;

			oldColor = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(oldR, oldG, oldB);
			
			if((oldColor == this->llManager->backColor) ||
				((oldColor != this->llManager->foreColor) &&
				(LLM_GET_COMP_DIST(LLM_GET_G(oldColor), this->llManager->foreGroundG) > LLM_GET_COMP_DIST((argb>>8) & 0xff, this->llManager->foreGroundG))))
			{
				return (ABSCOLOR_RETURNTYPE)LLM_GET_COLOR((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff);
			}
			else
			{
				return (ABSCOLOR_RETURNTYPE)oldColor;
			}
#else
			LLM_ARGB_BUF_TYPE realBackColor = LLM_GET_STAND_COLOR(this->llManager->backGroundR,this->llManager->backGroundG,this->llManager->backGroundB);
			return (ABSCOLOR_RETURNTYPE)(this->getColorValLcd(oldR, oldG, oldB, realBackColor, argb));
#endif 

		}
#endif 
	}
	}
	else
	{
#ifndef LLM_COLOR_FORMAT_GRAY
#ifndef ENABLE_LINE_COLOR
		return (ABSCOLOR_RETURNTYPE)LLM_GET_COLOR(this->llManager->foreGroundR, 
			                           this->llManager->foreGroundG, 
									   this->llManager->foreGroundB);
#else
		
		return (ABSCOLOR_RETURNTYPE)llManager->lineColorArray[(flag >> 1) - 1];
#endif 
#else
		return (ABSCOLOR_RETURNTYPE)0xFF;
#endif 
	}

	
	return 0;

}


#endif 

#endif 



