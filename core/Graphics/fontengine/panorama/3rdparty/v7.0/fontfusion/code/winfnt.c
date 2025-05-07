/*
	$Header: /home/archive/FontFusion/FontFusion/core/winfnt.c,v 1.10 2012/01/19 21:11:59 sflynn Exp $

 * winfnt.c
 * Font Fusion Copyright (c) 2007-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Ritesh Singh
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

#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif 

#include FF_SYSHEAD_HEADER
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_TRUETYPE_HEADER
#include FF_T2K_HEADER

#ifdef ENABLE_WINFNT

#ifdef ENABLE_SBITS_TRANSFORM
extern void transformSbits( tsiMemObject *mem, sbitGlypInfoData *gInfo, int8 xFracPenDelta,
							int8 yFracPenDelta, T2K_TRANS_MATRIX *trans, uint8 greyScaleLevel, uint16 cmd );
#else
extern void ScaleBits( tsiMemObject *mem, sbitGlypInfoData *bits, uint8 greyScaleLevel, uint16 cmd );
#endif 






static void loadWinFntHeader(winFntClass *winFntPtr);


int16 ReadLittleInt16(InputStream * in)
{
	int16 num = ReadInt16(in);
	int16 num1 = (int16)((num>>8) & 0x00ff);

	return (int16)(num1 | ((num << 8)&0xff00));

}


int32 ReadLittleInt32(InputStream * in)
{
	int32 num = ReadInt32(in);
	int32 num1 = (int32)((num >> 24) & 0x000000ff);
	num1 |= (int32)(((num >> 16) & 0x000000ff) << 8);
	num1 |= (int32)(((num >> 8) & 0x000000ff) << 16);
	num1 |= (int32)(((num) & 0x000000ff) << 24);

	return num1;

}

uint32 Seek_WinFntFontFile(InputStream *in, int32 fontNum, uint16 *isFonFile, uint16 * numFonts)
{
	uint32 neoffset, recoffset, recend, currPos;
	int shiftSize = 0;
	uint16 fontCount = 0;

	Seek_InputStream( in, 30 * sizeof(uint16) );
	
	neoffset = ReadLittleInt32(in);
	
	if(neoffset < in->maxPos)
	{
		Seek_InputStream( in, neoffset );

		if( ReadLittleInt16(in) == FON_NE_MAGIC ) 
		{
			*isFonFile = 1;
			Seek_InputStream( in,  Tell_InputStream(in) + 34 );

			recoffset = neoffset + ReadLittleInt16(in);
			recend = neoffset + ReadLittleInt16(in);

			Seek_InputStream( in, recoffset);
			shiftSize = ReadLittleInt16(in);

			currPos = recoffset + sizeof(int16);
			while ( currPos < recend ) 
			{
				uint16 id;
				uint16 count;

				id = ReadLittleInt16(in);
				if (!id)
					break;

				count = ReadLittleInt16(in);
				if ( id == ID_NUM_OF_FONTS ) 
				{
					
					if(count <= fontNum)
					{
						return 0;
					}

					fontCount = count;
					(*numFonts) = count;
					ReadLittleInt32(in);
					break;
				}

				currPos += (sizeof(int16) + sizeof(int16) + 4 + (count * 12));
				Seek_InputStream( in, currPos);
			}	

			neoffset = currPos;
			while(fontNum)
			{
				Seek_InputStream( in, Tell_InputStream(in) + 12);
				fontNum--;
			}

			
			return (ReadLittleInt16(in)<<(shiftSize));
		}
	}

	*isFonFile = 0;
	return 0;
}


static void loadWinFntHeader(winFntClass *winFntPtr)
{
	uint32 temp;

	InputStream *in = winFntPtr->in;
	Seek_InputStream(in, 0);

	
	winFntPtr->version = (uint16)ReadLittleInt16(in);;
	winFntPtr->copyRightOffset = 0x6; 
	Seek_InputStream(in, 68);

	
	temp = (uint32)ReadLittleInt32(in);
	winFntPtr->pointSize		= (uint16)(temp & 0xffff);
	winFntPtr->yRes				= (uint16)((temp >> 16) & 0xffff);

	
	temp = (uint32)ReadLittleInt32(in);
	winFntPtr->xRes				= (uint16)(temp & 0xffff);
	winFntPtr->ascent			= (uint16)((temp >> 16) & 0xffff);

	
	temp = (uint32)ReadLittleInt32(in);
	winFntPtr->internalLeading = (uint16)(temp & 0xffff);
	winFntPtr->externalLeading = (uint16)((temp >> 16) & 0xffff);

	winFntPtr->style = 0;

	
	if(ReadUnsignedByteMacro(in) == 1)
	{
		winFntPtr->style |= 0x1;
	}

	
	if(ReadUnsignedByteMacro(in) == 1)
	{
		winFntPtr->style |= 0x2;
	}

	if(ReadUnsignedByteMacro(in) == 1)
	{
		winFntPtr->style |= 0x4;
	}

	
	winFntPtr->weight	= (uint16)ReadLittleInt16(in);
	winFntPtr->charset	= (uint8)ReadUnsignedByteMacro(in);

	
	temp = (uint32)ReadLittleInt32(in);
	winFntPtr->width	= (uint16)(temp & 0xffff);
	winFntPtr->height	= (uint16)((temp >> 16) & 0xffff);

	
	if (winFntPtr->ascent == 0)
		winFntPtr->ascent = winFntPtr->height;

	
	winFntPtr->pitchfamily = (uint8)ReadUnsignedByteMacro(in);

	
	temp = (uint32)ReadLittleInt32(in);
	winFntPtr->avgWidth = (uint16)(temp & 0xffff);
	winFntPtr->maxWidth = (uint16)((temp >> 16) & 0xffff);

	
	temp = (uint32)ReadLittleInt32(in);
	winFntPtr->firstCharCode	= (uint8)(temp &0xff);
	winFntPtr->lastCharCode		= (uint8)((temp >> 8) & 0xff);
	winFntPtr->defCharCode		= (uint8)((temp >> 16) &0xff);
	winFntPtr->breakCharCode	= (uint8)((temp >> 24) &0xff);

	winFntPtr->widthBytes		= (uint16)ReadLittleInt16(in);

	
	winFntPtr->deviceOffset		= (uint32)ReadLittleInt32(in); 

	winFntPtr->faceOffset		= (uint32)ReadLittleInt32(in);
	winFntPtr->bitsPointer		= (uint32)ReadLittleInt32(in);
	winFntPtr->bitsOffset		= (uint32)ReadLittleInt32(in);
	
	ReadUnsignedByteMacro(in);

	winFntPtr->requestedBitDepth = 0;
	winFntPtr->bitsPerPixel = 0;
	winFntPtr->flags = 0;

#ifdef WINFNT_DEBUG
	fprintf(stdout, "ptSize: %3d\tresolution: %4dx%4d\n", winFntPtr->pointSize, winFntPtr->xRes, winFntPtr->yRes);
	fprintf(stdout, "Height: %3d\tAscent: %3d\n", winFntPtr->height, winFntPtr->ascent);
#endif

	if(winFntPtr->version == 0x0300)
	{
		winFntPtr->flags = (uint32)ReadLittleInt32(in);

#ifdef ENABLE_GRAY_SUPPORT
		if(winFntPtr->flags & 0x10)
		{
			
			winFntPtr->bitsPerPixel = 0;
		}
		else if(winFntPtr->flags & 0x20)
		{
			winFntPtr->bitsPerPixel = 4;
		}
		else if(winFntPtr->flags & 0x40)
		{
			winFntPtr->bitsPerPixel = 8;
		}
		else if(winFntPtr->flags & 0x80)
		{
			winFntPtr->bitsPerPixel = 32;
		} 
#endif 

		



		temp = (uint32)ReadLittleInt32(in);
		winFntPtr->aSpace = (uint16)(temp & 0xffff);
		winFntPtr->bSpace = (uint16)((temp >> 16) & 0xffff);
		winFntPtr->cSpace = (uint16)ReadLittleInt16(in);
		winFntPtr->colorOffset = (uint32)ReadLittleInt32(in);

		Seek_InputStream(in, (uint32)(Tell_InputStream(in) + 16));
	} 
	
	winFntPtr->CharTableOffset = (uint32)Tell_InputStream(in);
	winFntPtr->origIn = NULL;
} 


winFntClass *tsi_NewWinFntClass( tsiMemObject *mem, InputStream *in )
{
	winFntClass *winFntPtr = NULL;
	winFntPtr = ( winFntClass* )tsi_AllocMem ( mem, sizeof( winFntClass ));
	if(winFntPtr != NULL)
	{
		winFntPtr->in = in;
		winFntPtr->mem = mem;

		loadWinFntHeader(winFntPtr);
	}

	return winFntPtr;
}


int tsi_winFntGetSbits ( void *p, int32 aCode, uint8 greyScaleLevel, uint16 cmd
#ifdef ENABLE_SBITS_TRANSFORM
				  , int8 xFracPenDelta, int8 yFracPenDelta
#endif 
				  )
{
	T2K* scaler = (T2K*)p;
	winFntClass *winFntPtr = scaler->font->winFnt;
	sbitGlypInfoData gInfo;
	register int32 x, y, z, k, l;
	register uint8 *baseAddr;
	register uint32 N = 0;
	uint32 bitmapOffset = 0;
	int scaleTheBit = false;

#ifdef ENABLE_SBITS_TRANSFORM
	T2K_TRANS_MATRIX sBitstrans;
	sBitstrans.t00 = scaler->t00;
	sBitstrans.t01 = scaler->t01;
	sBitstrans.t10 = scaler->t10;
	sBitstrans.t11 = scaler->t11;
#endif 

#ifdef ENABLE_GRAY_SUPPORT
	if ((winFntPtr->version == 0x0200) ||
		(winFntPtr->version == 0x0300) ||
		((winFntPtr->flags & 0x0010) ||	
		 (winFntPtr->flags & 0x0020) ||	
		 (winFntPtr->flags & 0x0040))	
		)
#endif 
	{
		if (greyScaleLevel == 0)
			scaler->bitDepth = 1;
		else
			if (scaler->bitRange255)
				scaler->bitDepth = 8;
			else
				scaler->bitDepth = 7;
	} 

	if (((winFntPtr->requestedBitDepth != winFntPtr->bitsPerPixel) )
#ifdef ENABLE_SBITS_TRANSFORM

#ifdef ENABLE_EXTENDED_LCD_OPTION
		
#ifdef ENABLE_GRAY_SUPPORT
		|| ((winFntPtr->bitsPerPixel > 8) && 
		(cmd & (EXT_HOR_RGB | EXT_HOR_BGR | EXT_VER_RGB | EXT_VER_BGR)) != 0)
#endif 
#endif 

#else
		
		|| (!scaler->is_Identity)
		
#ifdef ENABLE_GRAY_SUPPORT
		|| ((winFntPtr->bitsPerPixel > 8) && 
		(scaler->xPixelsPerEm != winFntPtr->newPpemX || scaler->yPixelsPerEm != winFntPtr->newPpemY ))
#endif 

#endif 
		) 
	{
		
#ifdef ENABLE_COMMON_DEFGLYPH
		if( scaler->theCache != NULL )
		{
			scaler->glyphIndex = 0;
			scaler->defGlyfFoundInCache = (void*)scaler->searchDefGlyf((void*)scaler->theCache, cmd);
		} 
#endif
		return 1;
	}

	if ( cmd & T2K_CODE_IS_GINDEX ) 
	{
		CLIENT_ASSERT(aCode <= scaler->font->numGlyphs);
		x = (int32)aCode;
	}
	else
	{
		x = (int32)tsi_WinFntGetGlyphIndex(winFntPtr, (uint16)aCode );
#ifdef ENABLE_COMMON_DEFGLYPH
		if(!(x) && (scaler->theCache != NULL))
		{
			scaler->defGlyfFoundInCache = (void*)scaler->searchDefGlyf((void*)scaler->theCache, cmd);
			if(scaler->defGlyfFoundInCache != NULL)
			{
				
				scaler->glyphIndex = (uint16)x;
				return 1;
			} 
		} 
#endif 
	}

	
	scaler->glyphIndex = (uint16)x;

	if(scaler->glyphIndex != 0)
	{
		if(winFntPtr->version == 0x200)
		{
			Seek_InputStream(winFntPtr->in, winFntPtr->CharTableOffset + (2+2)*(x - 1));
			scaler->width = ReadLittleInt16(winFntPtr->in);
			bitmapOffset = ReadLittleInt16(winFntPtr->in);
		}
		else
		{
			Seek_InputStream(winFntPtr->in, winFntPtr->CharTableOffset + (2+4)*(x - 1));
			scaler->width = ReadLittleInt16(winFntPtr->in);
			bitmapOffset = ReadLittleInt32(winFntPtr->in);
		} 
	}
	else
	{
		
		if(winFntPtr->version == 0x200)
		{
			Seek_InputStream(winFntPtr->in, winFntPtr->CharTableOffset + (2+2)*(winFntPtr->firstCharCode + winFntPtr->defCharCode));
			scaler->width = ReadLittleInt16(winFntPtr->in);
			bitmapOffset = ReadLittleInt16(winFntPtr->in);
		}
		else
		{
			Seek_InputStream(winFntPtr->in, winFntPtr->CharTableOffset + (2+4)*(winFntPtr->firstCharCode + winFntPtr->defCharCode));
			scaler->width = ReadLittleInt16(winFntPtr->in);
			bitmapOffset = ReadLittleInt32(winFntPtr->in);
		}
	} 

	scaler->height = winFntPtr->height;

#ifdef WINFNT_DEBUG
	fprintf(stdout, "GlyphID: %3d\tWidth: %3d\tHeight: %3d\n", scaler->glyphIndex, scaler->width, scaler->height);
#endif

	if((scaler->width != 0) && (scaler->height != 0))
	{
		if (
#ifdef ENABLE_EXTENDED_LCD_OPTION
			((cmd & (EXT_HOR_RGB | EXT_HOR_BGR | EXT_VER_RGB | EXT_VER_BGR)) != 0) ||
#endif
			((scaler->xPixelsPerEm != winFntPtr->newPpemX) || (scaler->yPixelsPerEm != winFntPtr->newPpemY) )
#if defined(ENABLE_SBITS_TRANSFORM)
			|| !scaler->is_Identity
#else
			&& ((scaler->is_Identity) && (winFntPtr->bitsPerPixel <= 8))
#endif
			)
		{
		
			scaleTheBit = true;
		} 

		if ( ( winFntPtr->bitsPerPixel <= 8 ) && (greyScaleLevel == BLACK_AND_WHITE_BITMAP)  )
		{
#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
			scaler->rowBytes = (uint32)(((scaler->width + 31) >> 5) << 2 );
#else
			scaler->rowBytes = ((scaler->width + 7) >> 3);
#endif 
			N =  scaler->rowBytes * scaler->height;
		}
		else if ( ( winFntPtr->bitsPerPixel <= 8 ) && (greyScaleLevel != BLACK_AND_WHITE_BITMAP) )
		{

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
			scaler->rowBytes = (uint32)((scaler->width + 3) & ~0x03);
#else
			scaler->rowBytes = (uint32)scaler->width;
#endif 
			N = scaler->rowBytes * scaler->height;
		}
#ifdef ENABLE_GRAY_SUPPORT
		else
		{
			scaler->rowBytes = (uint32)(scaler->width << 2);
			N = scaler->rowBytes * scaler->height;
		} 
#endif 
	}

	
	baseAddr = NULL;
	scaler->internal_baseAddr = false;
	if ( !(cmd & T2K_SKIP_SCAN_BM) )
	{
		if( (scaler->GetCacheMemory != NULL) && 
			(scaler->okForBitCreationToTalkToCache) &&
			(!scaleTheBit))
		{
			baseAddr = (uint8*) scaler->GetCacheMemory(scaler->theCache, N);

			if ( winFntPtr->bitsPerPixel <= 8 )
			{
				scaler->baseAddr = baseAddr;
			}
#ifdef ENABLE_GRAY_SUPPORT
			else
			{
				scaler->baseARGB = (uint32*)baseAddr;
			} 
#endif 
		} 

		if( baseAddr == NULL )
		{
			baseAddr = (uint8*)tsi_AllocMem(scaler->mem, N);

			if( winFntPtr->bitsPerPixel <= 8 )
			{
				scaler->internal_baseAddr = true;
				scaler->baseAddr = baseAddr;
			}
#ifdef ENABLE_GRAY_SUPPORT
			else
			{
				scaler->internal_baseARGB = true;
				scaler->baseARGB = (uint32*)baseAddr;
			} 
#endif 
		} 

		CLIENT_MEMSET(baseAddr, 0, N);

		if((winFntPtr->bitsPerPixel <= 8) && (greyScaleLevel == BLACK_AND_WHITE_BITMAP))
		{
			if(winFntPtr->bitsPerPixel == 0)
			{
				
				z = 0;
				for(x = 0; x < ((scaler->width + 7)>>3); x++)
				{
					k = 0;
					Seek_InputStream(winFntPtr->in, (bitmapOffset + z));

					for(y = 0; y < scaler->height; y ++)
					{
						baseAddr[x + k] = ReadUnsignedByteMacro(winFntPtr->in);
						k += scaler->rowBytes;
					} 

					z += scaler->height;
				} 

			}
#ifdef ENABLE_GRAY_SUPPORT
			else if(winFntPtr->bitsPerPixel == 4)
			{
				
				int width;
				uint8 ch;

				width = (scaler->width + 1) >> 1;

				z = 0;
				l = 0;

				for(x = 0; x < width; x++)
				{
					k = 0;
					Seek_InputStream(winFntPtr->in, (bitmapOffset + z));

					for(y = 0; y < scaler->height; y ++)
					{
						ch = ReadUnsignedByteMacro(winFntPtr->in);
						if(((ch >> 4) & 0x0f) > 7)
						{
							baseAddr[k + (l>>3)] |= (0x80 >> (l&7));
						} 

						if((ch & 0x0f) > 7)
						{
							baseAddr[k + ((l+1)>>3)] |= (0x80 >> ((l+1)&7));
						} 

						k += scaler->rowBytes;
					} 

					z += scaler->height;
					l += 2;

				} 
			}
			else if(winFntPtr->bitsPerPixel == 8)
			{
				
				z = 0;
				for(x = 0; x < scaler->width; x++)
				{
					k = 0;
					Seek_InputStream(winFntPtr->in, (bitmapOffset + z));

					for(y = 0; y < scaler->height; y ++)
					{
						if(ReadUnsignedByteMacro(winFntPtr->in) > 127)
						{
							baseAddr[k + (x>>3)] |= (0x80 >> (x&7));
						} 

						k += scaler->rowBytes;
					}
					z += scaler->height;
				} 

			} 
#endif 
		}
		else if((winFntPtr->bitsPerPixel <= 8) && (greyScaleLevel != BLACK_AND_WHITE_BITMAP))
		{
			uint8 myBlackValue;

			if(winFntPtr->bitsPerPixel == 0)
			{
				
				z = 0;
				l = 0;
				myBlackValue = (uint8)(( scaler->bitRange255 == 1) ? 255 : 126);

				for(x = 0; x < scaler->width; x++)
				{
					k = 0;

					if((x != 0) && ((x & 0x7) == 0))
						z += scaler->height;

					Seek_InputStream(winFntPtr->in, (bitmapOffset + z));

					for(y = 0; y < scaler->height; y ++)
					{
						if(ReadUnsignedByteMacro(winFntPtr->in) & (0x80 >> (l&7)))
						{
							baseAddr[k + l] = myBlackValue;
						} 

						k += scaler->rowBytes;
					} 

					l++;
				} 
			}
#ifdef ENABLE_GRAY_SUPPORT
			else if(winFntPtr->bitsPerPixel == 4)
			{
				
				int width;
				uint8 ch;
				width = (scaler->width + 1) >> 1;
				myBlackValue = 8;

				if(scaler->bitRange255 == 1)
				{
					z = 0;
					l = 0;
					myBlackValue = 17;

					for(x = 0; x < width; x++)
					{
						k = 0;
						Seek_InputStream(winFntPtr->in, (bitmapOffset + z));

						for(y = 0; y < scaler->height; y ++)
						{
							ch = ReadUnsignedByteMacro(winFntPtr->in);
							baseAddr[k + l] = (uint8)(myBlackValue*((ch >> 4) & 0x0f));
							baseAddr[k + l + 1] = (uint8)(myBlackValue*((ch) & 0x0f));

							k += scaler->rowBytes;
						} 

						z += scaler->height;
						l += 2;
					} 
				}
				else
				{
					z = 0;
					l = 0;
					for(x = 0; x < width; x++)
					{
						k = 0;
						Seek_InputStream(winFntPtr->in, (bitmapOffset + z));

						for(y = 0; y < scaler->height; y ++)
						{
							ch = ReadUnsignedByteMacro(winFntPtr->in);

							if(((ch >> 4)) == 0)
								baseAddr[k + l] = 0;
							else
								baseAddr[k + l] = (uint8)(((((uint8)(ch >> 4)) + 1) * (127 >> 4)) + ((((((uint8)(ch >> 4)) + 1) * (127 - ((127 >> 4) << 4))) >> 4) - 1));

							if(ch == 0)
								baseAddr[k + l + 1] = 0;
							else
								baseAddr[k + l + 1] = (uint8)(((((uint8)(ch)) + 1) * (127 >> 4)) + ((((((uint8)(ch)) + 1) * (127 - ((127 >> 4) << 4))) >> 4) - 1));
							
							k += scaler->rowBytes;
						} 

						z += scaler->height;
						l += 2;
					} 
				} 

			}
			else if(winFntPtr->bitsPerPixel == 8)
			{
				CLIENT_ASSERT ( scaler->bitRange255 == 1);

				
				z = 0;
				for(x = 0; x < scaler->width; x++)
				{
					k = 0;
					Seek_InputStream(winFntPtr->in, (bitmapOffset + z));

					for(y = 0; y < scaler->height; y ++)
					{
						baseAddr[k + x] = ReadUnsignedByteMacro(winFntPtr->in);
						k += scaler->rowBytes;
					} 

					z += scaler->height;
				} 

			} 
#endif 
		}
#ifdef ENABLE_GRAY_SUPPORT
		else if(winFntPtr->bitsPerPixel > 8)
		{
			
			uint32 *ptr32;
			ptr32 = scaler->baseARGB;

			z = 0;
			l = (scaler->width*3);

			for(x = 0; x < l; x++)
			{
				k = 0;
				Seek_InputStream(winFntPtr->in, (bitmapOffset + z));

				for(y = 0; y < scaler->height; y ++)
				{
					ptr32[k + (x/3)] |= (uint32)(ReadUnsignedByteMacro(winFntPtr->in) << ((2 - (x%3))<<3));
					k += scaler->width;
				} 

				z += scaler->height;
			} 
		} 
#endif 
	} 

	
	scaler->horizontalMetricsAreValid	= true;
	scaler->fLeft26Dot6 = 0;
	
	scaler->fTop26Dot6 = winFntPtr->ascent << 6;
	scaler->xAdvanceWidth16Dot16       = scaler->width << 16;
	scaler->xLinearAdvanceWidth16Dot16 = scaler->width << 16;
	scaler->yAdvanceWidth16Dot16 = 0;

	
	scaler->verticalMetricsAreValid			= false;
	scaler->vert_fLeft26Dot6				= 0;
	scaler->vert_fTop26Dot6					= 0;
	scaler->vert_xAdvanceWidth16Dot16		= 0;
	scaler->vert_yAdvanceWidth16Dot16		= 0;
	scaler->vert_yLinearAdvanceWidth16Dot16	= 0;
	
	if(scaleTheBit)
	{
#ifdef ENABLE_SBITS_TRANSFORM
		F16Dot16 tmp;
#endif 

		gInfo.ppemX = (uint16)scaler->xPixelsPerEm;
		gInfo.ppemY = (uint16)scaler->yPixelsPerEm;
		gInfo.substitutePpemX = (int16)winFntPtr->newPpemX;
		gInfo.substitutePpemY = (int16)winFntPtr->newPpemY;
#ifdef ENABLE_GRAY_SUPPORT
		if(winFntPtr->bitsPerPixel > 8)
		{
			gInfo.bitDepth = (uint8)winFntPtr->bitsPerPixel;
		}
		else
#endif 
		{
			gInfo.bitDepth = scaler->bitDepth;
		} 

#ifdef ENABLE_GRAY_SUPPORT
		if( gInfo.bitDepth > 8 )
			gInfo.baseAddr = (uint8*) scaler->baseARGB;
		else
#endif 
			gInfo.baseAddr = scaler->baseAddr;

		gInfo.bigM.height = (uint16)scaler->height;
		gInfo.bigM.width = (uint16)scaler->width;
		gInfo.rowBytes = scaler->rowBytes;
		gInfo.N = scaler->height*scaler->rowBytes;

		
		gInfo.bigM.horiBearingY	= 0;
		gInfo.bigM.horiBearingX	= 0;
		gInfo.bigM.horiAdvance	= 0;
		gInfo.bigM.vertBearingY	= 0;
		gInfo.bigM.vertBearingX	= 0;
		gInfo.bigM.vertAdvance	= 0;

		
		gInfo.bigM.horiBearingY = (int16)(scaler->fTop26Dot6 >> 6);
		gInfo.bigM.horiBearingX = (int16)(scaler->fLeft26Dot6 >> 6); 
		gInfo.bigM.horiAdvance = (uint16)(scaler->xAdvanceWidth16Dot16 >> 16);

		
		gInfo.bigM.vertBearingY = (int16)(scaler->vert_fTop26Dot6);
		gInfo.bigM.vertBearingX = (int16)(scaler->vert_fLeft26Dot6);
		gInfo.bigM.vertAdvance = (uint16)(scaler->yAdvanceWidth16Dot16 >> 16);

#ifdef ENABLE_SBITS_TRANSFORM
		tmp = util_FixDiv( gInfo.ppemX << 16, gInfo.substitutePpemX <<16 );
		sBitstrans.t00 = util_FixMul(scaler->t00,tmp);
		sBitstrans.t10 = util_FixMul(scaler->t10,tmp);

		tmp = util_FixDiv( gInfo.ppemY << 16, gInfo.substitutePpemY <<16 );
		sBitstrans.t01 = util_FixMul(scaler->t01,tmp);
		sBitstrans.t11 = util_FixMul(scaler->t11,tmp);
#endif 

		if ( gInfo.baseAddr )
#ifdef ENABLE_SBITS_TRANSFORM
			transformSbits( scaler->mem, &gInfo, xFracPenDelta, yFracPenDelta, &sBitstrans, greyScaleLevel, cmd );
#else
		ScaleBits( scaler->mem, &gInfo, greyScaleLevel, cmd );
#endif 

		{
			
			uint8 **pBase; 
			int *internal_base; 

#ifdef ENABLE_GRAY_SUPPORT
			if( gInfo.bitDepth <= 8 )
#endif 
			{
				pBase = &(scaler->baseAddr);
				internal_base = &(scaler->internal_baseAddr);
			}
#ifdef ENABLE_GRAY_SUPPORT
			else
			{
				pBase = (uint8**) &(scaler->baseARGB);
				internal_base = &(scaler->internal_baseARGB);
			} 
#endif 

			*pBase = gInfo.baseAddr; 
			if (gInfo.baseAddr) {
				gInfo.baseAddr = NULL;
				*internal_base = true;
			} else {
				*internal_base = false;
			} 

			
			if ((cmd & T2K_SKIP_SCAN_BM) == 0 &&			
				*internal_base    &&						
				scaler->okForBitCreationToTalkToCache)		
			{
				uint8 *sBase; 
				uint8 *tBase; 

				sBase = *pBase;
				tBase = (uint8 *)scaler->GetCacheMemory(scaler->theCache, gInfo.N);

				if (tBase != NULL)
				{
					N = gInfo.N;
					for (x = 0; x < (int32)N; x++)
					{
						tBase[x] = sBase[x];
					} 

					tsi_DeAllocMem(scaler->mem, sBase);
					*pBase = tBase;
					*internal_base = false;
				} 
			} 
		} 

		
		scaler->rowBytes	= gInfo.rowBytes;
		scaler->width		= gInfo.bigM.width;
		scaler->height		= gInfo.bigM.height;

		scaler->horizontalMetricsAreValid	= true;

		scaler->fLeft26Dot6					= gInfo.bigM.horiBearingX;
		scaler->fLeft26Dot6 <<= 6;
		scaler->fTop26Dot6					= gInfo.bigM.horiBearingY;
		scaler->fTop26Dot6 <<= 6;
		scaler->xAdvanceWidth16Dot16		= gInfo.bigM.horiAdvance;
		scaler->xAdvanceWidth16Dot16 <<= 16;

#ifdef ENABLE_SBITS_TRANSFORM
		scaler->xLinearAdvanceWidth16Dot16	= scaler->xAdvanceWidth16Dot16 =
			util_FixMul((F16Dot16)gInfo.bigM.horiAdvance << 16,sBitstrans.t00);
		scaler->yAdvanceWidth16Dot16 = scaler->yLinearAdvanceWidth16Dot16 =
			util_FixMul((F16Dot16)gInfo.bigM.horiAdvance << 16,sBitstrans.t10);
#else
		scaler->xLinearAdvanceWidth16Dot16	= scaler->xAdvanceWidth16Dot16;
		scaler->yAdvanceWidth16Dot16 		= scaler->yLinearAdvanceWidth16Dot16 = 0;
#endif 

		scaler->verticalMetricsAreValid = false;
		scaler->vert_fLeft26Dot6				= 0;
		scaler->vert_fTop26Dot6					= 0;
		scaler->vert_yAdvanceWidth16Dot16		= 0;
		scaler->vert_yLinearAdvanceWidth16Dot16	= 0;
		scaler->vert_xAdvanceWidth16Dot16 		= scaler->vert_xLinearAdvanceWidth16Dot16 = 0;
	} 

	return 1;

} 

uint8 *GetWinFntNameProperty( winFntClass *winFntPtr, uint16 languageID, uint16 nameID )
{
	uint32 oldPos = Tell_InputStream( winFntPtr->in );
	uint8 *nameString = NULL;
	UNUSED( languageID );

	if ( nameID == 0 ) 
	{
		
		nameString = (uint8*)tsi_AllocMem(winFntPtr->mem, 61);
		if(nameString != NULL)
		{
			Seek_InputStream(winFntPtr->in, winFntPtr->copyRightOffset);
			ReadSegment(winFntPtr->in, nameString, (int32)60);
			nameString[60] = 0; 
			Seek_InputStream(winFntPtr->in, oldPos);
		} 
	}
	else if ( nameID == 1 )
	{
		
		nameString = (uint8*)tsi_AllocMem(winFntPtr->mem, 11);
		if(0 == (uint8)((winFntPtr->pitchfamily >> 4) & 0x0f))
		{
			sprintf((char*)nameString, "%s", "Don't Care");
		}
		else if(1 == (uint8)((winFntPtr->pitchfamily >> 4) & 0x0f))
		{
			sprintf((char*)nameString, "%s", "Serif");

		}
		else if(2 == (uint8)((winFntPtr->pitchfamily >> 4) & 0x0f))
		{
			sprintf((char*)nameString, "%s", "Sans Serif");

		}
		else if(3 == (uint8)((winFntPtr->pitchfamily >> 4) & 0x0f))
		{
			sprintf((char*)nameString, "%s", "Fixed");

		}
		else if(4 == (uint8)((winFntPtr->pitchfamily >> 4) & 0x0f))
		{
			sprintf((char*)nameString, "%s", "Script");

		}
		else if(5 == (uint8)((winFntPtr->pitchfamily >> 4) & 0x0f))
		{
			sprintf((char*)nameString, "%s", "Decorative");
		} 
	}
	else if(nameID == 4)
	{
		
		uint8 ch;
		int i;

		Seek_InputStream(winFntPtr->in, winFntPtr->faceOffset);
		while((uint8)ReadUnsignedByteMacro(winFntPtr->in) != 0);

		nameString = (uint8*)tsi_AllocMem(winFntPtr->mem, (uint32)(Tell_InputStream(winFntPtr->in) - winFntPtr->faceOffset + 1));
		if(nameString != NULL)
		{
			Seek_InputStream(winFntPtr->in, winFntPtr->faceOffset);

			i = 0;
			while( (ch = (uint8)ReadUnsignedByteMacro(winFntPtr->in)) != 0)
			{
				nameString[i++] = ch;
			}
			nameString[i] = 0;
		} 

		Seek_InputStream(winFntPtr->in, oldPos);
	} 

	return nameString;
}

uint16 tsi_WinFntGetGlyphIndex ( winFntClass *winFntPtr, uint32 charCode )
{
	if((charCode >= (uint16)winFntPtr->firstCharCode) && (charCode <= (uint16)winFntPtr->lastCharCode))
	{
		return (uint16)(charCode - winFntPtr->firstCharCode + 1);
	} 

	return 0;
}

void Delete_winFntClass( winFntClass *winFntPtr )
{
	if(winFntPtr != NULL)
	{
		
		Delete_InputStream( winFntPtr->in, NULL );
		tsi_DeAllocMem(winFntPtr->mem, winFntPtr);
	}
}

uint16 FF_GetAW_WinFntClass ( void *param1, register uint16 index )
{
	register winFntClass *t = (winFntClass *)param1;
	uint16 aw, ah;

	tsi_WinFntGetGlyphByIndex( t, index, &aw, &ah );

	return ( (uint16)(aw * util_FixMul( 2048 << 16, util_FixDiv(72 << 16, (t->pointSize * t->xRes) << 16) ) >> 16) );
}


void tsi_WinFntGetGlyphByIndex ( winFntClass *winFntPtr, uint16 index, uint16 *aWidth, uint16 *aHeight )
{
	*aHeight = 0; 
	if(winFntPtr->width != 0 && ((winFntPtr->pitchfamily & 0x01) == 0))
	{
		
		*aWidth = winFntPtr->width;
	}
	else
	{
		
		
		
		if((index != 0) && (index <= (uint16)(winFntPtr->lastCharCode - winFntPtr->firstCharCode + 1)))
		{
			if(winFntPtr->version == 0x200)
			{
				Seek_InputStream(winFntPtr->in, winFntPtr->CharTableOffset + (2+2)*(index - 1));
			}
			else
			{
				Seek_InputStream(winFntPtr->in, winFntPtr->CharTableOffset + (2+4)*(index - 1));
			} 

			*aWidth = ReadLittleInt16(winFntPtr->in);
		}
		else
		{
			
			if(winFntPtr->version == 0x200)
			{
				Seek_InputStream(winFntPtr->in, winFntPtr->CharTableOffset + (2+2)*(winFntPtr->firstCharCode + winFntPtr->defCharCode));
			}
			else
			{
				Seek_InputStream(winFntPtr->in, winFntPtr->CharTableOffset + (2+4)*(winFntPtr->firstCharCode + winFntPtr->defCharCode));
			} 

			*aWidth = ReadLittleInt16(winFntPtr->in);
		}

	}

		
}


void WinFnt_GetFontWideMetrics( void *scaler, T2K_FontWideMetrics *hori, T2K_FontWideMetrics *vert )
{
	T2K *t = (T2K*)scaler;
	winFntClass *winFntPtr = t->font->winFnt;
	int32 newPpemX ;
	int32 newPpemY ;
	int32 xPointSize, yPointSize;
	int32 xResRatio = ((winFntPtr->xRes) << 16) / 72;
	int32 yResRatio = ((winFntPtr->yRes) << 16) / 72;

	xPointSize = (winFntPtr->pointSize << 16);
	if (xPointSize < 0)
		xPointSize = -xPointSize;

	yPointSize = (winFntPtr->pointSize << 16);
	if (yPointSize < 0)
		yPointSize = -yPointSize;

	newPpemX   = util_FixMul( xPointSize, xResRatio );
	newPpemY   = util_FixMul( yPointSize, yResRatio );

	
	newPpemX += 0x00008000; newPpemX >>= 16;
	newPpemY += 0x00008000; newPpemY >>= 16;

	winFntPtr->newPpemX = newPpemX;
	winFntPtr->newPpemY = newPpemY;

	if((winFntPtr->style & 0x2)  == 0 )
	{
		
		
		hori->underlinePosition	= 0; 
	}
	else
	{
		
		
		hori->underlinePosition = 0;
	}

	hori->underlineThickness	= 0; 

	vert->underlinePosition		= 0; 
	vert->underlineThickness	= 0; 

	
	hori->isValid				= true;
	hori->Ascender				= (int16)winFntPtr->ascent;
	hori->Descender				= (int16)(winFntPtr->ascent - winFntPtr->height);
	hori->caretDx				= 0; 
	hori->caretDy				= 0; 
	hori->LineGap				= (uint16)(winFntPtr->height + winFntPtr->externalLeading); 
	hori->underlinePosition		= 0;
	hori->underlineThickness	= 0;
	hori->maxAW					= winFntPtr->maxWidth;

		
	
	vert->isValid = false;
	vert->Ascender  = 0;
	vert->Descender = 0;
	vert->caretDx = 0;
	vert->caretDy = 0;
	vert->LineGap = 0;
	vert->underlinePosition = 0;
	vert->underlineThickness = 0;
	vert->maxAW = 0;

	if( (newPpemX != t->font->xPPEm) || (newPpemY != t->font->yPPEm) )
	{
		int32 userPpemX = t->font->xPPEm;
		int32 userPpemY = t->font->yPPEm;

		hori->Ascender = (int16)( (hori->Ascender  * userPpemY + (newPpemY >> 1)) / newPpemY );
		hori->Descender = (int16)( (hori->Descender  * userPpemY + (newPpemY >> 1) ) / newPpemY );
		hori->maxAW = (int16)( (hori->maxAW  * userPpemX + ( newPpemX>>1 )) / newPpemX );
		hori->underlinePosition = (int16)( (hori->underlinePosition  * userPpemY + (newPpemY >> 1)) / newPpemY );
		hori->underlineThickness = (int16)( (hori->underlineThickness  * userPpemY + (newPpemY >> 1)) / newPpemY );

		
	} 

	t->xUnderlinePosition = hori->underlinePosition;
	t->yUnderlinePosition = vert->underlinePosition;

	t->xUnderlineThickness = hori->underlineThickness;
	t->yUnderlineThickness = vert->underlineThickness;

} 



InputStream* getWinFntFileStream( tsiMemObject *mem, int32 fontNum, InputStream *in, int16 *fontType, uint16 * numFntFonts, int *errCode)
{
	uint32 length, fntFileOffset;
	InputStream *tempIn;
	uint16 isFonFile = 1;

	fntFileOffset = Seek_WinFntFontFile(in, fontNum, &isFonFile, numFntFonts);
	
	if(isFonFile == 0)
	{
		*fontType = FF_FontTypeFromStream( in, errCode );
		return in;
	}
	else if( (fntFileOffset != 0))
	{	
		
		Seek_InputStream(in, fntFileOffset + 2);
		length = (uint32)ReadLittleInt32(in);

		tempIn = New_InputStream2(mem, in, fntFileOffset, length, 0, errCode );
		if(*errCode == 0)
		{
			*fontType = FF_FontTypeFromStream( in, errCode );
			return tempIn;
		}
	}

	return NULL;
}

#endif 



