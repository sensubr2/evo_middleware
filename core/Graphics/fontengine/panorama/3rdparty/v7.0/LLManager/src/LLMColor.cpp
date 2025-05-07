/*
 * otfcolor.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMColor.cpp,v 1.33 2011/12/30 12:42:27 manish Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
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
#include LLM_LLMANAGER_HEADER

const LLManager::LayoutMethodPtr LLManager::layoutMethodArray[] =
{
#ifdef ENABLE_LLE_UNICODE_STRING
	&LLManager::layoutStringUnicode,
#endif 
    
#ifdef ENABLE_LLE_UTF16_STRING
	&LLManager::layoutStringUTF16  ,
#endif 
    
#ifdef ENABLE_LLE_ASCII_STRING
	&LLManager::layoutStringASCII  ,
#endif 
    
#ifdef ENABLE_LLE_UTF8_STRING
	&LLManager::layoutStringUTF8
#endif 
};

#ifdef ENABLE_DELTA_LAYOUT
const LLManager::AdjustUlistMethodPtr LLManager::adjustUlistArray[] =
{
	&LLManager::adjustUlistUnicode,
	&LLManager::adjustUlistUTF16,
	&LLManager::adjustUlistASCII,
	&LLManager::adjustUlistUTF8
};
#endif 

#ifdef ENABLE_DYNAMIC_COLOR
#define DYNAMIC_COLOR_PLACEGLYPHONBUFFER(__layout) &LLManager::placeGlyphOnBufferDynamic_##__layout
#define DYNAMIC_COLOR_DRAWHLINE(__layout) &LLManager::drawHLineDynamic_##__layout
#define DYNAMIC_COLOR_CLEARAREA(__layout) &LLManager::clearAreaDynamic_##__layout

const LLManager::PlaceGlyphOnBufferPtr LLManager::placeGlyphOnBufferMethodArray[] =
{
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(MONO),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(GRAY),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(888),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(666),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(565),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(555),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(332),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(323),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(233),
	DYNAMIC_COLOR_PLACEGLYPHONBUFFER(A888)
};


const LLManager::drawHLinePtr LLManager::drawHLineMethodArray[] =
{
	DYNAMIC_COLOR_DRAWHLINE(MONO),
	DYNAMIC_COLOR_DRAWHLINE(GRAY),
	DYNAMIC_COLOR_DRAWHLINE(888),
	DYNAMIC_COLOR_DRAWHLINE(666),
	DYNAMIC_COLOR_DRAWHLINE(565),
	DYNAMIC_COLOR_DRAWHLINE(555),
	DYNAMIC_COLOR_DRAWHLINE(332),
	DYNAMIC_COLOR_DRAWHLINE(323),
	DYNAMIC_COLOR_DRAWHLINE(233),
	DYNAMIC_COLOR_DRAWHLINE(A888)
};

const LLManager::ClearAreaPtr LLManager::clearAreaMethodArray[] =
{
	DYNAMIC_COLOR_CLEARAREA(MONO),
	DYNAMIC_COLOR_CLEARAREA(GRAY),
	DYNAMIC_COLOR_CLEARAREA(888),
	DYNAMIC_COLOR_CLEARAREA(666),
	DYNAMIC_COLOR_CLEARAREA(565),
	DYNAMIC_COLOR_CLEARAREA(555),
	DYNAMIC_COLOR_CLEARAREA(332),
	DYNAMIC_COLOR_CLEARAREA(323),
	DYNAMIC_COLOR_CLEARAREA(233),
	DYNAMIC_COLOR_CLEARAREA(A888)
};
#endif 

#ifndef ENABLE_DYNAMIC_COLOR
void
LLManager :: placeGlyphOnBuffer(int32 X, int32 Y)
{
	
	register int32 x;
	register int32 y;
	register int32 k = 0;
	register int32 k1;
	register int32 clipX = 0;
	register int32 clipY = 0;
	int32 height, width;
#ifndef LLM_NO_COLOR_LCD_FILTERS
	register LLM_MEM_BUF_TYPE bufCol;
	register LLM_MEM_BUF_TYPE tmpCol;
#endif 
	
	width = fontInst.scaler->width;
	LLM_AssureInternalState(( width <= fontInst.scaler->rowBytes * 8 ), LLM_ERR_INTERNAL_FINAL_RENDER);
	height = fontInst.scaler->height;

	X = X - originX;
	Y = Y - originY;
	
	
	
	
	if(X < 0)
	{
		
		clipX = -X;
		
		X -= X;
	};

	
	
	if(Y < 0)
	{
		clipY = -Y;
		
#ifndef LLM_NO_COLOR_LCD_FILTERS
		if(fontInst.scaler->baseARGB != NULL)
		{
			
			k += fontInst.scaler->width * clipY;
		}
		else
#endif
		{
			
			k += fontInst.scaler->rowBytes * clipY;
		}

		Y -= Y;
	}

#ifdef LLM_COLOR_FORMAT_MONO

	
	
	k1 = Y * ((this->bufferWidth + 7) >> 3);

	
	for ( y = clipY;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )
	{
		for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )
		{
			if((fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7))))
			{
				this->memoryBuffer[k1 + ((X + x - clipX) >> 3)] |= 0x80 >> ((x + X) & 7);
			}

		}

		k += fontInst.scaler->rowBytes;
		k1 += this->bufferRowBytes;

	}

#elif defined(LLM_COLOR_FORMAT_GRAY)

	
	k1 = Y * this->bufferWidth;

	if( __glb_cond_000__)
	{
		
		for ( y = clipY ;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )
		{
			for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				if(fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7)))
				{
					
#ifndef ENABLE_T2K_BLACK_VALUE
					this->memoryBuffer[k1 + (X + x - clipX)] = 0xFF;
#else
					this->memoryBuffer[k1 + (X + x - clipX)] = T2K_BLACK_VALUE;					
#endif 
				}

			}

			k += fontInst.scaler->rowBytes;
			k1 += this->bufferRowBytes;

		}
	}
	else if(this->aliasMode == LLMGrayScaleAlias)
	{
		register uint8 alpha;
		for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
		{
			for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				alpha = (uint8)((fontInst.scaler->baseAddr[ k + x ]) & 0xff);
				
				
#ifndef ENABLE_T2K_BLACK_VALUE
				alpha = (uint8)(alpha + alpha + (alpha >> 5));
#endif 
				
				if(alpha > this->memoryBuffer[k1 + (X + x - clipX)])
				{
					
					this->memoryBuffer[k1 + (X + x - clipX)] = alpha;
				}
				
			}

			k += fontInst.scaler->rowBytes;
			k1 += this->bufferRowBytes;
		}
	} 
#else

	
	k1 = Y * this->bufferWidth;

	
	if(fontInst.scaler->baseARGB != NULL)
	{
		register uint32 alpha;
		register uint32 baseARGB;
		
		for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
		{
			for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				baseARGB = fontInst.scaler->baseARGB[ k + x ];
				alpha = ((baseARGB >> 24) & 0xff) ;
				
				
				if(alpha != 0)
				{
					bufCol = this->memoryBuffer[k1 + (X + x - clipX)];
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
					if(this->alphaFactor != 100)
					{
						alpha = (alpha * this->alphaFactor)/100;
					}
#endif 
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
					
					if( (((bufCol >> 24) & 0xFF) == 0xFF) || (alpha > ((bufCol >> 24) & 0xFF)) )
					{
						this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)((uint32)(alpha << 24) | LLM_GET_COLOR(((baseARGB >> 16) & 0xff), ((baseARGB >>  8) & 0xff), (baseARGB & 0xff)));
					}
					else
#elif defined(ENABLE_ALPHA_CHANNEL)
						if((this->alphaBuffer != NULL) && (alpha > this->alphaBuffer[k1 + (X + x - clipX)]))
						{
							this->alphaBuffer[k1 + (X + x - clipX)] = (uint8)alpha;
							this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(((baseARGB >> 16) & 0xff), ((baseARGB >>  8) & 0xff), (baseARGB & 0xff));
						}
					else
#endif 
					{
						alpha ++;
						
						
						
						tmpCol = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR( BlendAlpha(((baseARGB >> 16) & 0xff), backGroundR, alpha),
																  BlendAlpha(((baseARGB >>  8) & 0xff), backGroundG, alpha),
																  BlendAlpha(((baseARGB      ) & 0xff), backGroundB, alpha));
						
						
						if((bufCol == this->backColor) ||
						   ((bufCol != this->foreColor) && (LLM_GET_COLOR_DIST(bufCol, this->foreColor) > LLM_GET_COLOR_DIST(tmpCol, this->foreColor))))
						{
#ifndef LLM_COLOR_LAYOUT_A8R8G8B8
							this->memoryBuffer[k1 + (X + x - clipX)] = tmpCol;
#else
							this->memoryBuffer[k1 + (X + x - clipX)] = (bufCol & 0xFF000000) | tmpCol;
#endif 
						}
					}
				}
			}

			
			k += fontInst.scaler->width;
			k1 += this->bufferWidth;

		}
	}
	else
	{
		
		if( __glb_cond_000__)
		{
#if (defined LLM_COLOR_LAYOUT_A8R8G8B8) && (defined ENABLE_RUN_LEVEL_ALPHA)
			uint32 realAlpha = ((0xFF * this->alphaFactor)/100) << 24;
#endif 
			for ( y = clipY;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )
			{
				for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					if(fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7)))
					{
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
						this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)(realAlpha | this->foreColor);
#else
						this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)(0xFF000000 | this->foreColor);
#endif 
#else
						this->memoryBuffer[k1 + (X + x - clipX)] = this->foreColor;
						
#if defined(ENABLE_ALPHA_CHANNEL)
						if(this->alphaBuffer != NULL)
						{
							this->alphaBuffer[k1 + (X + x - clipX)] = 0xff;
						}
#endif 
#endif 

					}

				}

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}

		}
		else if(this->aliasMode == LLMGrayScaleAlias)
		{
			register uint32 alpha;
			for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
			{
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					bufCol = this->memoryBuffer[k1 + (X + x - clipX)];
					alpha = (fontInst.scaler->baseAddr[ k + x ]) & 0xff;
					
					
					if(alpha != 0)
					{
					
					alpha = alpha + alpha + (alpha >> 5);
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
						if(this->alphaFactor != 100)
					{
							alpha = (alpha * this->alphaFactor)/100;
						}
#endif 
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
						
						if( (((bufCol >> 24) & 0xFF) == 0xFF) || (alpha > ((bufCol >> 24) & 0xFF)) )
						{
							this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)((uint32)(alpha << 24) | this->foreColor);
						}
						else
#elif defined(ENABLE_ALPHA_CHANNEL)
							if((this->alphaBuffer != NULL) && (alpha > this->alphaBuffer[k1 + (X + x - clipX)]))
							{
								this->alphaBuffer[k1 + (X + x - clipX)] = (uint8)alpha;
								this->memoryBuffer[k1 + (X + x - clipX)] = this->foreColor;
							}
						else
#endif 
						{
							
							alpha++;
							
							
							
							
							tmpCol = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(BlendAlpha(foreGroundR, backGroundR, alpha) ,
																	 BlendAlpha(foreGroundG, backGroundG, alpha) ,
																	 BlendAlpha(foreGroundB, backGroundB, alpha));
							
							
							
							if((bufCol == this->backColor) ||
							   ((bufCol != this->foreColor) && (LLM_GET_COLOR_DIST(bufCol, this->foreColor) > LLM_GET_COLOR_DIST(tmpCol, this->foreColor))))
							{
#ifndef LLM_COLOR_LAYOUT_A8R8G8B8
								this->memoryBuffer[k1 + (X + x - clipX)] = tmpCol;
#else
								this->memoryBuffer[k1 + (X + x - clipX)] = (bufCol & 0xFF000000) | tmpCol;
#endif 
							}
						}
					}

				}

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}

		}
#ifdef ENABLE_LCD_SUPPORT
		else if(this->aliasMode == LLMSubPixelAlias)
		{
			register uint32 argb;
#ifdef ENABLE_ALPHA_CHANNEL
			register uint32 k3;
			register uint32 lcdAlpha;
#endif 
			
			LLM_ARGB_BUF_TYPE backColor = LLM_GET_STAND_COLOR(this->backGroundR,
															  this->backGroundG,
															  this->backGroundB);
			
#if (defined LLM_COLOR_LAYOUT_A8R8G8B8) && (defined ENABLE_RUN_LEVEL_ALPHA)
			uint32 realAlpha = ((0xFF * this->alphaFactor)/100) << 24;
#endif 
			
			for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
			{
				
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					argb = this->colorTable->ARGB[fontInst.scaler->baseAddr[ k + x ]] ;
					
					if((argb & 0xffffff) != backColor)
					{
						bufCol = this->memoryBuffer[k1 + (X + x - clipX)];

						
						if((bufCol == this->backColor) ||
						   ((bufCol != this->foreColor) &&
						    (LLM_GET_COMP_DIST(LLM_GET_G(bufCol), this->foreGroundG) > LLM_GET_COMP_DIST((argb>>8) & 0xff, this->foreGroundG))))
						{
#ifdef ENABLE_ALPHA_CHANNEL
							if(this->alphaBuffer != NULL)
							{
								lcdAlpha = this->origColorTable->ARGB[fontInst.scaler->baseAddr[ k + x ]] ;
								k3 = (uint32)(3 * (k1 + (X + x - clipX)));
								this->alphaBuffer[k3]     = (uint8)((lcdAlpha >> 16) & 0xFF);
								this->alphaBuffer[k3 + 1] = (uint8)((lcdAlpha >>  8) & 0xFF);
								this->alphaBuffer[k3 + 2] = (uint8)((lcdAlpha      ) & 0xFF);
								this->memoryBuffer[k1 + (X + x - clipX)] = this->foreColor;
							}
							else
#endif 
							{
#ifndef LLM_COLOR_LAYOUT_A8R8G8B8
								this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff);
#else
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
								this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)(realAlpha | LLM_GET_COLOR((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff));
#else
								this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)(0xFF000000 | LLM_GET_COLOR((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff));
#endif 
#endif 
							}
							
						}
					}

				}

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}

		}
#endif 

	}
#endif 

}
#endif 


#define __meth_000__( __layout, __red, __green, __blue )														\
			{																											\
				LLM_MEM_BUF_TYPE_##__layout bColor;																		\
																														\
					if(LLMColorFormat_RGB == this->colorFormat)															\
					{																									\
						bColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_RGB(__red, __green, __blue);	\
					}																									\
					else																								\
					{																									\
						bColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_BGR(__red, __green, __blue);	\
					}																					\
																														\
					index = 0;																							\
					switch(num & 0x07)																					\
					{																									\
						do																								\
						{																								\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[index++] = bColor;						\
							case 7:																						\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[index++] = bColor;						\
							case 6:																						\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[index++] = bColor;						\
							case 5:																						\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[index++] = bColor;						\
							case 4:																						\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[index++] = bColor;						\
							case 3:																						\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[index++] = bColor;						\
							case 2:																						\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[index++] = bColor;						\
							case 1:																						\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[index++] = bColor;						\
							case 0:																						\
							;																							\
						}while(index < num);																			\
					}																					\
																														\
					break;																								\
			}


void
LLManager::clearBuffer(uint8 red, uint8 green, uint8 blue)
{
	register uint32 index;
#ifndef ENABLE_DYNAMIC_COLOR
#if defined(LLM_COLOR_FORMAT_MONO) || defined(LLM_COLOR_FORMAT_GRAY)
	uint32 num = this->bufferHeight * this->bufferRowBytes;
#else
	uint32 num = this->bufferHeight * this->bufferWidth;
#endif 
	
#ifndef LLM_NO_COLOR_LCD_FILTERS
	LLM_MEM_BUF_TYPE bColor = LLM_GET_COLOR(red, green, blue);
#endif 
	
#ifdef LLM_NO_COLOR_LCD_FILTERS
	UNUSED(red);
	UNUSED(green);
	UNUSED(blue);
#endif 
	
	if(this->memoryBuffer != NULL)
	{
		index = 0;
		switch(num & 0x07)
		{
			do
			{
#if defined(LLM_COLOR_FORMAT_MONO) || defined(LLM_COLOR_FORMAT_GRAY)
				this->memoryBuffer[index++] = 0;
#else
				this->memoryBuffer[index++] = bColor;

#endif 
#if defined(LLM_COLOR_FORMAT_MONO) || defined(LLM_COLOR_FORMAT_GRAY)
		case 7:
			this->memoryBuffer[index++] = 0;
		case 6:
			this->memoryBuffer[index++] = 0;
		case 5:
			this->memoryBuffer[index++] = 0;
		case 4:
			this->memoryBuffer[index++] = 0;
		case 3:
			this->memoryBuffer[index++] = 0;
		case 2:
			this->memoryBuffer[index++] = 0;
		case 1:
			this->memoryBuffer[index++] = 0;
		case 0:
			;
#else
		case 7:
			this->memoryBuffer[index++] = bColor;
		case 6:
			this->memoryBuffer[index++] = bColor;
		case 5:
			this->memoryBuffer[index++] = bColor;
		case 4:
			this->memoryBuffer[index++] = bColor;
		case 3:
			this->memoryBuffer[index++] = bColor;
		case 2:
			this->memoryBuffer[index++] = bColor;
		case 1:
			this->memoryBuffer[index++] = bColor;
		case 0:
			;
#endif 
			}while(index < num);
		}
	}

#else

	uint32 num = this->bufferHeight * this->bufferWidth;

	switch(this->colorLayout)
	{
		case LLMColorLayout_R8G8B8:
		case LLMColorLayout_A8R8G8B8:
			 
			__meth_000__(888, red, green, blue)
			
		case LLMColorLayout_R6G6B6:
			 
			__meth_000__(666, red, green, blue)
			
		case LLMColorLayout_R5G6B5:
			 
			__meth_000__(565, red, green, blue)
			
		case LLMColorLayout_R5G5B5:
			 
			__meth_000__(555, red, green, blue)
			
		case LLMColorLayout_R3G3B2:
			 
			__meth_000__(332, red, green, blue)
			
		case LLMColorLayout_R3G2B3:
			 
			__meth_000__(323, red, green, blue)
			
		case LLMColorLayout_R2G3B3:
			 
			__meth_000__(233, red, green, blue)
			
		case LLMColorLayout_GRAY:
			
			index = 0;
			switch(num & 0x07)
			{
				do
				{
					((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[index++] = 0;
			case 7:
				((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[index++] = 0;
			case 6:
				((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[index++] = 0;
			case 5:
				((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[index++] = 0;
			case 4:
				((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[index++] = 0;
			case 3:
				((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[index++] = 0;
			case 2:
				((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[index++] = 0;
			case 1:
				((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[index++] = 0;
			case 0:
				;
				}while(index < num);
			}
		break;

	case LLMColorLayout_MONO:
		num = this->bufferHeight * this->bufferRowBytes;
		index = 0;
		switch(num & 0x07)
		{
			do
			{
				((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[index++] = 0;
		case 7:
			((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[index++] = 0;
		case 6:
			((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[index++] = 0;
		case 5:
			((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[index++] = 0;
		case 4:
			((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[index++] = 0;
		case 3:
			((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[index++] = 0;
		case 2:
			((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[index++] = 0;
		case 1:
			((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[index++] = 0;
		case 0:
			;
			}while(index < num);
		}
		break;

	case LLMColorLayout_MAX:
		
		break;
	}

#endif 

#ifdef ENABLE_ALPHA_CHANNEL
	
	if(this->alphaBuffer != NULL)
	{
		index = 0;
		switch(num & 0x07)
		{
			do
			{
				this->alphaBuffer[index++] = 0;
		case 7:
			this->alphaBuffer[index++] = 0;
		case 6:
			this->alphaBuffer[index++] = 0;
		case 5:
			this->alphaBuffer[index++] = 0;
		case 4:
			this->alphaBuffer[index++] = 0;
		case 3:
			this->alphaBuffer[index++] = 0;
		case 2:
			this->alphaBuffer[index++] = 0;
		case 1:
			this->alphaBuffer[index++] = 0;
		case 0:
			;
			}while(index < num);
		}
	}
#endif 

}


void
LLManager::clearArea (int32 x1, int32 y1, int32 x2, int32 y2)
{
#if !defined(ENABLE_DYNAMIC_COLOR) || defined(ENABLE_ALPHA_CHANNEL)
	register int32 x;
	register int32 y;
	register uint32 k;
#endif 
	
	y1 = y1 - this->originY;
	y2 = y2 - this->originY;
	x1 = x1 - this->originX;
	x2 = x2 - this->originX;
	
	if((x2 < 0) || (y2 < 0) || (x1 > (int32)(this->bufferWidth - 1)) || (y1 > (int32)(this->bufferHeight - 1)))
	{
		return;
	}

	if(x1 < 0)
		x1 = 0;

	if(x2 > (int32)(this->bufferWidth - 1))
		x2 = this->bufferWidth - 1;

	if(y1 < 0)
		y1 = 0;

	if(y2 > (int32)(this->bufferHeight - 1))
		y2 = this->bufferHeight - 1;

#ifndef ENABLE_DYNAMIC_COLOR
	k = y1 * this->bufferWidth;

	for(y = y1; y <= y2; y++)
	{
		for(x = x1; x <= x2; x++)
		{
#ifdef LLM_COLOR_FORMAT_MONO
			this->memoryBuffer[k + (x >> 3)] &= ~(0x80 >> ( x & 7));
#elif defined(LLM_COLOR_FORMAT_GRAY)
			this->memoryBuffer[k + x] = 0x00;
#elif defined(LLM_COLOR_LAYOUT_A8R8G8B8)
#ifdef GLYPH_WITHOUT_BACKGROUND
                        /* Setting alpha level as 0 to remove  background from Glyph. CISCO/NDS/L&T added this as part of enabling border support. */
                        this->memoryBuffer[k + x] = 0x00000000 | this->backColor;
#else /* else of GLYPH_WITHOUT_BACKGROUND */
			this->memoryBuffer[k + x] = 0xFF000000 | this->backColor;
#endif/* end GLYPH_WITHOUT_BACKGROUND */
#else
			this->memoryBuffer[k + x] = this->backColor;
#endif 
		}

#if defined(LLM_COLOR_FORMAT_MONO) || defined(LLM_COLOR_FORMAT_GRAY)
		k += this->bufferRowBytes;
#else
		k += this->bufferWidth;
#endif 
	}
#else
	(this->*clearAreaPtr)(this->memoryBuffer, x1, x2, y1, y2);
#endif 

#ifdef ENABLE_ALPHA_CHANNEL
	if(this->alphaBuffer != NULL)
	{
		k = y1 * this->bufferWidth;
		
		for(y = y1; y <= y2; y++)
		{
			for(x = x1; x <= x2; x++)
			{
				this->alphaBuffer[k + x] = 0xFF;
			}

			k += this->bufferWidth;

		}
	}
#endif 

}

#ifdef ENABLE_DYNAMIC_COLOR





#ifndef LLM_NO_COLOR_LCD_FILTERS

#ifdef ENABLE_T2K_TV_EFFECTS
#define __meth_026(__layout)																					\
	LLM_MEM_BUF_TYPE_##__layout shadowColor = 0;																\
	int32 shadowDX = 0;																							\
	LLM_MEM_BUF_TYPE_##__layout *shadowBuffer = NULL;															\
	register LLM_MEM_BUF_TYPE bufCol = 0;																		\
	if(this->colorFormat == LLMColorFormat_RGB)																	\
	{																											\
		shadowColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_RGB(this->shadowR, this->shadowG, this->shadowB);	\
	}																											\
	else                                                                                                        \
	{																											\
		shadowColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_BGR(this->shadowR, this->shadowG, this->shadowB);	\
	}
	
#define __meth_027(__layout)																					\
if(shadowBuffer)																								\
{																												\
	bufCol = *shadowBuffer;																						\
	if((bufCol == this->backColor) ||																			\
	   ((bufCol != this->foreColor) &&																			\
	   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))			\
	{																											\
		*shadowBuffer = (LLM_MEM_BUF_TYPE_##__layout)shadowColor;												\
	}																											\
	shadowBuffer ++;																							\
}

#define __meth_028(__layout)																					\
if(shadowBuffer)																								\
{																												\
	bufCol = *shadowBuffer;																						\
	if((bufCol == this->backColor) ||																			\
	   ((bufCol != this->foreColor) &&																			\
	   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))			\
	{																											\
		*shadowBuffer = (LLM_MEM_BUF_TYPE_##__layout)shadowColor;												\
	}																											\
	shadowBuffer += 2;																							\
}

#define __meth_029(__layout)																					\
uint8 *shadowAlphaPtr = alphaPtr + 3*(this->bufferWidth + shadowDX);

#define __meth_030(__layout)																					\
if(shadowBuffer)																									\
{																												\
	bufCol = *shadowBuffer;																						\
	if((bufCol == this->backColor) ||																			\
	   ((bufCol != this->foreColor) &&																			\
	   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))			\
	{																											\
		*shadowBuffer = (LLM_MEM_BUF_TYPE_##__layout)shadowColor;												\
	}																											\
	shadowBuffer ++;																							\
																				\
	*shadowAlphaPtr++ = 0xFF;																					\
	*shadowAlphaPtr++ = 0xFF;																					\
	*shadowAlphaPtr++ = 0xFF;																					\
}

#define __meth_031(__layout)																					\
if(shadowBuffer)																									\
{																												\
	bufCol = *shadowBuffer;																						\
	if((bufCol == this->backColor) ||																			\
	   ((bufCol != this->foreColor) &&																			\
	   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))			\
	{																											\
		*shadowBuffer = (LLM_MEM_BUF_TYPE_##__layout)shadowColor;												\
	}																											\
	shadowBuffer += 2;																							\
																				\
	*shadowAlphaPtr++ = 0xFF;																					\
	*shadowAlphaPtr++ = 0xFF;																					\
	*shadowAlphaPtr++ = 0xFF;																					\
	shadowAlphaPtr += 3;																						\
}

#define __meth_032(__layout)																					\
uint8 *shadowAlphaPtr = alphaPtr + this->bufferWidth + shadowDX;

#define __meth_033(__layout)																					\
if(shadowBuffer)																									\
{																												\
	bufCol = *shadowBuffer;																						\
	if((bufCol == this->backColor) ||																			\
	   ((bufCol != this->foreColor) &&																			\
	   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))			\
	{																											\
		*shadowBuffer = (LLM_MEM_BUF_TYPE_##__layout)shadowColor;												\
	}																											\
	shadowBuffer ++;																							\
																				\
	*shadowAlphaPtr = 0xFF;																						\
	shadowAlphaPtr++;																							\
}
							
#define __meth_034(__layout)																					\
if(shadowBuffer)																									\
{																												\
	bufCol = *shadowBuffer;																						\
	if((bufCol == this->backColor) ||																			\
	   ((bufCol != this->foreColor) &&																			\
	   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))			\
	{																											\
		*shadowBuffer = (LLM_MEM_BUF_TYPE_##__layout)shadowColor;												\
	}																											\
	shadowBuffer += 2;																							\
																				\
	*shadowAlphaPtr = 0xFF;																						\
	shadowAlphaPtr += 2;																						\
}

#define __meth_035(__layout)																					\
shadowDX = this->filterParam.tvfilterParams.dX;																	\
if((this->fontStyle & LLMFontLeftShadowed) && (startx > shadowDX) )												\
{																												\
	shadowDX = -shadowDX;																						\
}																												\
if( (this->fontStyle & LLMFontLeftShadowed) || (this->fontStyle & LLMFontRightShadowed ))						\
{																												\
	shadowBuffer = (LLM_MEM_BUF_TYPE_##__layout *)(buffer + this->bufferWidth + shadowDX);						\
}

#else
#define __meth_026(__layout)
#define __meth_027(__layout)
#define __meth_028(__layout)
#define __meth_029(__layout)
#define __meth_030(__layout)
#define __meth_031(__layout)
#define __meth_032(__layout)
#define __meth_033(__layout)
#define __meth_034(__layout)
#define __meth_035(__layout)
#endif 


#define __meth_001__(__layout)	\
		register LLM_MEM_BUF_TYPE_##__layout bufCol;	\
		register LLM_MEM_BUF_TYPE_##__layout tmpCol;
#else

#define __meth_001__(__layout)
#endif 


#define __meth_002__(__layout)																					\
	register int32 x;																							\
	register int32 y;																							\
	register int32 k = 0;																						\
	register int32 k1;																							\
	register int32 clipX = 0;																					\
	register int32 clipY = 0;																					\
	int32 height, width;																						\
	 __meth_001__(__layout)											\
	register uint32 alpha;																						\
	register uint32 baseARGB;																					\
	LLM_MEM_BUF_TYPE_##__layout tempForeColor;																	\
	LLM_MEM_BUF_TYPE_##__layout tempBackColor;

#ifndef LLM_NO_COLOR_LCD_FILTERS

#define __meth_003__								\
		if(fontInst.scaler->baseARGB != NULL)		\
		{											\
			k += fontInst.scaler->width * clipY;	\
		}											\
		else
#else

#define __meth_003__
#endif 


#define __meth_004__(__layout)																	\
	if(this->colorFormat == LLMColorFormat_RGB)																	\
	{																											\
		tempForeColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_RGB(this->foreGroundR, this->foreGroundG, this->foreGroundB);\
		tempBackColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_RGB(this->backGroundR, this->backGroundG, this->backGroundB);\
	}																											\
	else																										\
	{																											\
		tempForeColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_BGR(this->foreGroundR, this->foreGroundG, this->foreGroundB);\
		tempBackColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_BGR(this->backGroundR, this->backGroundG, this->backGroundB);\
	}																											\
																												\
	width = fontInst.scaler->width;																				\
	LLM_AssureInternalState(( width <= fontInst.scaler->rowBytes * 8 ), LLM_ERR_INTERNAL_FINAL_RENDER);															\
	height = fontInst.scaler->height;																			\
																												\
	X = X - originX;																							\
	Y = Y - originY;																							\
																												\
	if(X < 0)																									\
	{																											\
		clipX = -X;																								\
		X -= X;																									\
	};																								\
																												\
	if(Y < 0)																									\
	{																											\
		clipY = -Y;																								\
																												\
		__meth_003__																							\
		{																										\
			k += fontInst.scaler->rowBytes * clipY;																\
		}																						\
																												\
		Y -= Y;																									\
	}																								\
																												\
	k1 = Y * this->bufferWidth;


#ifdef ENABLE_LCD_SUPPORT

#define __meth_005__(__layout)																																							\
	    if(this->aliasMode == LLMSubPixelAlias)																																			\
		{																																												\
			LLM_ARGB_BUF_TYPE realBackColor = LLM_GET_STAND_COLOR(this->backGroundR,this->backGroundG,this->backGroundB);																\
			 __meth_009__(__layout)																																	\
																																														\
			for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )																							\
			{																																											\
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )																			\
				{																																										\
					baseARGB = this->colorTable->ARGB[fontInst.scaler->baseAddr[ k + x ]] ;																								\
																																														\
						if((baseARGB & 0xffffff) != realBackColor)																														\
						{																																								\
							bufCol = ((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)];																			\
																																														\
								if(this->colorFormat == LLMColorFormat_RGB)																												\
								{																																						\
									if((bufCol == tempBackColor) ||	((bufCol != tempForeColor) &&																						\
										(GET_FINAL_COMP_DIST(bufCol, this->foreGroundG,__layout,RGB) > GET_FINAL_COMP_DIST((baseARGB>>8) & 0xff, this->foreGroundG,__layout,RGB))))		\
										{																																				\
											 __meth_010__(__layout)																						\
											{																																			\
												((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_##__layout)GET_FINAL_COLOR_VALUE((baseARGB>>16) & 0xff, (baseARGB>>8) & 0xff, (baseARGB) & 0xff,__layout,RGB); 	\
											}																																			\
										}																																	\
								}																																						\
								else																																					\
								{																																						\
									if((bufCol == tempBackColor) ||	((bufCol != tempForeColor) &&																						\
										(GET_FINAL_COMP_DIST(bufCol, this->foreGroundG,__layout,BGR) > GET_FINAL_COMP_DIST((baseARGB>>8) & 0xff, this->foreGroundG,ayout,BGR))))		\
										{																																				\
											 __meth_010__(__layout)																						\
											{																																			\
												((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_##__layout)GET_FINAL_COLOR_VALUE((baseARGB>>16) & 0xff, (baseARGB>>8) & 0xff, (baseARGB) & 0xff,__layout,BGR);	\
											}																																			\
										}																																	\
								}																																		\
						}																																					\
																																														\
				}																																							\
																																														\
				k += fontInst.scaler->rowBytes;																																			\
				k1 += this->bufferWidth;																																				\
			}																																								\
		}
#else

#define __meth_005__(__layout)
#endif 

#ifdef ENABLE_ALPHA_CHANNEL

#define __meth_006__(__layout)																																																	\
	if((this->alphaBuffer != NULL) && (alpha > this->alphaBuffer[k1 + (X + x - clipX)]))																																		\
	{																																																							\
		this->alphaBuffer[k1 + (X + x - clipX)] = (uint8)alpha;																																									\
		if(this->colorFormat == LLMColorFormat_RGB)																																												\
		{																																																						\
			((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_RGB(((baseARGB >> 16) & 0xff), ((baseARGB >>  8) & 0xff), (baseARGB & 0xff));	\
		}																																																						\
		else																																																					\
		{																																																						\
			((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_BGR(((baseARGB >> 16) & 0xff), ((baseARGB >>  8) & 0xff), (baseARGB & 0xff));	\
		}																																																		\
	}																																																							\
	else


#define __meth_007__(__layout)								\
	if(this->alphaBuffer != NULL)							\
	{														\
		this->alphaBuffer[k1 + (X + x - clipX)] = 0xff;		\
	}


#define __meth_008__(__layout)																		\
	if((this->alphaBuffer != NULL) && (alpha > this->alphaBuffer[k1 + (X + x - clipX)]))			\
	{																								\
		this->alphaBuffer[k1 + (X + x - clipX)] = (uint8)alpha;										\
		((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)]  = tempForeColor;	\
	}																					\
	else


#define __meth_009__(__layout)																		\
	register uint32 k3;																				\
	register uint32 lcdAlpha;


#define __meth_010__(__layout)																		\
	if(this->alphaBuffer != NULL)																	\
	{																								\
		lcdAlpha = this->origColorTable->ARGB[fontInst.scaler->baseAddr[ k + x ]] ;					\
		k3 = (uint32)(3 * (k1 + (X + x - clipX)));													\
		this->alphaBuffer[k3]     = (uint8)((lcdAlpha >> 16) & 0xFF);								\
		this->alphaBuffer[k3 + 1] = (uint8)((lcdAlpha >>  8) & 0xFF);								\
		this->alphaBuffer[k3 + 2] = (uint8)((lcdAlpha      ) & 0xFF);								\
		((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = tempForeColor;	\
	}																								\
	else

#else

#define __meth_006__(__layout)

#define __meth_007__(__layout)

#define __meth_008__(__layout)

#define __meth_009__(__layout)

#define __meth_010__(__layout)
#endif 


#define __meth_011__(__layout)																														\
if(fontInst.scaler->baseARGB != NULL)																												\
{																																					\
	for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )																\
	{																																				\
		for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )												\
		{																																			\
			baseARGB = fontInst.scaler->baseARGB[ k + x ];																							\
			alpha = ((baseARGB >> 24) & 0xff) ;																										\
																																					\
			if(alpha != 0)																															\
			{																																		\
				 __meth_006__(__layout)																				\
																											\
				{																																	\
				alpha ++;																															\
																																					\
				bufCol = ((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)];													\
																																					\
				if(this->colorFormat == LLMColorFormat_RGB)																							\
				{																																	\
					tmpCol = (LLM_MEM_BUF_TYPE_##__layout)GET_FINAL_COLOR_VALUE( BlendAlpha(((baseARGB >> 16) & 0xff), backGroundR, alpha),			\
																	BlendAlpha(((baseARGB >>  8) & 0xff), backGroundG, alpha),						\
																	BlendAlpha(((baseARGB      ) & 0xff), backGroundB, alpha),__layout,RGB);		\
																																					\
					if((bufCol == tempBackColor) || ((bufCol != tempForeColor) &&																	\
					   (GET_FINAL_COLOR_DIST(bufCol, tempForeColor,__layout,RGB) > GET_FINAL_COLOR_DIST(tmpCol, tempForeColor,__layout,RGB))))		\
					{																																\
						   ((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = tmpCol;										\
					}																													\
				}																																	\
				else																																\
				{																																	\
					tmpCol = (LLM_MEM_BUF_TYPE_##__layout)GET_FINAL_COLOR_VALUE( BlendAlpha(((baseARGB >> 16) & 0xff), backGroundR, alpha),			\
															BlendAlpha(((baseARGB >>  8) & 0xff), backGroundG, alpha),								\
															BlendAlpha(((baseARGB      ) & 0xff), backGroundB, alpha),__layout,BGR);				\
																																					\
					if((bufCol == tempBackColor) ||	((bufCol != tempForeColor) &&																	\
						(GET_FINAL_COLOR_DIST(bufCol, tempForeColor,__layout,BGR) > GET_FINAL_COLOR_DIST(tmpCol, tempForeColor,__layout,BGR))))		\
					{																																\
						   ((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = tmpCol;										\
					}																													\
				}																													\
				}																													\
			}																															\
																																					\
		}																																\
																																					\
		k += fontInst.scaler->width;																												\
		k1 += this->bufferWidth;																													\
																																					\
	}																																	\
}																																					\
else																																				\
{																																					\
	if( __glb_cond_000__)																															\
	{																																				\
		for ( y = clipY;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )																\
		{																																			\
			for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )											\
			{																																		\
				if(fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7)))																		\
				{																																	\
					 __meth_007__(__layout)																									\
					((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = tempForeColor;										\
				}																														\
																																					\
			}																															\
																																					\
			k += fontInst.scaler->rowBytes;																											\
			k1 += this->bufferWidth;																												\
																																					\
		}																																\
	}																																				\
	else if(this->aliasMode == LLMGrayScaleAlias)																									\
	{																																				\
		for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )															\
		{																																			\
			for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )											\
			{																																		\
				alpha = (fontInst.scaler->baseAddr[ k + x ]) & 0xff;																				\
				alpha = alpha + alpha + (alpha >> 5);																								\
																																					\
				if(alpha != 0)																														\
				{																																	\
					 __meth_008__(__layout)																				\
					{																																\
																								\
					alpha++;																														\
																																					\
					bufCol = ((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)];												\
																																					\
					if(this->colorFormat == LLMColorFormat_RGB)																						\
					{																																\
						tmpCol = (LLM_MEM_BUF_TYPE_##__layout)GET_FINAL_COLOR_VALUE(BlendAlpha(foreGroundR, backGroundR, alpha) ,					\
															   BlendAlpha(foreGroundG, backGroundG, alpha) ,										\
															   BlendAlpha(foreGroundB, backGroundB, alpha),__layout,RGB);							\
																																					\
						if((bufCol == tempBackColor) || ((bufCol != tempForeColor) &&																\
						   (GET_FINAL_COLOR_DIST(bufCol, tempForeColor,__layout,RGB) > GET_FINAL_COLOR_DIST(tmpCol, tempForeColor,__layout,RGB))))	\
						{																															\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = tmpCol;										\
						}																												\
					}																																\
					else																															\
					{																																\
						tmpCol = (LLM_MEM_BUF_TYPE_##__layout)GET_FINAL_COLOR_VALUE(BlendAlpha(foreGroundR, backGroundR, alpha) ,					\
															   BlendAlpha(foreGroundG, backGroundG, alpha) ,										\
															   BlendAlpha(foreGroundB, backGroundB, alpha),__layout,BGR);							\
																																					\
						if((bufCol == tempBackColor) ||	((bufCol != tempForeColor) &&																\
						   (GET_FINAL_COLOR_DIST(bufCol, tempForeColor,__layout,BGR) > GET_FINAL_COLOR_DIST(tmpCol, tempForeColor,__layout,BGR))))	\
						{																															\
							((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = tmpCol;										\
						}																												\
					}																												\
					}																												\
				}																														\
			}																															\
																																					\
			k += fontInst.scaler->rowBytes;																											\
			k1 += this->bufferWidth;																												\
																																					\
		}																																\
	}																																\
}


#define __meth_012__(__layout)										\
void																\
LLManager::placeGlyphOnBufferDynamic_##__layout (int32 X, int32 Y)	\
{																	\
	 __meth_002__(__layout)	\
	 __meth_004__(__layout)		\
	 __meth_011__(__layout);				\
	 __meth_005__(__layout);				\
}


 __meth_012__(888)
 __meth_012__(666)
 __meth_012__(565)
 __meth_012__(555)
 __meth_012__(332)
 __meth_012__(323)
 __meth_012__(233)

void 
LLManager :: placeGlyphOnBufferDynamic_A888 (int32 X, int32 Y)
{
	__meth_002__(A888)
	 __meth_004__(A888)

	if(fontInst.scaler->baseARGB != NULL)
	{
		for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
		{
			for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				baseARGB = fontInst.scaler->baseARGB[ k + x ];
				alpha = ((baseARGB >> 24) & 0xff) ;
				
				
				if(alpha != 0)
				{
					bufCol =((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)];
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
					if(this->alphaFactor != 100)
					{
						alpha = (alpha * this->alphaFactor)/100;
					}
#endif 
					if( ((bufCol & 0xFF000000) == 0xFF000000) || (alpha > ((bufCol >> 24) & 0xFF)) )
					{
						((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)((uint32)(alpha << 24) |  LLM_GET_COLOR_888_RGB(((baseARGB >> 16) & 0xff), ((baseARGB >>  8) & 0xff), (baseARGB & 0xff)));
					}
					else
					{
						alpha ++;
						tmpCol = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR( BlendAlpha(((baseARGB >> 16) & 0xff), backGroundR, alpha),
																  BlendAlpha(((baseARGB >>  8) & 0xff), backGroundG, alpha),
																  BlendAlpha(((baseARGB      ) & 0xff), backGroundB, alpha));
						
						if((bufCol == this->backColor) || ((bufCol != this->foreColor) && (LLM_GET_COLOR_DIST(bufCol, this->foreColor) > LLM_GET_COLOR_DIST(tmpCol, this->foreColor))))
						{
							((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (bufCol & 0xFF000000) | tmpCol;
						}
					}
				}
			}

			
			k += fontInst.scaler->width;
			k1 += this->bufferWidth;

		}
	}
	else
	{
		if( __glb_cond_000__)
		{
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
			uint32 realAlpha = ((0xFF * this->alphaFactor)/100) << 24;
#endif 
			for ( y = clipY;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )
			{
				for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					if(fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7)))
					{
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
						((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)(realAlpha | this->foreColor);
#else
						((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)(0xFF000000 | this->foreColor);
#endif 
					}
				}

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}
		}
		else if(this->aliasMode == LLMGrayScaleAlias)
		{
			for ( y = clipY; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
			{
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					alpha = (fontInst.scaler->baseAddr[ k + x ]) & 0xff;
					
					
					if(alpha != 0)
					{
					
					alpha = alpha + alpha + (alpha >> 5);
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
						alpha = (alpha * this->alphaFactor)/100;
#endif 
					
						if(alpha > ((((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] >> 24) & 0xFF))
						{
							((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)((uint32)(alpha << 24) | tempForeColor);
						}
						else
						{
							
							alpha++;

							bufCol = ((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)];

									if(this->colorFormat == LLMColorFormat_RGB)
									{
										tmpCol = (LLM_MEM_BUF_TYPE_A888)GET_FINAL_COLOR_VALUE(BlendAlpha(foreGroundR, backGroundR, alpha) ,
																							  BlendAlpha(foreGroundG, backGroundG, alpha) ,
																							  BlendAlpha(foreGroundB, backGroundB, alpha),A888,RGB);

										if((bufCol == tempBackColor) || ((bufCol != tempForeColor) &&
										   (GET_FINAL_COLOR_DIST(bufCol, tempForeColor,A888,RGB) > GET_FINAL_COLOR_DIST(tmpCol, tempForeColor,A888,RGB))))
										{
												((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = tmpCol;
										}
									}
									else
									{
										tmpCol = (LLM_MEM_BUF_TYPE_A888)GET_FINAL_COLOR_VALUE(BlendAlpha(foreGroundR, backGroundR, alpha) ,
																									BlendAlpha(foreGroundG, backGroundG, alpha) ,
																									BlendAlpha(foreGroundB, backGroundB, alpha),A888,BGR);

										if((bufCol == tempBackColor) ||	((bufCol != tempForeColor) &&
										   (GET_FINAL_COLOR_DIST(bufCol, tempForeColor,A888,BGR) > GET_FINAL_COLOR_DIST(tmpCol, tempForeColor,A888,BGR))))
										{
											((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = tmpCol;
										}
									}
						}
					}

				}

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}
		}
#ifdef ENABLE_LCD_SUPPORT
		else if(this->aliasMode == LLMSubPixelAlias)
		{
			LLM_ARGB_BUF_TYPE realBackColor = LLM_GET_STAND_COLOR(this->backGroundR,this->backGroundG,this->backGroundB);
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
			uint32 realAlpha = ((0xFF * this->alphaFactor)/100) << 24;
#endif 
			
			for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
			{
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					baseARGB = this->colorTable->ARGB[fontInst.scaler->baseAddr[ k + x ]] ;
					
					if((baseARGB & 0xFFFFFF) != realBackColor)
					{
						bufCol = ((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)];
						
						if(this->colorFormat == LLMColorFormat_RGB)
						{
							if((bufCol == tempBackColor) || ((bufCol != tempForeColor) &&
							   (GET_FINAL_COMP_DIST(bufCol, this->foreGroundG, 888, RGB) > GET_FINAL_COMP_DIST((baseARGB>>8) & 0xff, this->foreGroundG, A888, RGB))))
							{
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
								((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)(realAlpha | GET_FINAL_COLOR_VALUE((baseARGB>>16) & 0xff, (baseARGB>>8) & 0xff, (baseARGB) & 0xff, 888, RGB));
#else
								((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)(0xFF000000 | GET_FINAL_COLOR_VALUE((baseARGB>>16) & 0xff, (baseARGB>>8) & 0xff, (baseARGB) & 0xff, 888, RGB));
#endif 
							}
						}
						else
						{
							if((bufCol == tempBackColor) ||	((bufCol != tempForeColor) &&
							   (GET_FINAL_COMP_DIST(bufCol, this->foreGroundG, 888, BGR) > GET_FINAL_COMP_DIST((baseARGB>>8) & 0xff, this->foreGroundG, A888, BGR))))
							 {
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
								 ((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)(realAlpha | GET_FINAL_COLOR_VALUE((baseARGB>>16) & 0xff, (baseARGB>>8) & 0xff, (baseARGB) & 0xff, 888, BGR));
#else
								 ((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)(0xFF000000 | GET_FINAL_COLOR_VALUE((baseARGB>>16) & 0xff, (baseARGB>>8) & 0xff, (baseARGB) & 0xff, 888, BGR));
#endif 
							 }
						}										
					}
				}

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}

		}
#endif 

	}
	
}


#define __meth_013__													\
	register int32 x;													\
	register int32 y;													\
	register int32 k = 0;												\
	register int32 k1;													\
	register int32 clipX = 0;											\
	register int32 clipY = 0;											\
	int32 height, width;												\
																		\
	width = fontInst.scaler->width;										\
	LLM_AssureInternalState(( width <= fontInst.scaler->rowBytes * 8 ), LLM_ERR_INTERNAL_FINAL_RENDER);					\
	height = fontInst.scaler->height;									\
																		\
	X = X - originX;													\
	Y = Y - originY;													\
																		\
	if(X < 0)															\
	{																	\
		clipX = -X;														\
		X -= X;															\
	};														\
																		\
	if(Y < 0)															\
	{																	\
		clipY = -Y;														\
		k += fontInst.scaler->rowBytes * clipY;							\
		Y -= Y;															\
	}

void LLManager :: placeGlyphOnBufferDynamic_MONO(int32 X, int32 Y)
{
	 __meth_013__
#ifdef ENABLE_ALPHA_CHANNEL
	int k2 = Y * this->bufferWidth;
#endif

	k1 = Y * ((this->bufferWidth + 7) >> 3);

	if((this->aliasMode == LLMNoAntialias) && (fontInst.scaler->baseAddr != NULL))
	{
		for ( y = clipY;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )
		{
			for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				if((fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7))))
				{
#ifdef ENABLE_ALPHA_CHANNEL
					if(this->alphaBuffer != NULL)
					{
						this->alphaBuffer[k2 + (X + x - clipX)] = 0xFF;
					}
#endif 
					((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[k1 + ((X + x - clipX) >> 3)] |= 0x80 >> ((x + X) & 7);
				}
			}

			k += fontInst.scaler->rowBytes;
			k1 += this->bufferRowBytes;
#ifdef ENABLE_ALPHA_CHANNEL
			k2 += this->bufferWidth;
#endif 

		}
	}
}


void LLManager :: placeGlyphOnBufferDynamic_GRAY(int32 X, int32 Y)
{
	 __meth_013__

	k1 = Y * this->bufferWidth;

	if(fontInst.scaler->baseAddr != NULL)
	{
		if( __glb_cond_000__)
		{
			for ( y = clipY ;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )
			{
				for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					if(fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7)))
					{
#ifdef ENABLE_ALPHA_CHANNEL
						if(this->alphaBuffer != NULL)
						{
							this->alphaBuffer[k1 + (X + x - clipX)] = 0xFF;
						}
#endif 
						((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[k1 + (X + x - clipX)] = 0xFF;
					}
				}

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferRowBytes;

			}
		}
		else if(this->aliasMode == LLMGrayScaleAlias)
		{
			register uint8 alpha;

			for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
			{
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					alpha = (uint8)((fontInst.scaler->baseAddr[ k + x ]) & 0xff);
					alpha = (uint8)(alpha + alpha + (alpha >> 5));

					if(alpha > ((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[k1 + (X + x - clipX)])
					{
						((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[k1 + (X + x - clipX)] = alpha;
#ifdef ENABLE_ALPHA_CHANNEL
						if(this->alphaBuffer != NULL)
						{
							this->alphaBuffer[k1 + (X + x - clipX)] = alpha;
						}
#endif 
					}

				}

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferRowBytes;
			}
		} 
	}
}



#define __meth_014__(__layout)																				\
	LLM_AssureInternalState(( (startx + width - 1) < (uint16)this->logicalWidth), LLM_ERR_INTERNAL_FINAL_RENDER);										\
	LLM_MEM_BUF_TYPE_##__layout * tempBuffer = (LLM_MEM_BUF_TYPE_##__layout *) this->memoryBuffer;			\
																											\
	yCoord = (uint16)(yCoord - this->originY);																\
																											\
	if((uint32)(startx + width) > (uint32)(this->originX + this->bufferWidth))								\
	{																										\
		width = (uint16)(this->originX + this->bufferWidth - startx);										\
	}																							\
																											\
	if(startx < this->originX)																				\
	{																										\
		width = (uint16)(width - (this->originX - startx + 1));												\
		startx = 0;																							\
	}																										\
	else																									\
	{																										\
		startx = (uint16)(startx - this->originX);															\
	}

#ifdef ENABLE_LINES_STYLES

#define __meth_015__(__layout)		if(drawStyle == 0) {


#define __meth_016__(__layout)																				\
	}																										\
	else																									\
	{																										\
		while(buffer < endBuffer)																			\
		{																									\
			*buffer = (LLM_MEM_BUF_TYPE_##__layout )tempForeColor;											\
			buffer += 2;																					\
			__meth_028(__layout)													\
		}																					\
	}


#define __meth_017__(__layout)																				\
	}																										\
	else																									\
	{																										\
		while(buffer < endBuffer)																			\
		{																									\
			*buffer = (LLM_MEM_BUF_TYPE_##__layout )tempForeColor;											\
			buffer += 2;																					\
			*alphaPtr = 0xFF;																				\
			alphaPtr += 2;																					\
			__meth_034(__layout)									\
		}																					\
	}

#else

#define __meth_015__(__layout)

#define __meth_016__(__layout)

#define __meth_017__(__layout)
#endif 


#define __meth_018__(__layout)																														\
	if(yCoord < this->bufferHeight)																													\
	{																																				\
		LLM_MEM_BUF_TYPE_##__layout *buffer    =  tempBuffer + yCoord * this->bufferWidth + startx;													\
		LLM_MEM_BUF_TYPE_##__layout *endBuffer =  buffer + width;																					\
		LLM_MEM_BUF_TYPE_##__layout tempForeColor;																									\
		__meth_026(__layout)																						\
		__meth_035(__layout)																					\
		if(this->colorFormat == LLMColorFormat_RGB)																									\
		{																																			\
			tempForeColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_RGB(__lcr, __lcg, __lcb);										\
		}																																			\
		else																																		\
		{																																			\
			tempForeColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_BGR(__lcr, __lcg, __lcb);										\
		}																																			\
																																					\
		 __meth_021__(__layout)																				\
																																					\
		 __meth_015__(__layout)																		\
																																					\
		while(buffer < endBuffer)																													\
		{																																			\
			*buffer = (LLM_MEM_BUF_TYPE_##__layout )tempForeColor;																					\
			buffer ++;																																\
			__meth_027(__layout)																							\
		}																															\
																																					\
		 __meth_016__(__layout)																			\
																																					\
		 __meth_022__(__layout)																				\
	}

#ifdef ENABLE_ALPHA_CHANNEL

#ifdef ENABLE_LCD_SUPPORT

#define __meth_019__(__layout)																			\
	if(this->aliasMode == LLMSubPixelAlias)																\
	{																									\
		alphaPtr = this->alphaBuffer + 3*(yCoord * this->bufferWidth + startx);							\
	}																									\
	else


#define __meth__020__(__layout)																			\
	if(this->aliasMode == LLMSubPixelAlias)																\
	{																									\
		while(buffer < endBuffer)																		\
		{																								\
			*buffer = (LLM_MEM_BUF_TYPE_##__layout )tempForeColor;										\
			buffer ++;																					\
			*alphaPtr++ = 0xFF;																			\
			*alphaPtr++ = 0xFF;																			\
			*alphaPtr++ = 0xFF;																			\
		}																				\
	}																									\
	else

#else

#define __meth_019__(__layout)

#define __meth__020__(__layout)
#endif 


#define __meth_021__(__layout)																			\
	if(this->alphaBuffer == NULL)																		\
	{


#define __meth_022__(__layout)																			\
	}																									\
    else																								\
    {																									\
		uint8 *alphaPtr;																				\
		 __meth_019__(__layout)						\
		{																								\
			alphaPtr = this->alphaBuffer + yCoord * this->bufferWidth + startx;							\
		}																								\
		__meth_032(__layout)												\
																										\
		 __meth_015__(__layout)							\
																										\
		 __meth__020__(__layout)					\
		{																								\
			while(buffer < endBuffer)																	\
			{																							\
				*buffer = (LLM_MEM_BUF_TYPE_##__layout )tempForeColor;									\
				buffer ++;																				\
				*alphaPtr = 0xFF;																		\
				alphaPtr++;																				\
				__meth_033(__layout)							\
			}																			\
		}																								\
																										\
		 __meth_017__(__layout)								\
																										\
	}

#else


#define __meth_021__(__layout)

#define __meth_022__(__layout)

#endif 

#ifndef ENABLE_LINES_STYLES

#define __meth_023__(__layout)																			\
	void																								\
	LLManager::drawHLineDynamic_##__layout (uint16 yCoord, uint16 startx, uint16 width, uint8 __lcr, uint8 __lcg, uint8 __lcb)
#else

#define __meth_023__(__layout)																			\
	void																								\
	LLManager::drawHLineDynamic_##__layout (uint16 yCoord, uint16 startx, uint16 width, uint8 __lcr, uint8 __lcg, uint8 __lcb, int drawStyle)
#endif 


#define __meth_024__(__layout)																		\
__meth_023__(__layout)																				\
{																									\
																			\
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))		\
	{																								\
		 __meth_014__(__layout)									\
		 __meth_018__(__layout)											\
	}																					\
}



 __meth_024__(888)
 __meth_024__(666)
 __meth_024__(565)
 __meth_024__(555)
 __meth_024__(332)
 __meth_024__(323)
 __meth_024__(233)

 __meth_023__(A888)
{
	
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))
	{
		
		 __meth_014__(A888)
#ifdef ENABLE_T2K_TV_EFFECTS
		LLM_MEM_BUF_TYPE shadowColor;
		int32 shadowDX = 0;
		register LLM_MEM_BUF_TYPE bufCol = 0;
		LLM_MEM_BUF_TYPE *shadowBuffer = NULL;
#endif 
			
		if(yCoord < this->bufferHeight)
		{
			LLM_MEM_BUF_TYPE_A888 *buffer    =  tempBuffer + yCoord * this->bufferWidth + startx;
			LLM_MEM_BUF_TYPE_A888 *endBuffer =  buffer + width;
			LLM_MEM_BUF_TYPE_A888 tempForeColor;

#ifdef ENABLE_T2K_TV_EFFECTS
			shadowDX = this->filterParam.tvfilterParams.dX;
			if((this->fontStyle & LLMFontLeftShadowed) && (startx > shadowDX) )
			{
				shadowDX = -shadowDX;
			}

			if( (this->fontStyle & LLMFontLeftShadowed) || (this->fontStyle & LLMFontRightShadowed))
			{
				shadowBuffer = buffer + this->bufferWidth + shadowDX;
			}
#endif 
				
			if(this->colorFormat == LLMColorFormat_RGB)
			{
				tempForeColor = (LLM_MEM_BUF_TYPE_A888)LLM_GET_COLOR_A888_ARGB(0xFF, __lcr, __lcg, __lcb);
#ifdef ENABLE_T2K_TV_EFFECTS
				shadowColor = (LLM_MEM_BUF_TYPE_A888)LLM_GET_COLOR_A888_ARGB(0xFF, this->shadowR, this->shadowG, this->shadowB);
#endif 
			}
			else
			{
				tempForeColor = (LLM_MEM_BUF_TYPE_A888)LLM_GET_COLOR_A888_ABGR(0xFF, __lcr, __lcg, __lcb);
#ifdef ENABLE_T2K_TV_EFFECTS
				shadowColor = (LLM_MEM_BUF_TYPE_A888)LLM_GET_COLOR_A888_ABGR(0xFF, this->shadowR, this->shadowG, this->shadowB);
#endif 
			}
		
#ifdef ENABLE_LINES_STYLES	
			if(drawStyle == 0)
#endif 
			{
				while(buffer < endBuffer)
				{
					*buffer = tempForeColor;
					buffer ++;
#ifdef ENABLE_T2K_TV_EFFECTS
					if(shadowBuffer)
					{
						bufCol = *shadowBuffer;
						if((bufCol == this->backColor) ||
						   ((bufCol != this->foreColor) && 
						   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))
						{
							*shadowBuffer = shadowColor;
						}
						shadowBuffer ++;
					}
#endif 
				}
			}
#ifdef ENABLE_LINES_STYLES
			else
			{
				while(buffer < endBuffer)
				{
					*buffer = tempForeColor;
					buffer += 2;
#ifdef ENABLE_T2K_TV_EFFECTS
					if(shadowBuffer)
					{
						bufCol = *shadowBuffer;
						if((bufCol == this->backColor) ||
						   ((bufCol != this->foreColor) && 
						   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))
						{
							*shadowBuffer = shadowColor;
						}
						shadowBuffer += 2;
					}
#endif 
				}
			}
#endif 
		}
	}
}

 __meth_023__(MONO)
{
	UNUSED(__lcr);
	UNUSED(__lcg);
	UNUSED(__lcb);
	
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))
	{

		 __meth_014__(MONO)

		if(yCoord < this->bufferHeight)
		{
			LLM_MEM_BUF_TYPE_MONO * buffer = tempBuffer + yCoord * this->bufferRowBytes;
			uint16 endx = (uint16)(startx + width);

#ifdef ENABLE_ALPHA_CHANNEL
			if(this->alphaBuffer == NULL)
			{
#endif 
#ifdef ENABLE_LINES_STYLES
				if(drawStyle == 0)
#endif 
				{
					while(startx < endx )
					{
						buffer[startx >> 3] |= (0x80 >> (startx & 7));
						startx ++;
					}
				}
#ifdef ENABLE_LINES_STYLES
				else
				{
					while(startx < endx )
					{
						buffer[startx >> 3] |= (0x80 >> (startx & 7));
						startx += 2;
					}
				}
#endif 
#ifdef ENABLE_ALPHA_CHANNEL
			}
			else
			{
				uint8 *alphaPtr = this->alphaBuffer + yCoord * this->bufferWidth + startx;
				
#ifdef ENABLE_LINES_STYLES
				if(drawStyle == 0)
#endif 
				{
					while(startx < endx )
					{
						buffer[startx >> 3] |= (0x80 >> (startx & 7));
						startx ++;
						
						*alphaPtr = 0xFF;
						alphaPtr++;
					}
				}
#ifdef ENABLE_LINES_STYLES
				else
				{
					while(startx < endx )
					{
						buffer[startx >> 3] |= (0x80 >> (startx & 7));
						startx += 2;
						
						*alphaPtr = 0xFF;
						alphaPtr += 2;
					}
				}
#endif 
			}
#endif 

		}
	}
}


 __meth_023__(GRAY)
{
	UNUSED(__lcr);
	UNUSED(__lcg);
	UNUSED(__lcb);	
	
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))
	{
		 __meth_014__(GRAY)

		if(yCoord < this->bufferHeight)
		{
			LLM_MEM_BUF_TYPE_GRAY * buffer   = tempBuffer + yCoord * this->bufferRowBytes + startx;
			LLM_MEM_BUF_TYPE_GRAY *endBuffer =  buffer + width;
			
#ifdef ENABLE_ALPHA_CHANNEL
			if(this->alphaBuffer == NULL)
			{
#endif 
#ifdef ENABLE_LINES_STYLES
				if(drawStyle == 0)
#endif 
				{
					while(buffer < endBuffer)
					{
						*buffer = 0xFF;
						buffer ++;
					}
				}
#ifdef ENABLE_LINES_STYLES
				else
				{
					while(buffer < endBuffer)
					{
						*buffer = 0xFF;
						buffer += 2;
					}
				}
#endif 
#ifdef ENABLE_ALPHA_CHANNEL
			}
			else
			{
				uint8 *alphaPtr = this->alphaBuffer + yCoord * this->bufferWidth + startx;
				
#ifdef ENABLE_LINES_STYLES
				if(drawStyle == 0)
#endif 
				{
					while(buffer < endBuffer)
					{
						*buffer = 0xFF;
						buffer ++;
						
						*alphaPtr = 0xFF;
						alphaPtr++;
					}
				}
#ifdef ENABLE_LINES_STYLES
				else
				{
					while(buffer < endBuffer)
					{
						*buffer = 0xFF;
						buffer += 2;
						
						*alphaPtr = 0xFF;
						alphaPtr += 2;
					}
				}
#endif 
			}
#endif 
		}
	}
}

#endif

#ifndef ENABLE_DYNAMIC_COLOR
void
LLManager:: drawHLine(uint16 yCoord, uint16 startx, uint16 width, uint8 lineColorR, uint8 lineColorG, uint8 lineColorB, int drawStyle)
{
	
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))
	{
#ifndef LLM_NO_COLOR_LCD_FILTERS
		LLM_MEM_BUF_TYPE lineColor = LLM_GET_COLOR(lineColorR, lineColorG, lineColorB);

#ifdef ENABLE_T2K_TV_EFFECTS
		LLM_MEM_BUF_TYPE shadowColor = LLM_GET_COLOR(this->shadowR, this->shadowG, this->shadowB);
		int32 shadowDX = 0;
		LLM_MEM_BUF_TYPE *shadowBuffer = NULL;
		register LLM_MEM_BUF_TYPE bufCol = 0;
#endif 

#else
		UNUSED(lineColorR);
		UNUSED(lineColorG);
		UNUSED(lineColorB);
#endif 
		
		LLM_AssureInternalState(( (startx + width - 1) < (uint16)this->logicalWidth), LLM_ERR_INTERNAL_FINAL_RENDER);
		
		yCoord = (uint16)(yCoord - this->originY);
		
		
		if((uint32)(startx + width) > (uint32)(this->originX + this->bufferWidth))
		{
			width = (uint16)(this->originX + this->bufferWidth - startx);
		}

		
		if(startx < this->originX)
		{
			width = (uint16)(width - (this->originX - startx + 1));
			startx = 0;
		}
		else
		{
			startx = (uint16)(startx - this->originX);
		}

		if(yCoord < this->bufferHeight)
		{
#ifdef LLM_COLOR_FORMAT_MONO
			
			LLM_MEM_BUF_TYPE * buffer = this->memoryBuffer + yCoord * this->bufferRowBytes;
			uint16 endx = (uint16)(startx + width);
			
			
			if(drawStyle == 0)
			{
				while(startx < endx )
				{
					buffer[startx >> 3] |= (0x80 >> (startx & 7));
					startx ++;
				}
			}
			else
			{
				while(startx < endx )
				{
					buffer[startx >> 3] |= (0x80 >> (startx & 7));
					startx += 2;
				}
			}
			
#elif defined (LLM_COLOR_FORMAT_GRAY)
			LLM_MEM_BUF_TYPE * buffer = this->memoryBuffer + yCoord * this->bufferRowBytes + startx;
			LLM_MEM_BUF_TYPE *endBuffer = buffer + width;
			
			if(drawStyle == 0)
			{
				while(buffer < endBuffer)
				{
					*buffer = 0xFF;
					buffer ++;
				}
			}
			else
			{
				while(buffer < endBuffer)
				{
					*buffer = 0xFF;
					buffer += 2;
				}				
			}
#else
			
			LLM_MEM_BUF_TYPE *buffer = this->memoryBuffer + yCoord * this->bufferWidth + startx;
			LLM_MEM_BUF_TYPE *endBuffer = buffer + width;

#ifdef ENABLE_T2K_TV_EFFECTS
			shadowDX = this->filterParam.tvfilterParams.dX;
			if((this->fontStyle & LLMFontLeftShadowed) && (startx > shadowDX) )
			{
				shadowDX = -shadowDX;
			}
			if( (this->fontStyle & LLMFontLeftShadowed) || (this->fontStyle & LLMFontRightShadowed ))
			{
				shadowBuffer = buffer + this->bufferWidth + shadowDX;
			}
#endif 
			
#ifdef ENABLE_ALPHA_CHANNEL
			if(this->alphaBuffer == NULL)
			{
#endif 
				
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
				lineColor = lineColor | 0xFF000000;
#ifdef ENABLE_T2K_TV_EFFECTS
				shadowColor = shadowColor | 0xFF000000;
#endif 
#endif 
				if(drawStyle == 0)
				{
					while(buffer < endBuffer)
					{
						*buffer = lineColor;
						buffer ++;
#ifdef ENABLE_T2K_TV_EFFECTS
						if(shadowBuffer)
						{
							bufCol = *shadowBuffer;
							if((bufCol == this->backColor) ||
							   ((bufCol != this->foreColor) && 
							   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))
							{
								*shadowBuffer = shadowColor;
							}
							shadowBuffer ++;
						}
#endif 
					}
				}
				else
				{
					while(buffer < endBuffer)
					{
						*buffer = lineColor;
						buffer += 2;
#ifdef ENABLE_T2K_TV_EFFECTS
						if(shadowBuffer)
						{
							if((bufCol == this->backColor) ||
							   ((bufCol != this->foreColor) && 
							   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))
							{
								*shadowBuffer = shadowColor;
							}
							shadowBuffer += 2;
						}
#endif 
					}
				}				
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
				lineColor = lineColor & 0x00FFFFFF;
#ifdef ENABLE_T2K_TV_EFFECTS
				shadowColor = shadowColor & 0x00FFFFFF;
#endif 
#endif 
				
#ifdef ENABLE_ALPHA_CHANNEL
			}
			else
			{
#ifdef ENABLE_LCD_SUPPORT
				if(this->aliasMode == LLMSubPixelAlias)
				{
					uint8 *alphaPtr = this->alphaBuffer + 3*(yCoord * this->bufferWidth + startx);
#ifdef ENABLE_T2K_TV_EFFECTS
					uint8 *shadowAlphaPtr = alphaPtr + 3*(this->bufferWidth + shadowDX);
#endif 
					if(drawStyle == 0)
					{				
						while(buffer < endBuffer)
						{
							*buffer = lineColor;
							buffer ++;
							
							*alphaPtr++ = 0xFF;
							*alphaPtr++ = 0xFF;
							*alphaPtr++ = 0xFF;
#ifdef ENABLE_T2K_TV_EFFECTS
							if(shadowBuffer)
							{
								bufCol = *shadowBuffer;
								if((bufCol == this->backColor) ||
								   ((bufCol != this->foreColor) && 
								   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))
								{
									*shadowBuffer = shadowColor;
								}
								shadowBuffer ++;
								
								*shadowAlphaPtr++ = 0xFF;
								*shadowAlphaPtr++ = 0xFF;
								*shadowAlphaPtr++ = 0xFF;
							}
#endif 
						}
					}
					else
					{
						while(buffer < endBuffer)
						{
							*buffer = lineColor;
							buffer += 2;
							
							*alphaPtr++ = 0xFF;
							*alphaPtr++ = 0xFF;
							*alphaPtr++ = 0xFF;
							alphaPtr+= 3;
#ifdef ENABLE_T2K_TV_EFFECTS
							if(shadowBuffer)
							{
								bufCol = *shadowBuffer;
								if((bufCol == this->backColor) ||
								   ((bufCol != this->foreColor) && 
								   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))
								{
									*shadowBuffer = shadowColor;
								}
								shadowBuffer += 2;
								
								*shadowAlphaPtr++ = 0xFF;
								*shadowAlphaPtr++ = 0xFF;
								*shadowAlphaPtr++ = 0xFF;
								shadowAlphaPtr += 3;
							}
#endif 
						}
					}
				}
				else
#endif 
				{
					uint8 *alphaPtr = this->alphaBuffer + yCoord * this->bufferWidth + startx;
#ifdef ENABLE_T2K_TV_EFFECTS
					uint8 *shadowAlphaPtr = alphaPtr + this->bufferWidth + shadowDX;
#endif 
					if(drawStyle == 0)
					{				
						while(buffer < endBuffer)
						{
							*buffer = lineColor;
							buffer ++;
							
							*alphaPtr = 0xFF;
							alphaPtr++;
#ifdef ENABLE_T2K_TV_EFFECTS
							if(shadowBuffer)
							{
								bufCol = *shadowBuffer;
								if((bufCol == this->backColor) ||
								   ((bufCol != this->foreColor) && 
								   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))
								{
									*shadowBuffer = shadowColor;
								}
								shadowBuffer ++;
								
								*shadowAlphaPtr = 0xFF;
								shadowAlphaPtr++;
							}
#endif 
						}
					}
					else
					{
						while(buffer < endBuffer)
						{
							*buffer = lineColor;
							buffer += 2;
							
							*alphaPtr = 0xFF;
							alphaPtr+= 2;
#ifdef ENABLE_T2K_TV_EFFECTS
							if(shadowBuffer)
							{
								bufCol = *shadowBuffer;
								if((bufCol == this->backColor) ||
								   ((bufCol != this->foreColor) && 
								   (LLM_GET_COLOR_DIST(bufCol, this->backColor) < LLM_GET_COLOR_DIST(bufCol, this->foreColor))))
								{
									*shadowBuffer = shadowColor;
								}
								shadowBuffer += 2;
								
								*shadowAlphaPtr = 0xFF;
								shadowAlphaPtr += 2;
							}
#endif 
						}
					}
				}
			}
#endif 
#endif 
			
		}
	}
}
#endif 


#ifdef ENABLE_DYNAMIC_COLOR

#define __meth_025__(__layout)																					\
	void LLManager::clearAreaDynamic_##__layout(void * memoryBuffer,int x1,int x2,int y1,int y2)				\
	{																											\
	int x,y,k;																									\
	LLM_MEM_BUF_TYPE_##__layout tempBackColor;																	\
	k = y1 * this->bufferWidth;																					\
	if(this->colorFormat == LLMColorFormat_RGB)																	\
	{																											\
		tempBackColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_RGB(this->backGroundR, this->backGroundG, this->backGroundB);	\
	}																											\
	else																										\
	{																											\
		tempBackColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_BGR(this->backGroundR, this->backGroundG, this->backGroundB);	\
	}																											\
	LLM_MEM_BUF_TYPE_##__layout * tempBuffer = (LLM_MEM_BUF_TYPE_##__layout *) memoryBuffer;					\
	for(y = y1; y <= y2; y++)																					\
	{																											\
		for(x = x1; x <= x2; x++)																				\
		{																										\
			tempBuffer[k + x] = (LLM_MEM_BUF_TYPE_##__layout )tempBackColor;									\
		} 																							\
		k += this->bufferWidth;																					\
	}																											\
}

 __meth_025__(888)
 __meth_025__(666)
 __meth_025__(565)
 __meth_025__(555)
 __meth_025__(332)
 __meth_025__(323)
 __meth_025__(233)
 __meth_025__(A888)

void LLManager::clearAreaDynamic_MONO(void * memoryBuffer,int x1,int x2,int y1,int y2)
{
	int x,y,k;
	k = y1 * this->bufferWidth;
	LLM_MEM_BUF_TYPE_MONO * tempBuffer = (LLM_MEM_BUF_TYPE_MONO *) memoryBuffer;
	for(y = y1; y <= y2; y++)
	{
		for(x = x1; x <= x2; x++)
		{
			tempBuffer[k + (x >> 3)] &= ~(0x80 >> ( x & 7));
		}
		k += this->bufferRowBytes;
	}
}

void LLManager::clearAreaDynamic_GRAY(void * memoryBuffer,int x1,int x2,int y1,int y2)
{
	int x,y,k;
	k = y1 * this->bufferWidth;
	LLM_MEM_BUF_TYPE_GRAY * tempBuffer = (LLM_MEM_BUF_TYPE_GRAY *) memoryBuffer;
	for(y = y1; y <= y2; y++)
	{
		for(x = x1; x <= x2; x++)
		{
			tempBuffer[k + x ] = 0x00;
		}
		k += this->bufferRowBytes;
	}
}

#endif 


