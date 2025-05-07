/*
 * otfcolor.cpp
 * $Header: /home/archive/Panorama/layout/LLManager/src/LLMColor.cpp,v 1.27 2010-06-29 08:16:54 himanshu Exp $
 * Font Fusion Copyright (c) 1989-2007 all rights reserved by Bitstream Inc.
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
#endif /* LLM_LLCONFIG_HEADER */
#include LLM_LLMANAGER_HEADER

const LLManager::LayoutMethodPtr LLManager::layoutMethodArray[] =
{
	&LLManager::layoutStringUnicode,
	&LLManager::layoutStringUTF16  ,
	&LLManager::layoutStringASCII  ,
	&LLManager::layoutStringUTF8
};

#ifdef ENABLE_DELTA_LAYOUT
const LLManager::AdjustUlistMethodPtr LLManager::adjustUlistArray[] =
{
	&LLManager::adjustUlistUnicode,
	&LLManager::adjustUlistUTF16,
	&LLManager::adjustUlistASCII,
	&LLManager::adjustUlistUTF8
};
#endif /* ENABLE_DELTA_LAYOUT */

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
#endif /* ENABLE_DYNAMIC_COLOR */

#ifndef ENABLE_DYNAMIC_COLOR
void
LLManager :: placeGlyphOnBuffer(int32 X, int32 Y)
{
	/* At present for the sake of demo rendering the first char
	* only */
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
#endif /* LLM_NO_COLOR_LCD_FILTERS */
	
	width = fontInst.scaler->width;
	CLIENT_ASSERT( width <= fontInst.scaler->rowBytes * 8 );
	height = fontInst.scaler->height;

	X = X - originX;
	Y = Y - originY;
	
	/* Take care if X or Y is negative. Need to shift them to zero */
	/* Lokesh: 15Jan2004: I wud say this is somewhat contradictory. Shld this be done
	 * or not. Right now lets makeit to zero. */
	/**
	 * Lokesh: 06Apr2005: Lets clip the text which goes left of the real boundary. 
	 */
	if(X < 0)
	{
		/* Get the Distance from where we shld actually render */
		clipX = -X;
		/* Basically its Zero */
		X -= X;
	};/* end if */

	/* Lokesh: 06Apr2005: Not supporting Y Start clip right now. May be we shld */
	/* Lokesh: 13Apr2005: I think we shld have the Y clippng too. */
	if(Y < 0)
	{
		clipY = -Y;
		
#ifndef LLM_NO_COLOR_LCD_FILTERS
		if(fontInst.scaler->baseARGB != NULL)
		{
			/* Move foward in the bitmap too */
			k += fontInst.scaler->width * clipY;
		}
		else
#endif
		{
			/* Move foward in the bitmap too */
			k += fontInst.scaler->rowBytes * clipY;
		}/* end else if */

		Y -= Y;
	}/* end if */

#ifdef LLM_COLOR_FORMAT_MONO

	/* Lokesh: 09Jun2005: No bad thing now, we use this way for all cases */
	/* Bad thing to declare variables in the mid, but doing so as to avoid
	 * exra macro conditions */
	k1 = Y * ((this->bufferWidth + 7) >> 3);

	/* can be copied byte by byte also and can keep the first and the last byte
	 * copy bit by bit */
	for ( y = clipY/*0*/;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )
	{
		for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )
		{
			if((fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7))))
			{
				this->memoryBuffer[k1 + ((X + x - clipX) >> 3)] |= 0x80 >> ((x + X) & 7);
			}/* end if */

		}/* end for */

		k += fontInst.scaler->rowBytes;
		k1 += this->bufferRowBytes;

	}/* end for */

#elif defined(LLM_COLOR_FORMAT_GRAY)

	/* Lokesh: 09Jun2005: Initiate the row buffer variable here */
	k1 = Y * this->bufferWidth;

	if(/* LLM_IS_MONO_GLYPH */ __glb_cond_000__)
	{
		
		for ( y = clipY ;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )
		{
			for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				if(fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7)))
				{
					/* Lokesh: 31Mar2009: Not used by many but some as MyFonts.com. If ENABLE_T2K_BLACK_VALUE is enabled then we do not scale */
#ifndef ENABLE_T2K_BLACK_VALUE
					this->memoryBuffer[k1 + (X + x - clipX)] = 0xFF;
#else
					this->memoryBuffer[k1 + (X + x - clipX)] = T2K_BLACK_VALUE;					
#endif /* ENABLE_T2K_BLACK_VALUE */
				}/* end if */

			}/* end for */

			k += fontInst.scaler->rowBytes;
			k1 += this->bufferRowBytes;

		}/* end for */
	}
	else if(this->aliasMode == LLMGrayScaleAlias)
	{
		register uint8 alpha;
		for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
		{
			for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				alpha = (uint8)((fontInst.scaler->baseAddr[ k + x ]) & 0xff);
				
				/* Lokesh: 31Mar2009: Not used by many but some as MyFonts.com. If ENABLE_T2K_BLACK_VALUE is enabled then we do not scale */
#ifndef ENABLE_T2K_BLACK_VALUE
				alpha = (uint8)(alpha + alpha + (alpha >> 5));
#endif /* ENABLE_T2K_BLACK_VALUE */
				
				if(alpha > this->memoryBuffer[k1 + (X + x - clipX)])
				{
					/* Translate 0-126 to 0-255 and assign */
					this->memoryBuffer[k1 + (X + x - clipX)] = alpha;
				}
				
			}/* end for */

			k += fontInst.scaler->rowBytes;
			k1 += this->bufferRowBytes;
		}/* end for */
	} /* end if */
#else

	/* Lokesh: 09Jun2005: Initiate the row buffer variable here */
	k1 = Y * this->bufferWidth;

	/* if baseARGB is not null the we have the TV and other
	 * effects. This has more priority, this will not be there
	 * if monochrome buffer is chosen.
	 */
	if(fontInst.scaler->baseARGB != NULL)
	{
		register uint32 alpha;
		register uint32 baseARGB;
		
		for ( y = clipY /*0*/; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
		{
			for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				baseARGB = fontInst.scaler->baseARGB[ k + x ];
				alpha = ((baseARGB >> 24) & 0xff) ;
				
				/* If only the background color then do not set the pixel */
				if(alpha != 0)
				{
					bufCol = this->memoryBuffer[k1 + (X + x - clipX)];
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
					if(this->alphaFactor != 100)
					{
						alpha = (alpha * this->alphaFactor)/100;
					}
#endif /* ENABLE_RUN_LEVEL_ALPHA */
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
					/* In case of ARBG, we are updating buffer with Alpha and foreColor only if buffer Alpha is 
					 * either 255 or new Alpha is greater than current buffer Alpha.
					 */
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
#endif /* ENABLE_ALPHA_CHANNEL */
					{
						alpha ++;
						
						/* ptrBuf = &this->memoryBuffer[(Y + y - clipY) * this->bufferWidth + (X + x - clipX)]; */
						
						tmpCol = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR( BlendAlpha(((baseARGB >> 16) & 0xff), backGroundR, alpha),
																  BlendAlpha(((baseARGB >>  8) & 0xff), backGroundG, alpha),
																  BlendAlpha(((baseARGB      ) & 0xff), backGroundB, alpha));
						
						/* Lokesh: 08Jun2005: Okay here if the back pixel is back color (this may hapen even if
						 * we have checked for the alpha because at low resolutio devices we can still have the
						 * resultant color equal to the back color even though the alpha is not zero) then render
                         * the text immediately, else if the backpixel is not fore ground and the distance between
                         * the current back pixel and the current fore color is greater then the distance of the
                         * fore color and the new target pixel then only render
                         * the color. So the last monsterous comparison will only happen for very few cases */
						if((bufCol == this->backColor) ||
						   ((bufCol != this->foreColor) && (LLM_GET_COLOR_DIST(bufCol, this->foreColor) > LLM_GET_COLOR_DIST(tmpCol, this->foreColor))))
						{
#ifndef LLM_COLOR_LAYOUT_A8R8G8B8
							this->memoryBuffer[k1 + (X + x - clipX)] = tmpCol;
#else
							this->memoryBuffer[k1 + (X + x - clipX)] = (bufCol & 0xFF000000) | tmpCol;
#endif /* LLM_COLOR_LAYOUT_A8R8G8B8 */
						}/* end if */
					}/* end else if */
				}/* end if */
			}/* end for */

			/*k += scaler->rowBytes;*/
			k += fontInst.scaler->width;
			k1 += this->bufferWidth;

		}/* end for */
	}
	else
	{
		/**
	     * If none of the effects are chosen then this section is executed.
		 * When no-antialiasing is chosen the the TV effects are never turned ON.
		 *
		 * If no antilaiasing is done, just see the bit and place the for
		 * or back color on the buffer */
		if(/* LLM_IS_MONO_GLYPH */ __glb_cond_000__)
		{
#if (defined LLM_COLOR_LAYOUT_A8R8G8B8) && (defined ENABLE_RUN_LEVEL_ALPHA)
			uint32 realAlpha = ((0xFF * this->alphaFactor)/100) << 24;
#endif /* LLM_COLOR_LAYOUT_A8R8G8B8 */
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
#endif /* ENABLE_RUN_LEVEL_ALPHA */
#else
						this->memoryBuffer[k1 + (X + x - clipX)] = this->foreColor;
						
#if defined(ENABLE_ALPHA_CHANNEL)
						if(this->alphaBuffer != NULL)
						{
							this->alphaBuffer[k1 + (X + x - clipX)] = 0xff;
						}/* end if */
#endif /* ENABLE_ALPHA_CHANNEL */
#endif /* LLM_COLOR_LAYOUT_A8R8G8B8 */

					}/* end if */

				}/* end for */

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}/* end for */

		}
		else if(this->aliasMode == LLMGrayScaleAlias)
		{
			register uint32 alpha;
			for ( y = clipY /*0*/; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
			{
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					bufCol = this->memoryBuffer[k1 + (X + x - clipX)];
					alpha = (fontInst.scaler->baseAddr[ k + x ]) & 0xff;
					
					/* If only the background color then do not set the pixel */
					if(alpha != 0)
					{
					/* Translate 0-126 to 0-255 */
					alpha = alpha + alpha + (alpha >> 5);
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
						if(this->alphaFactor != 100)
					{
							alpha = (alpha * this->alphaFactor)/100;
						}/* end if */
#endif /* ENABLE_RUN_LEVEL_ALPHA */
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
						/* In case of ARBG, we are updating buffer with Alpha and foreColor only if buffer Alpha is 
						 * either 255 or new Alpha is greater than current buffer Alpha.
						 */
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
							}/* end if */
						else
#endif /* ENABLE_ALPHA_CHANNEL */
						{
							/* Map to 1 to 256 */
							alpha++;
							
							/* ptrBuf = &this->memoryBuffer[(Y + y - clipY) * this->bufferWidth + (X + x - clipX)]; */
							
							/* Get the the pixel by blending the back color and the
							 * background color, if alpha is 256 the its pure fore-ground
							 * color */
							tmpCol = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR(BlendAlpha(foreGroundR, backGroundR, alpha) ,
																	 BlendAlpha(foreGroundG, backGroundG, alpha) ,
																	 BlendAlpha(foreGroundB, backGroundB, alpha));
							
							
							/* Lokesh: 08Jun2005: Okay here if the back pixel is back color then render the text
							 * immediately, else if the backpixel is not fore ground and the distance between the
							 * current back pixel and the current fore color is greater then the distance of the
							 * fore color and the new target pixel then only render the color. */
							if((bufCol == this->backColor) ||
							   ((bufCol != this->foreColor) && (LLM_GET_COLOR_DIST(bufCol, this->foreColor) > LLM_GET_COLOR_DIST(tmpCol, this->foreColor))))
							{
#ifndef LLM_COLOR_LAYOUT_A8R8G8B8
								this->memoryBuffer[k1 + (X + x - clipX)] = tmpCol;
#else
								this->memoryBuffer[k1 + (X + x - clipX)] = (bufCol & 0xFF000000) | tmpCol;
#endif /* LLM_COLOR_LAYOUT_A8R8G8B8 */
							}/*end if */
						}/* end else if */
					}/* end if */

				}/* end for */

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}/* end for */

		}
#ifdef ENABLE_LCD_SUPPORT
		else if(this->aliasMode == LLMSubPixelAlias)
		{
			register uint32 argb;
#ifdef ENABLE_ALPHA_CHANNEL
			register uint32 k3;
			register uint32 lcdAlpha;
#endif /* ENABLE_ALPHA_CHANNEL */
			
			LLM_ARGB_BUF_TYPE backColor = LLM_GET_STAND_COLOR(this->backGroundR,
															  this->backGroundG,
															  this->backGroundB);
			
#if (defined LLM_COLOR_LAYOUT_A8R8G8B8) && (defined ENABLE_RUN_LEVEL_ALPHA)
			uint32 realAlpha = ((0xFF * this->alphaFactor)/100) << 24;
#endif /* LLM_COLOR_LAYOUT_A8R8G8B8 */
			
			for ( y = clipY /*0*/; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
			{
				
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					argb = this->colorTable->ARGB[fontInst.scaler->baseAddr[ k + x ]] ;
					
					if((argb & 0xffffff) != backColor)
					{
						bufCol = this->memoryBuffer[k1 + (X + x - clipX)];

						/* For LCD we only case for the distance in G component */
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
#endif /* ENABLE_ALPHA_CHANNEL */
							{
#ifndef LLM_COLOR_LAYOUT_A8R8G8B8
								this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff);
#else
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
								this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)(realAlpha | LLM_GET_COLOR((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff));
#else
								this->memoryBuffer[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE)(0xFF000000 | LLM_GET_COLOR((argb>>16) & 0xff, (argb>>8) & 0xff, (argb) & 0xff));
#endif /* ENABLE_RUN_LEVEL_ALPHA */
#endif /* LLM_COLOR_LAYOUT_A8R8G8B8 */
							}/* end else if */
							
						}/* end if */
					}/* end if */

				}/* end for */

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}/* end for */

		}/* end if */
#endif /* ENABLE_LCD_SUPPORT */

	}/* end else if */
#endif /* LLM_COLOR_FORMAT_MONO */

}/* end method placeGlyphOnBuffer */
#endif /* ENABLE_DYNAMIC_COLOR */

/* LLM_CLEAR_MEM_BUFFER */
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
					}/* end else if */																					\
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
					}/* end switch */																					\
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
#endif /* LLM_COLOR_FORMAT_MONO || LLM_COLOR_FORMAT_GRAY */
	
#ifndef LLM_NO_COLOR_LCD_FILTERS
	LLM_MEM_BUF_TYPE bColor = LLM_GET_COLOR(red, green, blue);
#endif /* !#ifndef LLM_NO_COLOR_LCD_FILTERS */
	
#ifdef LLM_NO_COLOR_LCD_FILTERS
	UNUSED(red);
	UNUSED(green);
	UNUSED(blue);
#endif /* LLM_NO_COLOR_LCD_FILTERS */
	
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

#endif /* defined(LLM_COLOR_FORMAT_MONO) || defined(LLM_COLOR_FORMAT_GRAY) */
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
#endif /* defined(LLM_COLOR_FORMAT_MONO) || defined(LLM_COLOR_FORMAT_GRAY) */
			}while(index < num);
		}/* end switch */
	}/* end if */

#else

	uint32 num = this->bufferHeight * this->bufferWidth;

	switch(this->colorLayout)
	{
		case LLMColorLayout_R8G8B8:
		case LLMColorLayout_A8R8G8B8:
			/* LLM_CLEAR_MEM_BUFFER */ 
			__meth_000__(888, red, green, blue)
			
		case LLMColorLayout_R6G6B6:
			/* LLM_CLEAR_MEM_BUFFER */ 
			__meth_000__(666, red, green, blue)
			
		case LLMColorLayout_R5G6B5:
			/* LLM_CLEAR_MEM_BUFFER */ 
			__meth_000__(565, red, green, blue)
			
		case LLMColorLayout_R5G5B5:
			/* LLM_CLEAR_MEM_BUFFER */ 
			__meth_000__(555, red, green, blue)
			
		case LLMColorLayout_R3G3B2:
			/* LLM_CLEAR_MEM_BUFFER */ 
			__meth_000__(332, red, green, blue)
			
		case LLMColorLayout_R3G2B3:
			/* LLM_CLEAR_MEM_BUFFER */ 
			__meth_000__(323, red, green, blue)
			
		case LLMColorLayout_R2G3B3:
			/* LLM_CLEAR_MEM_BUFFER */ 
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
			}/* end switch */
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
		}/* end switch */
		break;
	}

#endif /* ENABLE_DYNAMIC_COLOR */

#ifdef ENABLE_ALPHA_CHANNEL
	/* Alpha is common for both modes */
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
		}/* end switch */
	}/* end if */
#endif /* ENABLE_ALPHA_CHANNEL */

}/* end method clearBuffer */


void
LLManager::clearArea (int32 x1, int32 y1, int32 x2, int32 y2)
{
#if !defined(ENABLE_DYNAMIC_COLOR) || defined(ENABLE_ALPHA_CHANNEL)
	register int32 x;
	register int32 y;
	register uint32 k;
#endif /* ENABLE_DYNAMIC_COLOR || ENABLE_ALPHA_CHANNEL */
	
	y1 = y1 - this->originY;
	y2 = y2 - this->originY;
	x1 = x1 - this->originX;
	x2 = x2 - this->originX;
	
	if((x2 < 0) || (y2 < 0) || (x1 > (int32)(this->bufferWidth - 1)) || (y1 > (int32)(this->bufferHeight - 1)))
	{
		return;
	}/* end if */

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
			this->memoryBuffer[k + x] = 0xFF000000 | this->backColor;
#else
			this->memoryBuffer[k + x] = this->backColor;
#endif /* LLM_COLOR_FORMAT_MONO */
		}/* end for */

#if defined(LLM_COLOR_FORMAT_MONO) || defined(LLM_COLOR_FORMAT_GRAY)
		k += this->bufferRowBytes;
#else
		k += this->bufferWidth;
#endif /* For Setting Buffer Width */
	}/* end for */
#else
	(this->*clearAreaPtr)(this->memoryBuffer, x1, x2, y1, y2);
#endif /* ENABLE_DYNAMIC_COLOR */

#ifdef ENABLE_ALPHA_CHANNEL
	if(this->alphaBuffer != NULL)
	{
		k = y1 * this->bufferWidth;
		
		for(y = y1; y <= y2; y++)
		{
			for(x = x1; x <= x2; x++)
			{
				this->alphaBuffer[k + x] = 0xFF;
			}/* end for */

			k += this->bufferWidth;

		}/* end for */
	}/* end if */
#endif /* ENABLE_ALPHA_CHANNEL */

}/* end method clearArea */

#ifdef ENABLE_DYNAMIC_COLOR

/*** Start Color Drivers ***/
/* Himanshu/Lokesh: 02Feb2007: Macros for the color drivers for differnt formats. We are using macros here to shorten the code length. */

/* The method starts */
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
}/* end if */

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
}/* end if */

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
	/* set the alpha channel here */																			\
	*shadowAlphaPtr++ = 0xFF;																					\
	*shadowAlphaPtr++ = 0xFF;																					\
	*shadowAlphaPtr++ = 0xFF;																					\
}/* end if */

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
	/* set the alpha channel here */																			\
	*shadowAlphaPtr++ = 0xFF;																					\
	*shadowAlphaPtr++ = 0xFF;																					\
	*shadowAlphaPtr++ = 0xFF;																					\
	shadowAlphaPtr += 3;																						\
}/* end if */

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
	/* set the alpha channel here */																			\
	*shadowAlphaPtr = 0xFF;																						\
	shadowAlphaPtr++;																							\
}/* end if */
							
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
	/* set the alpha channel here */																			\
	*shadowAlphaPtr = 0xFF;																						\
	shadowAlphaPtr += 2;																						\
}/* end if */

#define __meth_035(__layout)																					\
shadowDX = this->filterParam.tvfilterParams.dX;																	\
if((this->fontStyle & LLMFontLeftShadowed) && (startx > shadowDX) )												\
{																												\
	shadowDX = -shadowDX;																						\
}																												\
if( (this->fontStyle & LLMFontLeftShadowed) || (this->fontStyle & LLMFontRightShadowed ))						\
{																												\
	shadowBuffer = (LLM_MEM_BUF_TYPE_##__layout *)(buffer + this->bufferWidth + shadowDX);						\
}/* end if */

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
#endif /* ENABLE_T2K_TV_EFFECTS */

/* LLM_PLACE_BUFFER_DEFINE_SUBVARIABLES */
#define __meth_001__(__layout)	\
		register LLM_MEM_BUF_TYPE_##__layout bufCol;	\
		register LLM_MEM_BUF_TYPE_##__layout tmpCol;
#else
/* LLM_PLACE_BUFFER_DEFINE_SUBVARIABLES */
#define __meth_001__(__layout)
#endif /* LLM_NO_COLOR_LCD_FILTERS */

/* LLM_PLACE_BUFFER_DEFINE_VARIABLES */
#define __meth_002__(__layout)																					\
	register int32 x;																							\
	register int32 y;																							\
	register int32 k = 0;																						\
	register int32 k1;																							\
	register int32 clipX = 0;																					\
	register int32 clipY = 0;																					\
	int32 height, width;																						\
	/* LLM_PLACE_BUFFER_DEFINE_SUBVARIABLES */ __meth_001__(__layout)											\
	register uint32 alpha;																						\
	register uint32 baseARGB;																					\
	LLM_MEM_BUF_TYPE_##__layout tempForeColor;																	\
	LLM_MEM_BUF_TYPE_##__layout tempBackColor;

#ifndef LLM_NO_COLOR_LCD_FILTERS
/* LLM_PLACE_BUFFER_SUB_INIT_STATE */
#define __meth_003__								\
		if(fontInst.scaler->baseARGB != NULL)		\
		{											\
			k += fontInst.scaler->width * clipY;	\
		}											\
		else
#else
/* LLM_PLACE_BUFFER_SUB_INIT_STATE */
#define __meth_003__
#endif /* LLM_NO_COLOR_LCD_FILTERS */

/* LLM_PLACE_BUFFER_INIT_STATE */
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
	CLIENT_ASSERT( width <= fontInst.scaler->rowBytes * 8 );															\
	height = fontInst.scaler->height;																			\
																												\
	X = X - originX;																							\
	Y = Y - originY;																							\
																												\
	if(X < 0)																									\
	{																											\
		clipX = -X;																								\
		X -= X;																									\
	};/* end if */																								\
																												\
	if(Y < 0)																									\
	{																											\
		clipY = -Y;																								\
																												\
		/* LLM_PLACE_BUFFER_SUB_INIT_STATE */__meth_003__																							\
		{																										\
			k += fontInst.scaler->rowBytes * clipY;																\
		}/* end else if */																						\
																												\
		Y -= Y;																									\
	}/* end if */																								\
																												\
	k1 = Y * this->bufferWidth;


#ifdef ENABLE_LCD_SUPPORT
/* LLM_SUBPIXEL_FORMAT */
#define __meth_005__(__layout)																																							\
	    if(this->aliasMode == LLMSubPixelAlias)																																			\
		{																																												\
			LLM_ARGB_BUF_TYPE realBackColor = LLM_GET_STAND_COLOR(this->backGroundR,this->backGroundG,this->backGroundB);																\
			/* LLM_Subpixel_AlphaChannel_VarDecl */ __meth_009__(__layout)																																	\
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
											/* LLM_Subpixel_AlphaChannel */ __meth_010__(__layout)																						\
											{																																			\
												((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_##__layout)GET_FINAL_COLOR_VALUE((baseARGB>>16) & 0xff, (baseARGB>>8) & 0xff, (baseARGB) & 0xff,__layout,RGB); 	\
											}																																			\
										}/* end if */																																	\
								}																																						\
								else																																					\
								{																																						\
									if((bufCol == tempBackColor) ||	((bufCol != tempForeColor) &&																						\
										(GET_FINAL_COMP_DIST(bufCol, this->foreGroundG,__layout,BGR) > GET_FINAL_COMP_DIST((baseARGB>>8) & 0xff, this->foreGroundG,ayout,BGR))))		\
										{																																				\
											/* LLM_Subpixel_AlphaChannel */ __meth_010__(__layout)																						\
											{																																			\
												((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_##__layout)GET_FINAL_COLOR_VALUE((baseARGB>>16) & 0xff, (baseARGB>>8) & 0xff, (baseARGB) & 0xff,__layout,BGR);	\
											}																																			\
										}/* end if */																																	\
								}/* end else if */																																		\
						}/* end if */																																					\
																																														\
				}/* end for */																																							\
																																														\
				k += fontInst.scaler->rowBytes;																																			\
				k1 += this->bufferWidth;																																				\
			}/* end for */																																								\
		}
#else
/* LLM_SUBPIXEL_FORMAT */
#define __meth_005__(__layout)
#endif /* ENABLE_LCD_SUPPORT */

#ifdef ENABLE_ALPHA_CHANNEL
/* LLM_baseARGB_AlphaChannel */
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
		}/* end else if */																																																		\
	}																																																							\
	else

/* LLM_Mono_AlphaChannel */
#define __meth_007__(__layout)								\
	if(this->alphaBuffer != NULL)							\
	{														\
		this->alphaBuffer[k1 + (X + x - clipX)] = 0xff;		\
	}/* end if */

/* LLM_Gray_AlphaChannel */
#define __meth_008__(__layout)																		\
	if((this->alphaBuffer != NULL) && (alpha > this->alphaBuffer[k1 + (X + x - clipX)]))			\
	{																								\
		this->alphaBuffer[k1 + (X + x - clipX)] = (uint8)alpha;										\
		((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)]  = tempForeColor;	\
	}/* end if */																					\
	else

/* LLM_Subpixel_AlphaChannel_VarDecl */
#define __meth_009__(__layout)																		\
	register uint32 k3;																				\
	register uint32 lcdAlpha;

/* LLM_Subpixel_AlphaChannel */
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
/* LLM_baseARGB_AlphaChannel */
#define __meth_006__(__layout)
/* LLM_Mono_AlphaChannel */
#define __meth_007__(__layout)
/* LLM_Gray_AlphaChannel */
#define __meth_008__(__layout)
/* LLM_Subpixel_AlphaChannel_VarDecl */
#define __meth_009__(__layout)
/* LLM_Subpixel_AlphaChannel */
#define __meth_010__(__layout)
#endif /* ENABLE_ALPHA_CHANNEL */

/* LLM_baseARGB_FORMAT */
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
				/* LLM_baseARGB_AlphaChannel */ __meth_006__(__layout)																				\
				/* This is for the else from Alpha Macro */																							\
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
					}/* end if */																													\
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
					}/* end if */																													\
				}/* end else if */																													\
				}/* end else if */																													\
			}/* end if */																															\
																																					\
		}/* end for */																																\
																																					\
		k += fontInst.scaler->width;																												\
		k1 += this->bufferWidth;																													\
																																					\
	}/* end for */																																	\
}																																					\
else																																				\
{																																					\
	if(/* LLM_IS_MONO_GLYPH */ __glb_cond_000__)																															\
	{																																				\
		for ( y = clipY;  (y < height) && ((uint32)(y + Y) < this->bufferHeight); y++ )																\
		{																																			\
			for ( x = clipX; ((y + Y)>=0) && (x < width) && ((uint32)(x + X) < this->bufferWidth); x++ )											\
			{																																		\
				if(fontInst.scaler->baseAddr[ k + (x>>3) ] & (0x80 >> (x&7)))																		\
				{																																	\
					/* LLM_Mono_AlphaChannel */ __meth_007__(__layout)																									\
					((LLM_MEM_BUF_TYPE_##__layout *)this->memoryBuffer)[k1 + (X + x - clipX)] = tempForeColor;										\
				}/* end if */																														\
																																					\
			}/* end for */																															\
																																					\
			k += fontInst.scaler->rowBytes;																											\
			k1 += this->bufferWidth;																												\
																																					\
		}/* end for */																																\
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
					/* LLM_Gray_AlphaChannel */ __meth_008__(__layout)																				\
					{																																\
					/* this block is for the else from the upper macro */																			\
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
						}/*end if */																												\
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
						}/*end if */																												\
					}/* end else if */																												\
					}/* end else if */																												\
				}/* end if */																														\
			}/* end for */																															\
																																					\
			k += fontInst.scaler->rowBytes;																											\
			k1 += this->bufferWidth;																												\
																																					\
		}/* end for */																																\
	}/* end else if */																																\
}/* end else if */

/* DECLARE_LLM_PLACE_BUFFER_DRIVER */
#define __meth_012__(__layout)										\
void																\
LLManager::placeGlyphOnBufferDynamic_##__layout (int32 X, int32 Y)	\
{																	\
	/* LLM_PLACE_BUFFER_DEFINE_VARIABLES */ __meth_002__(__layout)	\
	/* LLM_PLACE_BUFFER_INIT_STATE */ __meth_004__(__layout)		\
	/* LLM_baseARGB_FORMAT */ __meth_011__(__layout);				\
	/* LLM_SUBPIXEL_FORMAT */ __meth_005__(__layout);				\
}/* end method placeGlyphOnBufferDynamic_##__layout */

/* The various drivers for different color format one by one */
/* DECLARE_LLM_PLACE_BUFFER_DRIVER */ __meth_012__(888)
/* DECLARE_LLM_PLACE_BUFFER_DRIVER */ __meth_012__(666)
/* DECLARE_LLM_PLACE_BUFFER_DRIVER */ __meth_012__(565)
/* DECLARE_LLM_PLACE_BUFFER_DRIVER */ __meth_012__(555)
/* DECLARE_LLM_PLACE_BUFFER_DRIVER */ __meth_012__(332)
/* DECLARE_LLM_PLACE_BUFFER_DRIVER */ __meth_012__(323)
/* DECLARE_LLM_PLACE_BUFFER_DRIVER */ __meth_012__(233)

void 
LLManager :: placeGlyphOnBufferDynamic_A888 (int32 X, int32 Y)
{
	/* LLM_PLACE_BUFFER_DEFINE_VARIABLES */__meth_002__(A888)
	/* LLM_PLACE_BUFFER_INIT_STATE */ __meth_004__(A888)

	if(fontInst.scaler->baseARGB != NULL)
	{
		for ( y = clipY ; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
		{
			for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
			{
				baseARGB = fontInst.scaler->baseARGB[ k + x ];
				alpha = ((baseARGB >> 24) & 0xff) ;
				
				/* If only the background color then do not set the pixel */
				if(alpha != 0)
				{
					bufCol =((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)];
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
					if(this->alphaFactor != 100)
					{
						alpha = (alpha * this->alphaFactor)/100;
					}
#endif /* ENABLE_RUN_LEVEL_ALPHA */
					if( ((bufCol & 0xFF000000) == 0xFF000000) || (alpha > ((bufCol >> 24) & 0xFF)) )
					{
						((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)((uint32)(alpha << 24) |  LLM_GET_COLOR_888_RGB(((baseARGB >> 16) & 0xff), ((baseARGB >>  8) & 0xff), (baseARGB & 0xff)));
					}/* end if */
					else
					{
						alpha ++;
						tmpCol = (LLM_MEM_BUF_TYPE)LLM_GET_COLOR( BlendAlpha(((baseARGB >> 16) & 0xff), backGroundR, alpha),
																  BlendAlpha(((baseARGB >>  8) & 0xff), backGroundG, alpha),
																  BlendAlpha(((baseARGB      ) & 0xff), backGroundB, alpha));
						
						if((bufCol == this->backColor) || ((bufCol != this->foreColor) && (LLM_GET_COLOR_DIST(bufCol, this->foreColor) > LLM_GET_COLOR_DIST(tmpCol, this->foreColor))))
						{
							((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (bufCol & 0xFF000000) | tmpCol;
						}/* end if */
					}/* end else if */
				}/* end if */
			}/* end for */

			/*k += scaler->rowBytes;*/
			k += fontInst.scaler->width;
			k1 += this->bufferWidth;

		}/* end for */
	}
	else
	{
		if(/* LLM_IS_MONO_GLYPH */ __glb_cond_000__)
		{
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
			uint32 realAlpha = ((0xFF * this->alphaFactor)/100) << 24;
#endif /* ENABLE_RUN_LEVEL_ALPHA */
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
#endif /* ENABLE_RUN_LEVEL_ALPHA */
					}/* end if */
				}/* end for */

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}/* end for */
		}
		else if(this->aliasMode == LLMGrayScaleAlias)
		{
			for ( y = clipY; (y < height) && ((uint32)(y + Y) < this->bufferHeight) ; y++ )
			{
				for ( x = clipX; (x < width) && ((y + Y) >= 0) && ((uint32)(x + X) < this->bufferWidth); x++ )
				{
					alpha = (fontInst.scaler->baseAddr[ k + x ]) & 0xff;
					
					/* If only the background color then do not set the pixel */
					if(alpha != 0)
					{
						/* Translate 0-126 to 0-255 */
						alpha = alpha + alpha + (alpha >> 5);
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
						alpha = (alpha * this->alphaFactor)/100;
#endif /* #if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA) */
					
						if(alpha > ((((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] >> 24) & 0xFF))
						{
							((LLM_MEM_BUF_TYPE_A888 *)this->memoryBuffer)[k1 + (X + x - clipX)] = (LLM_MEM_BUF_TYPE_A888)((uint32)(alpha << 24) | tempForeColor);
						}/* end if */
						else
						{
							/* Map to 1 to 256 */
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
										}/*end if */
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
										}/*end if */
									}/* end else if */
						}/* end else if */
					}/* end if */

				}/* end for */

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}/* end for */
		}
#ifdef ENABLE_LCD_SUPPORT
		else if(this->aliasMode == LLMSubPixelAlias)
		{
			LLM_ARGB_BUF_TYPE realBackColor = LLM_GET_STAND_COLOR(this->backGroundR,this->backGroundG,this->backGroundB);
#if (defined ENABLE_EXTRA_RUN_PROPS) && (defined ENABLE_RUN_LEVEL_ALPHA)
			uint32 realAlpha = ((0xFF * this->alphaFactor)/100) << 24;
#endif /* ENABLE_RUN_LEVEL_ALPHA */
			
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
#endif /* ENABLE_RUN_LEVEL_ALPHA */
							}/* end if */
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
#endif /* ENABLE_RUN_LEVEL_ALPHA */
							 }/* end if */
						}/* end else if */										
					}/* end if */
				}/* end for */

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferWidth;

			}/* end for */

		}/* end if */
#endif /* ENABLE_LCD_SUPPORT */

	}/* end else if */
	
}/* end method placeGlyphOnBufferDynamic_A888 */

/* LLM_DYNAMIC_COLOR_VRAIBLE_MONO_GRAY */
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
	CLIENT_ASSERT( width <= fontInst.scaler->rowBytes * 8 );					\
	height = fontInst.scaler->height;									\
																		\
	X = X - originX;													\
	Y = Y - originY;													\
																		\
	if(X < 0)															\
	{																	\
		clipX = -X;														\
		X -= X;															\
	};/* end if */														\
																		\
	if(Y < 0)															\
	{																	\
		clipY = -Y;														\
		k += fontInst.scaler->rowBytes * clipY;							\
		Y -= Y;															\
	}/* end if */

void LLManager :: placeGlyphOnBufferDynamic_MONO(int32 X, int32 Y)
{
	/* LLM_DYNAMIC_COLOR_VRAIBLE_MONO_GRAY */ __meth_013__
#ifdef ENABLE_ALPHA_CHANNEL
	int k2 = Y * this->bufferWidth;
#endif/* ENABLE_ALPHA_CHANNEL */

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
					}/* end if */
#endif /* ENABLE_ALPHA_CHANNEL */
					((LLM_MEM_BUF_TYPE_MONO *)this->memoryBuffer)[k1 + ((X + x - clipX) >> 3)] |= 0x80 >> ((x + X) & 7);
				}/* end if */
			}/* end for */

			k += fontInst.scaler->rowBytes;
			k1 += this->bufferRowBytes;
#ifdef ENABLE_ALPHA_CHANNEL
			k2 += this->bufferWidth;
#endif /* ENABLE_ALPHA_CHANNEL */

		}/* end for */
	}/* end if */
}/* end method placeGlyphOnBufferDynamic_MONO */


void LLManager :: placeGlyphOnBufferDynamic_GRAY(int32 X, int32 Y)
{
	/* LLM_DYNAMIC_COLOR_VRAIBLE_MONO_GRAY */ __meth_013__

	k1 = Y * this->bufferWidth;

	if(fontInst.scaler->baseAddr != NULL)
	{
		if(/* LLM_IS_MONO_GLYPH */ __glb_cond_000__)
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
						}/* end if */
#endif /* ENABLE_ALPHA_CHANNEL */
						((LLM_MEM_BUF_TYPE_GRAY *)this->memoryBuffer)[k1 + (X + x - clipX)] = 0xFF;
					}/* end if */
				}/* end for */

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferRowBytes;

			}/* end for */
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
						}/* end if */
#endif /* ENABLE_ALPHA_CHANNEL */
					}/* end if */

				}/* end for */

				k += fontInst.scaler->rowBytes;
				k1 += this->bufferRowBytes;
			}/* end for */
		} /* end if */
	}/* end if */
}/* end method placeGlyphOnBufferDynamic_GRAY */

/*** End Color Drivers ***/
/* LLM_DYNAMIC_drawHLine_VARIABLE */
#define __meth_014__(__layout)																				\
	CLIENT_ASSERT( (startx + width - 1) < (uint16)this->logicalWidth);										\
	LLM_MEM_BUF_TYPE_##__layout * tempBuffer = (LLM_MEM_BUF_TYPE_##__layout *) this->memoryBuffer;			\
																											\
	yCoord = (uint16)(yCoord - this->originY);																\
																											\
	if((uint32)(startx + width) > (uint32)(this->originX + this->bufferWidth))								\
	{																										\
		width = (uint16)(this->originX + this->bufferWidth - startx);										\
	}/* end if */																							\
																											\
	if(startx < this->originX)																				\
	{																										\
		width = (uint16)(width - (this->originX - startx + 1));												\
		startx = 0;																							\
	}																										\
	else																									\
	{																										\
		startx = (uint16)(startx - this->originX);															\
	}/* end if */

#ifdef ENABLE_LINES_STYLES
/* LLM_DYNAMIC_drawHLine_drawStyleCondGlobal */
#define __meth_015__(__layout)		if(drawStyle == 0) {

/* LLM_DYNAMIC_drawHLine_drawStyleCond_0 */
#define __meth_016__(__layout)																				\
	}																										\
	else																									\
	{																										\
		while(buffer < endBuffer)																			\
		{																									\
			*buffer = (LLM_MEM_BUF_TYPE_##__layout )tempForeColor;											\
			buffer += 2;																					\
			/* Fill shadow underline */__meth_028(__layout)													\
		}/* end while */																					\
	}/* end else if */

/* LLM_DYNAMIC_drawHLine_drawStyleCond_1 */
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
			/* Fill alpha shadow underline buffer */__meth_034(__layout)									\
		}/* end while */																					\
	}/* end else if */

#else
/* LLM_DYNAMIC_drawHLine_drawStyleCondGlobal */
#define __meth_015__(__layout)
/* LLM_DYNAMIC_drawHLine_drawStyleCond_0 */
#define __meth_016__(__layout)
/* LLM_DYNAMIC_drawHLine_drawStyleCond_1 */
#define __meth_017__(__layout)
#endif /* ENABLE_LINES_STYLES */

/* LLM_DYNAMIC_drawHLine */
#define __meth_018__(__layout)																														\
	if(yCoord < this->bufferHeight)																													\
	{																																				\
		LLM_MEM_BUF_TYPE_##__layout *buffer    =  tempBuffer + yCoord * this->bufferWidth + startx;													\
		LLM_MEM_BUF_TYPE_##__layout *endBuffer =  buffer + width;																					\
		LLM_MEM_BUF_TYPE_##__layout tempForeColor;																									\
		/* Shadow Underline Variables */__meth_026(__layout)																						\
		/* Init shadows values and buffer */__meth_035(__layout)																					\
		if(this->colorFormat == LLMColorFormat_RGB)																									\
		{																																			\
			tempForeColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_RGB(__lcr, __lcg, __lcb);										\
		}																																			\
		else																																		\
		{																																			\
			tempForeColor = (LLM_MEM_BUF_TYPE_##__layout)LLM_GET_COLOR_##__layout##_BGR(__lcr, __lcg, __lcb);										\
		}																																			\
																																					\
		/* LLM_DYNAMIC_drawHLine_alphaCond_1 */ __meth_021__(__layout)																				\
																																					\
		/* LLM_DYNAMIC_drawHLine_drawStyleCondGlobal */ __meth_015__(__layout)																		\
																																					\
		while(buffer < endBuffer)																													\
		{																																			\
			*buffer = (LLM_MEM_BUF_TYPE_##__layout )tempForeColor;																					\
			buffer ++;																																\
			/* Fill Shadow underline */__meth_027(__layout)																							\
		}/* end while */																															\
																																					\
		/* LLM_DYNAMIC_drawHLine_drawStyleCond_0 */ __meth_016__(__layout)																			\
																																					\
		/* LLM_DYNAMIC_drawHLine_alphaCond_2 */ __meth_022__(__layout)																				\
	}/* end if */

#ifdef ENABLE_ALPHA_CHANNEL

#ifdef ENABLE_LCD_SUPPORT
/* LLM_DYNAMIC_drawHLine_init_subpixelAlphaPtr */
#define __meth_019__(__layout)																			\
	if(this->aliasMode == LLMSubPixelAlias)																\
	{																									\
		alphaPtr = this->alphaBuffer + 3*(yCoord * this->bufferWidth + startx);							\
	}																									\
	else

/* LLM_DYNAMIC_drawHLine_init_subpixelAlphaRender */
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
		}/* end while */																				\
	}																									\
	else

#else
/* LLM_DYNAMIC_drawHLine_init_subpixelAlphaPtr */
#define __meth_019__(__layout)
/* LLM_DYNAMIC_drawHLine_init_subpixelAlphaRender */
#define __meth__020__(__layout)
#endif /* ENABLE_LCD_SUPPORT */

/* LLM_DYNAMIC_drawHLine_alphaCond_1 */
#define __meth_021__(__layout)																			\
	if(this->alphaBuffer == NULL)																		\
	{

/* LLM_DYNAMIC_drawHLine_alphaCond_2 */
#define __meth_022__(__layout)																			\
	}																									\
    else																								\
    {																									\
		uint8 *alphaPtr;																				\
		/* LLM_DYNAMIC_drawHLine_init_subpixelAlphaPtr */ __meth_019__(__layout)						\
		{																								\
			alphaPtr = this->alphaBuffer + yCoord * this->bufferWidth + startx;							\
		}																								\
		/* alpha Shadow underline */__meth_032(__layout)												\
																										\
		/* LLM_DYNAMIC_drawHLine_drawStyleCondGlobal */ __meth_015__(__layout)							\
																										\
		/* LLM_DYNAMIC_drawHLine_init_subpixelAlphaRender */ __meth__020__(__layout)					\
		{																								\
			while(buffer < endBuffer)																	\
			{																							\
				*buffer = (LLM_MEM_BUF_TYPE_##__layout )tempForeColor;									\
				buffer ++;																				\
				*alphaPtr = 0xFF;																		\
				alphaPtr++;																				\
				/* Fill alphs shadow underline buffer */__meth_033(__layout)							\
			}/* end while */																			\
		}																								\
																										\
		/* LLM_DYNAMIC_drawHLine_drawStyleCond_1 */ __meth_017__(__layout)								\
																										\
	}/* end else if */

#else

/* LLM_DYNAMIC_drawHLine_alphaCond_1 */
#define __meth_021__(__layout)
/* LLM_DYNAMIC_drawHLine_alphaCond_2 */
#define __meth_022__(__layout)

#endif /* ENABLE_ALPHA_CHANNEL */

#ifndef ENABLE_LINES_STYLES
/* LLMDefineLLMDrawHLine */
#define __meth_023__(__layout)																			\
	void																								\
	LLManager::drawHLineDynamic_##__layout (uint16 yCoord, uint16 startx, uint16 width, uint8 __lcr, uint8 __lcg, uint8 __lcb)
#else
/* LLMDefineLLMDrawHLine */
#define __meth_023__(__layout)																			\
	void																								\
	LLManager::drawHLineDynamic_##__layout (uint16 yCoord, uint16 startx, uint16 width, uint8 __lcr, uint8 __lcg, uint8 __lcb, int drawStyle)
#endif /* ENABLE_LINES_STYLES */

/* DEFINE_LLM_DRAWHLINE */
#define __meth_024__(__layout)																		\
__meth_023__(__layout)																				\
{																									\
	/* Lokesh: #0002401 fix */																		\
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))		\
	{																								\
		/* LLM_DYNAMIC_drawHLine_VARIABLE */ __meth_014__(__layout)									\
		/* LLM_DYNAMIC_drawHLine */ __meth_018__(__layout)											\
	}/* end if */																					\
}/* end method drawHLineDynamic_##layout */


/* The various drivers for different color format one by one */
/* DEFINE_LLM_DRAWHLINE */ __meth_024__(888)
/* DEFINE_LLM_DRAWHLINE */ __meth_024__(666)
/* DEFINE_LLM_DRAWHLINE */ __meth_024__(565)
/* DEFINE_LLM_DRAWHLINE */ __meth_024__(555)
/* DEFINE_LLM_DRAWHLINE */ __meth_024__(332)
/* DEFINE_LLM_DRAWHLINE */ __meth_024__(323)
/* DEFINE_LLM_DRAWHLINE */ __meth_024__(233)

/* LLMDefineLLMDrawHLine */ __meth_023__(A888)
{
	/* Lokesh: #0002401 fix */
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))
	{
		
		/* LLM_DYNAMIC_drawHLine_VARIABLE */ __meth_014__(A888)
#ifdef ENABLE_T2K_TV_EFFECTS
		LLM_MEM_BUF_TYPE shadowColor;
		int32 shadowDX = 0;
		register LLM_MEM_BUF_TYPE bufCol = 0;
		LLM_MEM_BUF_TYPE *shadowBuffer = NULL;
#endif /* ENABLE_T2K_TV_EFFECTS */
			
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
			}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
				
			if(this->colorFormat == LLMColorFormat_RGB)
			{
				tempForeColor = (LLM_MEM_BUF_TYPE_A888)LLM_GET_COLOR_A888_ARGB(0xFF, __lcr, __lcg, __lcb);
#ifdef ENABLE_T2K_TV_EFFECTS
				shadowColor = (LLM_MEM_BUF_TYPE_A888)LLM_GET_COLOR_A888_ARGB(0xFF, this->shadowR, this->shadowG, this->shadowB);
#endif /* ENABLE_T2K_TV_EFFECTS */
			}
			else
			{
				tempForeColor = (LLM_MEM_BUF_TYPE_A888)LLM_GET_COLOR_A888_ABGR(0xFF, __lcr, __lcg, __lcb);
#ifdef ENABLE_T2K_TV_EFFECTS
				shadowColor = (LLM_MEM_BUF_TYPE_A888)LLM_GET_COLOR_A888_ABGR(0xFF, this->shadowR, this->shadowG, this->shadowB);
#endif /* ENABLE_T2K_TV_EFFECTS */
			}/* end else if */
		
#ifdef ENABLE_LINES_STYLES	
			if(drawStyle == 0)
#endif /* ENABLE_LINES_STYLES */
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
					}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
				}/* end while */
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
					}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
				}/* end while */
			}/* end else if */
#endif /* ENABLE_LINES_STYLES */
		}/* end if */
	}/* end if */
}/* end method drawHLineDynamic_A888 */

/* LLMDefineLLMDrawHLine */ __meth_023__(MONO)
{
	UNUSED(__lcr);
	UNUSED(__lcg);
	UNUSED(__lcb);
	/* Lokesh: #0002401 fix */
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))
	{

		/* LLM_DYNAMIC_drawHLine_VARIABLE */ __meth_014__(MONO)

		if(yCoord < this->bufferHeight)
		{
			LLM_MEM_BUF_TYPE_MONO * buffer = tempBuffer + yCoord * this->bufferRowBytes;
			uint16 endx = (uint16)(startx + width);

#ifdef ENABLE_ALPHA_CHANNEL
			if(this->alphaBuffer == NULL)
			{
#endif /* ENABLE_ALPHA_CHANNEL */
#ifdef ENABLE_LINES_STYLES
				if(drawStyle == 0)
#endif /* ENABLE_LINES_STYLES */
				{
					while(startx < endx )
					{
						buffer[startx >> 3] |= (0x80 >> (startx & 7));
						startx ++;
					}/* end while */
				}
#ifdef ENABLE_LINES_STYLES
				else
				{
					while(startx < endx )
					{
						buffer[startx >> 3] |= (0x80 >> (startx & 7));
						startx += 2;
					}/* end while */
				}/* end else if */
#endif /* ENABLE_LINES_STYLES */
#ifdef ENABLE_ALPHA_CHANNEL
			}
			else
			{
				uint8 *alphaPtr = this->alphaBuffer + yCoord * this->bufferWidth + startx;
				
#ifdef ENABLE_LINES_STYLES
				if(drawStyle == 0)
#endif /* ENABLE_LINES_STYLES */
				{
					while(startx < endx )
					{
						buffer[startx >> 3] |= (0x80 >> (startx & 7));
						startx ++;
						/* set the alpha channel here */
						*alphaPtr = 0xFF;
						alphaPtr++;
					}/* end while */
				}
#ifdef ENABLE_LINES_STYLES
				else
				{
					while(startx < endx )
					{
						buffer[startx >> 3] |= (0x80 >> (startx & 7));
						startx += 2;
						/* set the alpha channel here */
						*alphaPtr = 0xFF;
						alphaPtr += 2;
					}/* end while */
				}/* end else if */
#endif /* ENABLE_LINES_STYLES */
			}/* end else if */
#endif /* ENABLE_ALPHA_CHANNEL */

		}/* end else */
	}/* end else if */
}/* end method drawHLineDynamic_MONO */


/* LLMDefineLLMDrawHLine */ __meth_023__(GRAY)
{
	UNUSED(__lcr);
	UNUSED(__lcg);
	UNUSED(__lcb);	
	/* Lokesh: #0002401 fix */
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))
	{
		/* LLM_DYNAMIC_drawHLine_VARIABLE */ __meth_014__(GRAY)

		if(yCoord < this->bufferHeight)
		{
			LLM_MEM_BUF_TYPE_GRAY * buffer   = tempBuffer + yCoord * this->bufferRowBytes + startx;
			LLM_MEM_BUF_TYPE_GRAY *endBuffer =  buffer + width;
			
#ifdef ENABLE_ALPHA_CHANNEL
			if(this->alphaBuffer == NULL)
			{
#endif /* ENABLE_ALPHA_CHANNEL */
#ifdef ENABLE_LINES_STYLES
				if(drawStyle == 0)
#endif /* ENABLE_LINES_STYLES */
				{
					while(buffer < endBuffer)
					{
						*buffer = 0xFF;
						buffer ++;
					}/* end while */
				}
#ifdef ENABLE_LINES_STYLES
				else
				{
					while(buffer < endBuffer)
					{
						*buffer = 0xFF;
						buffer += 2;
					}/* end while */
				}/* end else if */
#endif /* ENABLE_LINES_STYLES */
#ifdef ENABLE_ALPHA_CHANNEL
			}
			else
			{
				uint8 *alphaPtr = this->alphaBuffer + yCoord * this->bufferWidth + startx;
				
#ifdef ENABLE_LINES_STYLES
				if(drawStyle == 0)
#endif /* ENABLE_LINES_STYLES */
				{
					while(buffer < endBuffer)
					{
						*buffer = 0xFF;
						buffer ++;
						/* set the alpha channel here */
						*alphaPtr = 0xFF;
						alphaPtr++;
					}/* end while */
				}
#ifdef ENABLE_LINES_STYLES
				else
				{
					while(buffer < endBuffer)
					{
						*buffer = 0xFF;
						buffer += 2;
						/* set the alpha channel here */
						*alphaPtr = 0xFF;
						alphaPtr += 2;
					}/* end while */
				}/* end else if */
#endif /* ENABLE_LINES_STYLES */
			}/* end else if */
#endif /* ENABLE_ALPHA_CHANNEL */
		}/* end if */
	}/* end if */
}/* end method drawHLineDynamic_GRAY */

#endif

#ifndef ENABLE_DYNAMIC_COLOR
void
LLManager:: drawHLine(uint16 yCoord, uint16 startx, uint16 width, uint8 lineColorR, uint8 lineColorG, uint8 lineColorB, int drawStyle)
{
	/* Lokesh: #0002401: Make sure we really need to render the lines */
	if((startx < (this->originX + this->bufferWidth)) && ((startX + width) > this->originX))
	{
#ifndef LLM_NO_COLOR_LCD_FILTERS
		LLM_MEM_BUF_TYPE lineColor = LLM_GET_COLOR(lineColorR, lineColorG, lineColorB);

#ifdef ENABLE_T2K_TV_EFFECTS
		LLM_MEM_BUF_TYPE shadowColor = LLM_GET_COLOR(this->shadowR, this->shadowG, this->shadowB);
		int32 shadowDX = 0;
		LLM_MEM_BUF_TYPE *shadowBuffer = NULL;
		register LLM_MEM_BUF_TYPE bufCol = 0;
#endif /* ENABLE_T2K_TV_EFFECTS */

#else
		UNUSED(lineColorR);
		UNUSED(lineColorG);
		UNUSED(lineColorB);
#endif /* LLM_NO_COLOR_LCD_FILTERS */
		
		CLIENT_ASSERT( (startx + width - 1) < (uint16)this->logicalWidth);
		
		yCoord = (uint16)(yCoord - this->originY);
		
		/* Lokesh:#2226:Limit the width if that exceeds the limits */
		if((uint32)(startx + width) > (uint32)(this->originX + this->bufferWidth))
		{
			width = (uint16)(this->originX + this->bufferWidth - startx);
		}/* end if */

		/* Trim down the line if its above/beyond the renderable area */
		if(startx < this->originX)
		{
			width = (uint16)(width - (this->originX - startx + 1));
			startx = 0;
		}
		else
		{
			startx = (uint16)(startx - this->originX);
		}/* end if */

		if(yCoord < this->bufferHeight)
		{
#ifdef LLM_COLOR_FORMAT_MONO
			
			LLM_MEM_BUF_TYPE * buffer = this->memoryBuffer + yCoord * this->bufferRowBytes;
			uint16 endx = (uint16)(startx + width);
			
			/* shld be optimized by byte assignemnet. Left for the future */
			if(drawStyle == 0)
			{
				while(startx < endx )
				{
					buffer[startx >> 3] |= (0x80 >> (startx & 7));
					startx ++;
				}/* end while */
			}
			else
			{
				while(startx < endx )
				{
					buffer[startx >> 3] |= (0x80 >> (startx & 7));
					startx += 2;
				}/* end while */
			}/* end else if */
			
#elif defined (LLM_COLOR_FORMAT_GRAY)
			LLM_MEM_BUF_TYPE * buffer = this->memoryBuffer + yCoord * this->bufferRowBytes + startx;
			LLM_MEM_BUF_TYPE *endBuffer = buffer + width;
			
			if(drawStyle == 0)
			{
				while(buffer < endBuffer)
				{
					*buffer = 0xFF;
					buffer ++;
				}/* end while */
			}
			else
			{
				while(buffer < endBuffer)
				{
					*buffer = 0xFF;
					buffer += 2;
				}/* end while */				
			}/* end if */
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
			}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
			
#ifdef ENABLE_ALPHA_CHANNEL
			if(this->alphaBuffer == NULL)
			{
#endif /* ENABLE_ALPHA_CHANNEL */
				
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
				lineColor = lineColor | 0xFF000000;
#ifdef ENABLE_T2K_TV_EFFECTS
				shadowColor = shadowColor | 0xFF000000;
#endif /* ENABLE_T2K_TV_EFFECTS */
#endif /* LLM_COLOR_LAYOUT_A8R8G8B8 */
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
						}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
					}/* end while */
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
						}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
					}/* end while */
				}/* end else if */				
#ifdef LLM_COLOR_LAYOUT_A8R8G8B8
				lineColor = lineColor & 0x00FFFFFF;
#ifdef ENABLE_T2K_TV_EFFECTS
				shadowColor = shadowColor & 0x00FFFFFF;
#endif /* ENABLE_T2K_TV_EFFECTS */
#endif /* LLM_COLOR_LAYOUT_A8R8G8B8 */
				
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
#endif /* ENABLE_T2K_TV_EFFECTS */
					if(drawStyle == 0)
					{				
						while(buffer < endBuffer)
						{
							*buffer = lineColor;
							buffer ++;
							/* set the alpha channel here */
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
								/* set the alpha channel here */
								*shadowAlphaPtr++ = 0xFF;
								*shadowAlphaPtr++ = 0xFF;
								*shadowAlphaPtr++ = 0xFF;
							}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
						}/* end while */
					}
					else
					{
						while(buffer < endBuffer)
						{
							*buffer = lineColor;
							buffer += 2;
							/* set the alpha channel here */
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
								/* set the alpha channel here */
								*shadowAlphaPtr++ = 0xFF;
								*shadowAlphaPtr++ = 0xFF;
								*shadowAlphaPtr++ = 0xFF;
								shadowAlphaPtr += 3;
							}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
						}/* end while */
					}/* end else if */
				}
				else
#endif /* ENABLE_LCD_SUPPORT */
				{
					uint8 *alphaPtr = this->alphaBuffer + yCoord * this->bufferWidth + startx;
#ifdef ENABLE_T2K_TV_EFFECTS
					uint8 *shadowAlphaPtr = alphaPtr + this->bufferWidth + shadowDX;
#endif /* ENABLE_T2K_TV_EFFECTS */
					if(drawStyle == 0)
					{				
						while(buffer < endBuffer)
						{
							*buffer = lineColor;
							buffer ++;
							/* set the alpha channel here */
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
								/* set the alpha channel here */
								*shadowAlphaPtr = 0xFF;
								shadowAlphaPtr++;
							}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
						}/* end while */
					}
					else
					{
						while(buffer < endBuffer)
						{
							*buffer = lineColor;
							buffer += 2;
							/* set the alpha channel here */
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
								/* set the alpha channel here */
								*shadowAlphaPtr = 0xFF;
								shadowAlphaPtr += 2;
							}/* end if */
#endif /* ENABLE_T2K_TV_EFFECTS */
						}/* end while */
					}/* end else if */
				}/* end else if */
			}/* end else if */
#endif /* ENABLE_ALPHA_CHANNEL */
#endif /* LLM_COLOR_FORMAT_MONO */
			
		}/* end if */
	}/* end if */
}/* end method drawHLine */
#endif /* ENABLE_DYNAMIC_COLOR */


#ifdef ENABLE_DYNAMIC_COLOR
/* DECLARE_LLM_CLEARAREA_DYNAMIC */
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
		}/* end for*/ 																							\
		k += this->bufferWidth;																					\
	}																											\
}/* end method ClearArea_##__layout */

/* DECLARE_LLM_CLEARAREA_DYNAMIC */ __meth_025__(888)
/* DECLARE_LLM_CLEARAREA_DYNAMIC */ __meth_025__(666)
/* DECLARE_LLM_CLEARAREA_DYNAMIC */ __meth_025__(565)
/* DECLARE_LLM_CLEARAREA_DYNAMIC */ __meth_025__(555)
/* DECLARE_LLM_CLEARAREA_DYNAMIC */ __meth_025__(332)
/* DECLARE_LLM_CLEARAREA_DYNAMIC */ __meth_025__(323)
/* DECLARE_LLM_CLEARAREA_DYNAMIC */ __meth_025__(233)
/* DECLARE_LLM_CLEARAREA_DYNAMIC */ __meth_025__(A888)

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
}/* end method ClearArea_MONO */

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
}/* end method ClearArea_GRAY */

#endif /* ENABLE_DYNAMIC_COLOR */

/*********************** R E V I S I O N   H I S T O R Y **********************
 * 
 *    $Header: /home/archive/Panorama/layout/LLManager/src/LLMColor.cpp,v 1.27 2010-06-29 08:16:54 himanshu Exp $
 *
 *    $Log: LLMColor.cpp,v $
 *    Revision 1.27  2010-06-29 08:16:54  himanshu
 *    Adding new features and fixes issue for TI.
 *
 *    Revision 1.26  2010/06/01 06:51:03  himanshu
 *    Adding support for Underline Shadow.
 *
 *    Revision 1.25  2010/05/04 14:42:12  himanshu
 *    Adding code for performance improvement.
 *
 *    Revision 1.24  2010/03/03 11:24:40  pmaheshwari
 *    Changes for delta layout feature.
 *
 *    Revision 1.23  2009/03/31 12:42:27  ljoshi
 *    Changes for T2K_BLACK_VALUE
 *
 *    Revision 1.22  2008/12/12 04:52:35  himanshu
 *    Mantis Bug Fixing.
 *
 *    Revision 1.21  2008/08/25 13:58:02  ljoshi
 *    Color fixes.
 *
 *    Revision 1.20  2008/07/08 04:02:33  ljoshi
 *    Adding macros for Library functions.
 *
 *    Revision 1.19  2008/07/03 03:47:55  ljoshi
 *    Adding support for user defined line color support under macro ENABLE_LINE_COLOR.
 *
 *    Revision 1.18  2008/01/28 06:19:16  ljoshi
 *    Fixing various warnings and errors.
 *
 *    Revision 1.17  2008/01/24 09:27:25  ljoshi
 *    Error fix for subpixel rendering.
 *
 *    Revision 1.16  2008/01/23 07:00:32  ljoshi
 *    Warnings fix.
 *
 *    Revision 1.15  2008/01/23 06:27:44  ljoshi
 *    Adding support for Alpha in SubPixel Mode, render HLine.
 *
 *    Revision 1.14  2008/01/22 14:06:35  ljoshi
 *    Adding support for Alpha in SubPixel Mode.
 *
 *    Revision 1.13  2007/11/28 14:37:07  ljoshi
 *    Ritesh:Changes done for enabling dynamic color support in iterator mode.Moved the glypiter and glyphobj codes under the macro ENABLE_GLYPH_ITERATOR and ENABLE_GLYPH_OBJ respectively.
 *
 *    Revision 1.12  2007/10/15 05:38:52  ljoshi
 *    Adding support for GASP
 *
 *    Revision 1.11  2007/10/13 04:58:34  ljoshi
 *    Adding support for GASP
 *
 *    Revision 1.10  2007/09/13 09:18:14  ljoshi
 *    Adding support to make LLConfig.h file name configurable.
 *
 *    Revision 1.9  2007/09/13 06:40:10  ljoshi
 *    Adding support for configurable header names.
 *
 *    Revision 1.8  2007/09/10 10:21:51  ljoshi
 *    Adding new line to end of file.
 *
 *    Revision 1.7  2007/07/19 09:50:45  ljoshi
 *    Fixing the code when extra line styles is off. Optimising the code length.
 *
 *    Revision 1.6  2007/07/19 07:18:17  ljoshi
 *    Extending support for dotted line in dynamic colors
 *
 *    Revision 1.5  2007/07/19 04:36:00  ljoshi
 *    Lokesh/Himanshu: Adding support for dotted line
 *
 *    Revision 1.4  2007/07/04 14:49:57  ljoshi
 *    Moving color macros to common place.
 *
 *    Revision 1.3  2007/06/29 10:07:50  ljoshi
 *    Moving draLine to this file plus mantis fix for Ritesh:#2226
 *
 *    Revision 1.2  2007/06/28 04:36:01  ljoshi
 *    Fix for mantis: #0002401
 *
 *    Revision 1.1  2007/06/18 12:37:30  ljoshi
 *    Seprating color code in LLMColor.cpp
 *
 *
 *
******************************************************************************/
