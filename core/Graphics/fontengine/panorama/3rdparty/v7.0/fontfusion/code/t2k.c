/*
	$Header: /home/archive/FontFusion/FontFusion/core/t2k.c,v 1.74 2012/01/17 12:13:39 agupta Exp $

 * t2k.c
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Sampo Kaasila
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

#include FF_T2K_HEADER
#include FF_T2KEXTRA_HEADER
#include FF_UTIL_HEADER
#include FF_AUTOGRID_HEADER
#include FF_T2KSC_HEADER
#include FF_GHINTS_HEADER
#include FF_T2KSTRK1_HEADER

#ifdef ENABLE_STRKCONV
#include FF_STRCONV_HEADER
#endif

#ifdef ENABLE_T2KE
#include FF_T2K_CLRSCR_HEADER
#endif

#ifdef ENABLE_OPENTYPE_SUPPORT
#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 

#include LLM_OTFFEATURE_HEADER
#endif 

#define T2K_MAGIC1 0x5a1234a5
#define T2K_MAGIC2 0xa5fedc5a

#ifdef T2K_SCALER

#ifdef ENABLE_SBIT
#ifdef REVERSE_SC_Y_ORDER
static void T2K_InvertBitmap(T2K *t);
#endif
#endif


#ifdef ENABLE_SBITS_TRANSFORM
void transformSbits( tsiMemObject *mem, sbitGlypInfoData *gInfo, int8 xFracPenDelta,
				int8 yFracPenDelta, T2K_TRANS_MATRIX *trans, uint8 greyScaleLevel, uint16 cmd );
#endif

#ifdef ENABLE_SMARTSCALE
static void T2K_SmartScaleGlyph(T2K *t, uint32 aCode, int8 xFracPenDelta, int8 yFracPenDelta, uint8 greyScaleLevel, uint16 cmd);
#endif


#ifdef ENABLE_DROPOUT_ADAPTATION

#define MAX_DROPOUTGLYPHS 2048

static dropoutAdaptationClass *New_dropoutAdaptationClass( tsiMemObject *mem, int32 numGlyphs )
{
	dropoutAdaptationClass *t	= (dropoutAdaptationClass *) tsi_AllocMem( mem, sizeof( dropoutAdaptationClass ) );
	t->mem						= mem;
	t->xPPEm					= t->yPPEm = -1;

	if ( numGlyphs > MAX_DROPOUTGLYPHS ) numGlyphs = MAX_DROPOUTGLYPHS;
	t->length = 2 * ((numGlyphs+7)>>3);
	t->noNeedForXDropout = (uint8 *)tsi_AllocMem( mem, sizeof( uint8 ) * (t->length) );
	t->noNeedForYDropout = &t->noNeedForXDropout[t->length >>1];

	return t; 
}

static void setDropoutSize( dropoutAdaptationClass *t, int32 xPPEm, int32 yPPEm)
{
	if ( t->xPPEm != xPPEm || t->yPPEm != yPPEm )
	{
		register uint8 *p = &t->noNeedForXDropout[0];
		register int i, length = t->length;

		t->xPPEm = xPPEm;
		t->yPPEm = yPPEm;

		for ( i = 0; i < length; i++ ) {
			p[i] = 0;
		}
	}
}


static void Delete_dropoutAdaptationClass( dropoutAdaptationClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, t->noNeedForXDropout );
		tsi_DeAllocMem( t->mem, t );
	}
}


#define needXDropout( t, glyphIndex ) ((glyphIndex >= MAX_DROPOUTGLYPHS || (t->noNeedForXDropout[ glyphIndex>>3 ] & (1 << (glyphIndex&7)) ) == 0))
#define needYDropout( t, glyphIndex ) ((glyphIndex >= MAX_DROPOUTGLYPHS || (t->noNeedForYDropout[ glyphIndex>>3 ] & (1 << (glyphIndex&7)) ) == 0))


#define xDropoutNotUsed( t, glyphIndex ) if ( glyphIndex < MAX_DROPOUTGLYPHS ) t->noNeedForXDropout[ glyphIndex>>3 ] = (uint8)(t->noNeedForXDropout[ glyphIndex>>3 ] | (1 << (glyphIndex&7)))
#define yDropoutNotUsed( t, glyphIndex ) if ( glyphIndex < MAX_DROPOUTGLYPHS ) t->noNeedForYDropout[ glyphIndex>>3 ] = (uint8)(t->noNeedForYDropout[ glyphIndex>>3 ] | (1 << (glyphIndex&7)))

#endif 


#ifdef DRIVE_8BIT_LCD

static void SetColorIndexTable( uint8 *arr )
{
register uint16 r,g,b, rgSum, r169, g13;

#ifdef OLD
	uint16 r256, g16
	CLIENT_ASSERT( colorIndexTableSize == 4096 );
	
	for ( r = 0, r256 = 0; r < 16; r++, r256 += 256 ) {
		for ( g = 0, g16 = 0; g < 16; g++, g16 += 16 ) {
			rgSum = (r + g + ((r + g)>>1) + 0 + 2);
			for ( b = 0; b < 16; b++ ) {
				arr[ r256 | g16 | b ] = (rgSum + b) >> 2; 
			}
		}
	}
#endif

	CLIENT_ASSERT( colorIndexTableSize == 2197 );
	CLIENT_ASSERT( 13*13*13 == colorIndexTableSize );
	
	for ( r = 0, r169 = 0; r < 13; r++, r169 += 169 ) {
		for ( g = 0, g13 = 0; g < 13; g++, g13 += 13 ) {
			rgSum = (uint16)(r + g + ((r + g)>>1) + 0 + 2);
			for ( b = 0; b < 13; b++ ) {
				arr[ r169 + g13 + b ] = (uint8)((rgSum + b) >> 2); 
				CLIENT_ASSERT( arr[ r169 | g13 | b ] < 13 );
			}
		}
	}

	

arr[((0)  * 169) + ((0)  * 13) + ((0)  * 1)] = 0;
arr[((1)  * 169) + ((1)  * 13) + ((1)  * 1)] = 1;
arr[((2)  * 169) + ((2)  * 13) + ((2)  * 1)] = 2;
arr[((3)  * 169) + ((3)  * 13) + ((3)  * 1)] = 3;
arr[((4)  * 169) + ((4)  * 13) + ((4)  * 1)] = 4;
arr[((5)  * 169) + ((5)  * 13) + ((5)  * 1)] = 5;
arr[((6)  * 169) + ((6)  * 13) + ((6)  * 1)] = 6;
arr[((7)  * 169) + ((7)  * 13) + ((7)  * 1)] = 7;
arr[((8)  * 169) + ((8)  * 13) + ((8)  * 1)] = 8;
arr[((9)  * 169) + ((9)  * 13) + ((9)  * 1)] = 9;
arr[((10) * 169) + ((10) * 13) + ((10) * 1)] = 10;
arr[((11) * 169) + ((11) * 13) + ((11) * 1)] = 11;
arr[((12) * 169) + ((12) * 13) + ((12) * 1)] = 12;
arr[((0)  * 169) + ((0)  * 13) + ((1)  * 1)] = 13;
arr[((0)  * 169) + ((0)  * 13) + ((2)  * 1)] = 14;
arr[((0)  * 169) + ((0)  * 13) + ((3)  * 1)] = 15;
arr[((0)  * 169) + ((1)  * 13) + ((3)  * 1)] = 16;
arr[((1)  * 169) + ((0)  * 13) + ((0)  * 1)] = 17;
arr[((1)  * 169) + ((1)  * 13) + ((0)  * 1)] = 18;
arr[((1)  * 169) + ((1)  * 13) + ((2)  * 1)] = 19;
arr[((1)  * 169) + ((1)  * 13) + ((3)  * 1)] = 20;
arr[((1)  * 169) + ((2)  * 13) + ((4)  * 1)] = 21;
arr[((1)  * 169) + ((2)  * 13) + ((5)  * 1)] = 22;
arr[((2)  * 169) + ((1)  * 13) + ((0)  * 1)] = 23;
arr[((2)  * 169) + ((2)  * 13) + ((0)  * 1)] = 24;
arr[((2)  * 169) + ((2)  * 13) + ((1)  * 1)] = 25;
arr[((2)  * 169) + ((2)  * 13) + ((3)  * 1)] = 26;
arr[((2)  * 169) + ((2)  * 13) + ((4)  * 1)] = 27;
arr[((2)  * 169) + ((3)  * 13) + ((4)  * 1)] = 28;
arr[((2)  * 169) + ((3)  * 13) + ((5)  * 1)] = 29;
arr[((2)  * 169) + ((3)  * 13) + ((6)  * 1)] = 30;
arr[((3)  * 169) + ((2)  * 13) + ((0)  * 1)] = 31;
arr[((3)  * 169) + ((2)  * 13) + ((1)  * 1)] = 32;
arr[((3)  * 169) + ((3)  * 13) + ((0)  * 1)] = 33;
arr[((3)  * 169) + ((3)  * 13) + ((1)  * 1)] = 34;
arr[((3)  * 169) + ((3)  * 13) + ((2)  * 1)] = 35;
arr[((3)  * 169) + ((3)  * 13) + ((4)  * 1)] = 36;
arr[((3)  * 169) + ((3)  * 13) + ((5)  * 1)] = 37;
arr[((3)  * 169) + ((3)  * 13) + ((6)  * 1)] = 38;
arr[((3)  * 169) + ((4)  * 13) + ((5)  * 1)] = 39;
arr[((3)  * 169) + ((4)  * 13) + ((6)  * 1)] = 40;
arr[((3)  * 169) + ((4)  * 13) + ((7)  * 1)] = 41;
arr[((3)  * 169) + ((4)  * 13) + ((8)  * 1)] = 42;
arr[((4)  * 169) + ((3)  * 13) + ((1)  * 1)] = 43;
arr[((4)  * 169) + ((3)  * 13) + ((2)  * 1)] = 44;
arr[((4)  * 169) + ((4)  * 13) + ((2)  * 1)] = 45;
arr[((4)  * 169) + ((4)  * 13) + ((3)  * 1)] = 46;
arr[((4)  * 169) + ((4)  * 13) + ((5)  * 1)] = 47;
arr[((4)  * 169) + ((4)  * 13) + ((6)  * 1)] = 48;
arr[((4)  * 169) + ((5)  * 13) + ((7)  * 1)] = 49;
arr[((4)  * 169) + ((5)  * 13) + ((8)  * 1)] = 50;
arr[((5)  * 169) + ((3)  * 13) + ((1)  * 1)] = 51;
arr[((5)  * 169) + ((4)  * 13) + ((1)  * 1)] = 52;
arr[((5)  * 169) + ((4)  * 13) + ((2)  * 1)] = 53;
arr[((5)  * 169) + ((4)  * 13) + ((3)  * 1)] = 54;
arr[((5)  * 169) + ((5)  * 13) + ((3)  * 1)] = 55;
arr[((5)  * 169) + ((5)  * 13) + ((4)  * 1)] = 56;
arr[((5)  * 169) + ((5)  * 13) + ((6)  * 1)] = 57;
arr[((5)  * 169) + ((5)  * 13) + ((7)  * 1)] = 58;
arr[((5)  * 169) + ((6)  * 13) + ((5)  * 1)] = 59;
arr[((5)  * 169) + ((6)  * 13) + ((6)  * 1)] = 60;
arr[((5)  * 169) + ((6)  * 13) + ((7)  * 1)] = 61;
arr[((5)  * 169) + ((6)  * 13) + ((8)  * 1)] = 62;
arr[((5)  * 169) + ((6)  * 13) + ((9)  * 1)] = 63;
arr[((5)  * 169) + ((6)  * 13) + ((10) * 1)] = 64;
arr[((5)  * 169) + ((7)  * 13) + ((8)  * 1)] = 65;
arr[((5)  * 169) + ((7)  * 13) + ((9)  * 1)] = 66;
arr[((5)  * 169) + ((7)  * 13) + ((10) * 1)] = 67;
arr[((6)  * 169) + ((5)  * 13) + ((2)  * 1)] = 68;
arr[((6)  * 169) + ((5)  * 13) + ((3)  * 1)] = 69;
arr[((6)  * 169) + ((5)  * 13) + ((4)  * 1)] = 70;
arr[((6)  * 169) + ((6)  * 13) + ((3)  * 1)] = 71;
arr[((6)  * 169) + ((6)  * 13) + ((4)  * 1)] = 72;
arr[((6)  * 169) + ((6)  * 13) + ((5)  * 1)] = 73;
arr[((6)  * 169) + ((6)  * 13) + ((7)  * 1)] = 74;
arr[((6)  * 169) + ((7)  * 13) + ((6)  * 1)] = 75;
arr[((6)  * 169) + ((7)  * 13) + ((7)  * 1)] = 76;
arr[((6)  * 169) + ((7)  * 13) + ((8)  * 1)] = 77;
arr[((6)  * 169) + ((8)  * 13) + ((10) * 1)] = 78;
arr[((7)  * 169) + ((6)  * 13) + ((3)  * 1)] = 79;
arr[((7)  * 169) + ((6)  * 13) + ((4)  * 1)] = 80;
arr[((7)  * 169) + ((6)  * 13) + ((5)  * 1)] = 81;
arr[((7)  * 169) + ((7)  * 13) + ((4)  * 1)] = 82;
arr[((7)  * 169) + ((7)  * 13) + ((5)  * 1)] = 83;
arr[((7)  * 169) + ((7)  * 13) + ((6)  * 1)] = 84;
arr[((7)  * 169) + ((7)  * 13) + ((8)  * 1)] = 85;
arr[((7)  * 169) + ((7)  * 13) + ((9)  * 1)] = 86;
arr[((7)  * 169) + ((8)  * 13) + ((7)  * 1)] = 87;
arr[((7)  * 169) + ((8)  * 13) + ((8)  * 1)] = 88;
arr[((7)  * 169) + ((8)  * 13) + ((9)  * 1)] = 89;
arr[((8)  * 169) + ((7)  * 13) + ((3)  * 1)] = 90;
arr[((8)  * 169) + ((7)  * 13) + ((4)  * 1)] = 91;
arr[((8)  * 169) + ((7)  * 13) + ((5)  * 1)] = 92;
arr[((8)  * 169) + ((7)  * 13) + ((6)  * 1)] = 93;
arr[((8)  * 169) + ((8)  * 13) + ((4)  * 1)] = 94;
arr[((8)  * 169) + ((8)  * 13) + ((5)  * 1)] = 95;
arr[((8)  * 169) + ((8)  * 13) + ((6)  * 1)] = 96;
arr[((8)  * 169) + ((8)  * 13) + ((7)  * 1)] = 97;
arr[((8)  * 169) + ((8)  * 13) + ((9)  * 1)] = 98;
arr[((8)  * 169) + ((9)  * 13) + ((6)  * 1)] = 99;
arr[((8)  * 169) + ((9)  * 13) + ((8)  * 1)] = 100;
arr[((8)  * 169) + ((9)  * 13) + ((9)  * 1)] = 101;
arr[((8)  * 169) + ((9)  * 13) + ((10) * 1)] = 102;
arr[((9)  * 169) + ((8)  * 13) + ((7)  * 1)] = 103;
arr[((9)  * 169) + ((9)  * 13) + ((7)  * 1)] = 104;
arr[((9)  * 169) + ((9)  * 13) + ((8)  * 1)] = 105;
arr[((9)  * 169) + ((9)  * 13) + ((10) * 1)] = 106;
arr[((9)  * 169) + ((10) * 13) + ((7)  * 1)] = 107;
arr[((9)  * 169) + ((10) * 13) + ((9)  * 1)] = 108;
arr[((9)  * 169) + ((11) * 13) + ((12) * 1)] = 109;
arr[((10) * 169) + ((9)  * 13) + ((8)  * 1)] = 110;
arr[((10) * 169) + ((10) * 13) + ((8)  * 1)] = 111;
arr[((10) * 169) + ((10) * 13) + ((9)  * 1)] = 112;
arr[((10) * 169) + ((10) * 13) + ((11) * 1)] = 113;
arr[((10) * 169) + ((10) * 13) + ((12) * 1)] = 114;
arr[((10) * 169) + ((11) * 13) + ((12) * 1)] = 115;
arr[((11) * 169) + ((11) * 13) + ((9)  * 1)] = 116;
arr[((11) * 169) + ((11) * 13) + ((10) * 1)] = 117;
arr[((11) * 169) + ((11) * 13) + ((12) * 1)] = 118;
arr[((11) * 169) + ((12) * 13) + ((12) * 1)] = 119;
arr[((12) * 169) + ((12) * 13) + ((10) * 1)] = 120;
arr[((12) * 169) + ((12) * 13) + ((11) * 1)] = 121;



arr[((0)  * 169) + ((1)  * 13) + ((2)  * 1)] = 14;	
arr[((0)  * 169) + ((1)  * 13) + ((4)  * 1)] = 16;	
arr[((1)  * 169) + ((0)  * 13) + ((2)  * 1)] = 14;	
arr[((1)  * 169) + ((0)  * 13) + ((3)  * 1)] = 15;	
arr[((1)  * 169) + ((1)  * 13) + ((4)  * 1)] = 20;	
arr[((1)  * 169) + ((2)  * 13) + ((3)  * 1)] = 20;	
arr[((2)  * 169) + ((1)  * 13) + ((3)  * 1)] = 20;	
arr[((2)  * 169) + ((1)  * 13) + ((4)  * 1)] = 27;	
arr[((2)  * 169) + ((2)  * 13) + ((5)  * 1)] = 27;	
arr[((2)  * 169) + ((4)  * 13) + ((4)  * 1)] = 28;	
arr[((3)  * 169) + ((2)  * 13) + ((4)  * 1)] = 27;	
arr[((3)  * 169) + ((3)  * 13) + ((7)  * 1)] = 38;	
arr[((3)  * 169) + ((4)  * 13) + ((2)  * 1)] = 35;	
arr[((4)  * 169) + ((2)  * 13) + ((1)  * 1)] = 32;	
arr[((4)  * 169) + ((2)  * 13) + ((2)  * 1)] = 44;	
arr[((4)  * 169) + ((3)  * 13) + ((0)  * 1)] = 33;	
arr[((4)  * 169) + ((3)  * 13) + ((5)  * 1)] = 37;	
arr[((4)  * 169) + ((3)  * 13) + ((6)  * 1)] = 38;	
arr[((4)  * 169) + ((4)  * 13) + ((1)  * 1)] = 45;	
arr[((4)  * 169) + ((4)  * 13) + ((7)  * 1)] = 48;	
arr[((4)  * 169) + ((4)  * 13) + ((8)  * 1)] = 58;	
arr[((4)  * 169) + ((5)  * 13) + ((2)  * 1)] = 45;	
arr[((4)  * 169) + ((5)  * 13) + ((3)  * 1)] = 46;	
arr[((4)  * 169) + ((5)  * 13) + ((6)  * 1)] = 48;	
arr[((4)  * 169) + ((5)  * 13) + ((9)  * 1)] = 50;	
arr[((4)  * 169) + ((6)  * 13) + ((4)  * 1)] = 56;	
arr[((4)  * 169) + ((6)  * 13) + ((5)  * 1)] = 59;	
arr[((4)  * 169) + ((6)  * 13) + ((6)  * 1)] = 60;	
arr[((4)  * 169) + ((6)  * 13) + ((7)  * 1)] = 49;	
arr[((5)  * 169) + ((3)  * 13) + ((2)  * 1)] = 44;	
arr[((5)  * 169) + ((3)  * 13) + ((3)  * 1)] = 54;	
arr[((5)  * 169) + ((4)  * 13) + ((6)  * 1)] = 48;	
arr[((5)  * 169) + ((4)  * 13) + ((7)  * 1)] = 58;	
arr[((5)  * 169) + ((4)  * 13) + ((8)  * 1)] = 58;	
arr[((5)  * 169) + ((5)  * 13) + ((2)  * 1)] = 55;	
arr[((5)  * 169) + ((5)  * 13) + ((8)  * 1)] = 58;	
arr[((5)  * 169) + ((5)  * 13) + ((9)  * 1)] = 58;	
arr[((5)  * 169) + ((6)  * 13) + ((2)  * 1)] = 55;	
arr[((5)  * 169) + ((6)  * 13) + ((3)  * 1)] = 55;	
arr[((5)  * 169) + ((6)  * 13) + ((4)  * 1)] = 56;	
arr[((5)  * 169) + ((7)  * 13) + ((5)  * 1)] = 59;	
arr[((5)  * 169) + ((7)  * 13) + ((6)  * 1)] = 60;	
arr[((5)  * 169) + ((7)  * 13) + ((7)  * 1)] = 61;	
arr[((6)  * 169) + ((4)  * 13) + ((1)  * 1)] = 52;	
arr[((6)  * 169) + ((4)  * 13) + ((2)  * 1)] = 53;	
arr[((6)  * 169) + ((4)  * 13) + ((3)  * 1)] = 54;	
arr[((6)  * 169) + ((4)  * 13) + ((4)  * 1)] = 70;	
arr[((6)  * 169) + ((5)  * 13) + ((7)  * 1)] = 58;	
arr[((6)  * 169) + ((5)  * 13) + ((8)  * 1)] = 58;	
arr[((6)  * 169) + ((6)  * 13) + ((8)  * 1)] = 74;	
arr[((6)  * 169) + ((6)  * 13) + ((9)  * 1)] = 86;	
arr[((6)  * 169) + ((6)  * 13) + ((10) * 1)] = 86;	
arr[((6)  * 169) + ((7)  * 13) + ((3)  * 1)] = 71;	
arr[((6)  * 169) + ((7)  * 13) + ((4)  * 1)] = 72;	
arr[((6)  * 169) + ((7)  * 13) + ((5)  * 1)] = 73;	
arr[((6)  * 169) + ((7)  * 13) + ((9)  * 1)] = 77;	
arr[((6)  * 169) + ((7)  * 13) + ((10) * 1)] = 64;	
arr[((6)  * 169) + ((7)  * 13) + ((11) * 1)] = 64;	
arr[((6)  * 169) + ((8)  * 13) + ((6)  * 1)] = 75;	
arr[((6)  * 169) + ((8)  * 13) + ((7)  * 1)] = 76;	
arr[((6)  * 169) + ((8)  * 13) + ((8)  * 1)] = 77;	
arr[((6)  * 169) + ((8)  * 13) + ((9)  * 1)] = 78;	
arr[((6)  * 169) + ((8)  * 13) + ((11) * 1)] = 78;	
arr[((7)  * 169) + ((5)  * 13) + ((2)  * 1)] = 68;	
arr[((7)  * 169) + ((5)  * 13) + ((3)  * 1)] = 69;	
arr[((7)  * 169) + ((5)  * 13) + ((4)  * 1)] = 70;	
arr[((7)  * 169) + ((5)  * 13) + ((5)  * 1)] = 81;	
arr[((7)  * 169) + ((6)  * 13) + ((8)  * 1)] = 85;	
arr[((7)  * 169) + ((7)  * 13) + ((3)  * 1)] = 82;	
arr[((7)  * 169) + ((7)  * 13) + ((10) * 1)] = 86;	
arr[((7)  * 169) + ((7)  * 13) + ((11) * 1)] = 86;	
arr[((7)  * 169) + ((8)  * 13) + ((4)  * 1)] = 82;	
arr[((7)  * 169) + ((8)  * 13) + ((5)  * 1)] = 83;	
arr[((7)  * 169) + ((8)  * 13) + ((6)  * 1)] = 84;	
arr[((7)  * 169) + ((8)  * 13) + ((10) * 1)] = 89;	
arr[((7)  * 169) + ((8)  * 13) + ((11) * 1)] = 102;	
arr[((7)  * 169) + ((8)  * 13) + ((12) * 1)] = 102;	
arr[((7)  * 169) + ((9)  * 13) + ((8)  * 1)] = 88;	
arr[((7)  * 169) + ((9)  * 13) + ((9)  * 1)] = 89;	
arr[((7)  * 169) + ((9)  * 13) + ((10) * 1)] = 102;	
arr[((7)  * 169) + ((9)  * 13) + ((11) * 1)] = 102;	
arr[((7)  * 169) + ((9)  * 13) + ((12) * 1)] = 102;	
arr[((8)  * 169) + ((6)  * 13) + ((3)  * 1)] = 79;	
arr[((8)  * 169) + ((6)  * 13) + ((4)  * 1)] = 80;	
arr[((8)  * 169) + ((6)  * 13) + ((5)  * 1)] = 81;	
arr[((8)  * 169) + ((6)  * 13) + ((6)  * 1)] = 93;	
arr[((8)  * 169) + ((7)  * 13) + ((9)  * 1)] = 86;	
arr[((8)  * 169) + ((7)  * 13) + ((10) * 1)] = 86;	
arr[((8)  * 169) + ((8)  * 13) + ((10) * 1)] = 98;	
arr[((8)  * 169) + ((8)  * 13) + ((11) * 1)] = 106;	
arr[((8)  * 169) + ((9)  * 13) + ((5)  * 1)] = 95;	
arr[((8)  * 169) + ((9)  * 13) + ((7)  * 1)] = 97;	
arr[((8)  * 169) + ((9)  * 13) + ((11) * 1)] = 102;	
arr[((8)  * 169) + ((9)  * 13) + ((12) * 1)] = 102;	
arr[((8)  * 169) + ((10) * 13) + ((9)  * 1)] = 101;	
arr[((8)  * 169) + ((10) * 13) + ((10) * 1)] = 102;	
arr[((8)  * 169) + ((10) * 13) + ((11) * 1)] = 102;	
arr[((8)  * 169) + ((10) * 13) + ((12) * 1)] = 109;	
arr[((9)  * 169) + ((7)  * 13) + ((4)  * 1)] = 91;	
arr[((9)  * 169) + ((7)  * 13) + ((5)  * 1)] = 92;	
arr[((9)  * 169) + ((7)  * 13) + ((6)  * 1)] = 93;	
arr[((9)  * 169) + ((7)  * 13) + ((7)  * 1)] = 103;	
arr[((9)  * 169) + ((8)  * 13) + ((4)  * 1)] = 94;	
arr[((9)  * 169) + ((8)  * 13) + ((5)  * 1)] = 95;	
arr[((9)  * 169) + ((8)  * 13) + ((6)  * 1)] = 96;	
arr[((9)  * 169) + ((8)  * 13) + ((10) * 1)] = 106;	
arr[((9)  * 169) + ((9)  * 13) + ((5)  * 1)] = 95;	
arr[((9)  * 169) + ((9)  * 13) + ((6)  * 1)] = 104;	
arr[((9)  * 169) + ((9)  * 13) + ((11) * 1)] = 106;	
arr[((9)  * 169) + ((9)  * 13) + ((12) * 1)] = 114;	
arr[((9)  * 169) + ((10) * 13) + ((6)  * 1)] = 107;	
arr[((9)  * 169) + ((10) * 13) + ((8)  * 1)] = 105;	
arr[((9)  * 169) + ((10) * 13) + ((11) * 1)] = 113;	
arr[((9)  * 169) + ((10) * 13) + ((12) * 1)] = 114;	
arr[((9)  * 169) + ((11) * 13) + ((11) * 1)] = 109;	
arr[((10) * 169) + ((8)  * 13) + ((5)  * 1)] = 95;	
arr[((10) * 169) + ((8)  * 13) + ((6)  * 1)] = 103;	
arr[((10) * 169) + ((8)  * 13) + ((7)  * 1)] = 103;	
arr[((10) * 169) + ((8)  * 13) + ((8)  * 1)] = 110;	
arr[((10) * 169) + ((9)  * 13) + ((5)  * 1)] = 95;	
arr[((10) * 169) + ((9)  * 13) + ((6)  * 1)] = 104;	
arr[((10) * 169) + ((9)  * 13) + ((7)  * 1)] = 104;	
arr[((10) * 169) + ((9)  * 13) + ((11) * 1)] = 113;	
arr[((10) * 169) + ((9)  * 13) + ((12) * 1)] = 114;	
arr[((10) * 169) + ((10) * 13) + ((6)  * 1)] = 104;	
arr[((10) * 169) + ((10) * 13) + ((7)  * 1)] = 111;	
arr[((10) * 169) + ((11) * 13) + ((7)  * 1)] = 107;	
arr[((11) * 169) + ((9)  * 13) + ((7)  * 1)] = 110;	
arr[((11) * 169) + ((9)  * 13) + ((8)  * 1)] = 110;	
arr[((11) * 169) + ((9)  * 13) + ((9)  * 1)] = 110;	
arr[((11) * 169) + ((10) * 13) + ((6)  * 1)] = 111;	
arr[((11) * 169) + ((10) * 13) + ((7)  * 1)] = 111;	
arr[((11) * 169) + ((10) * 13) + ((8)  * 1)] = 111;	
arr[((11) * 169) + ((10) * 13) + ((9)  * 1)] = 112;	
arr[((11) * 169) + ((10) * 13) + ((12) * 1)] = 114;	
arr[((11) * 169) + ((11) * 13) + ((7)  * 1)] = 111;	
arr[((11) * 169) + ((11) * 13) + ((8)  * 1)] = 116;	
arr[((11) * 169) + ((12) * 13) + ((10) * 1)] = 117;	
arr[((12) * 169) + ((10) * 13) + ((8)  * 1)] = 116;	
arr[((12) * 169) + ((10) * 13) + ((9)  * 1)] = 116;	
arr[((12) * 169) + ((11) * 13) + ((8)  * 1)] = 116;	
arr[((12) * 169) + ((11) * 13) + ((9)  * 1)] = 116;	
arr[((12) * 169) + ((11) * 13) + ((10) * 1)] = 117;	
arr[((12) * 169) + ((12) * 13) + ((9)  * 1)] = 120;	
}
#endif	



static void Init_t2kClass( T2K *t )
{	
#ifdef ENABLE_TTF_FONT
		t->glyph			= NULL;
#endif 
#ifdef ENABLE_T2KPATH
		t->path				= NULL;
#endif
		t->glyphIndex		= 0;
		t->hintHandle		= NULL;
		t->baseAddr			= NULL;
		t->baseARGB			= NULL;
		t->internal_baseAddr = false;
		t->internal_baseARGB = false;
#ifdef ENABLE_FONT_STRING
		t->nameString8		= NULL;
		t->nameString16		= NULL;
#endif 
		t->theCache			= NULL;
		t->GetCacheMemory	= NULL;
		t->theFM			= NULL;
		t->FMRenderGlyph	= NULL;
		t->BitmapFilter		= NULL;
		t->filterParamsPtr	= NULL;
		t->bitRange255		= false;
		t->bitDepth			= 0;
		t->remapBits		= NULL;

		t->ag_xPixelsPerEm = t->ag_yPixelsPerEm = -1;

		t->xWeightIsOne		= false;
		t->fontCategory		= 0;

#ifdef ENABLE_FRACTIONAL_SIZE
		t->bFracSize = 0;
#endif
		
#ifdef ENABLE_SMARTSCALE
		t->bSmartScaleEnable = 0;
		t->bSmartScaleheight = 0;
#endif

#ifdef ENABLE_COMMON_DEFGLYPH
		t->defGlyfFoundInCache = NULL;
#endif

#ifdef LAYOUT_CACHE_SIZE
		{
			int i;
			for ( i = 0; i < LAYOUT_CACHE_SIZE; i++ ) {
				t->tag[i] = 0xffffffff;
			}
		}
#endif

		t->font->preferedPlatformID			= 0xffff;
		t->font->preferedPlatformSpecificID	= 0xffff;

		t->tAdapt = NULL;

		
		t->expandXOutlinesBy3 = 0;
		t->expandYOutlinesBy3 = 0;
		t->force_same_bm_size = 0;

#ifdef ALGORITHMIC_STYLES
#ifdef ENABLE_POSTHINT_ALGORITHMIC_STYLES
		t->isFlippingTx = 0;
#ifdef ENABLE_BASELINE_SHIFT
		t->bBaselineShift = 0;
#endif
#endif
#endif
}


T2K *NewT2K( tsiMemObject *mem, sfntClass *font, int *errCode  )
{
	CLIENT_ASSERT( errCode != NULL );
	if ( mem == NULL ) {
		*errCode = T2K_ERR_MEM_IS_NULL;
	} else if ( (*errCode = CLIENT_SETJMP(mem->env)) == 0 ) {
		
		register T2K *t = (T2K *)tsi_AllocMem( mem, sizeof( T2K ) );
		t->mem = mem;

		t->stamp1 = T2K_MAGIC1;
		t->font	  = font;

		Init_t2kClass(t);

		t->numberOfLogicalFonts = font->numberOfLogicalFonts; 
		t->stamp2 = T2K_MAGIC2;

		t->isFixedPitch		= font->isFixedPitch;
		t->firstCharCode	= font->firstCharCode;
		t->lastCharCode		= font->lastCharCode;

		t->fontCategory = GetNumGlyphs_sfntClass( t->font ) < 1000 ? ag_ROMAN : ag_KANJI; 

#ifdef USE_SEAT_BELTS
#ifdef ENABLE_NATIVE_TT_HINTS
		
		if (font->t2kTT)
			if (font->t2kTT->ocvt == NULL)
				font->hintsAvailable = (uint16)(T2K_NAT_GRID_FIT | T2K_GRID_FIT);
#endif
#endif

#ifdef ENABLE_PFR
		if (t->font->PFR != NULL ) {
			t->font->PFR->sfntClassPtr = font;
		}
#endif

#ifdef DRIVE_8BIT_LCD
		SetColorIndexTable( t->colorIndexTable );
#endif	

		return t; 

	} else {
		
		tsi_EmergencyShutDown( mem );
	}

	return NULL; 
}

#ifdef ENABLE_T2K_CLONING
T2K *NewT2KClone( const T2K * const srct, int *errCode  )
{

	tsiMemObject * mem = srct->mem;

	CLIENT_ASSERT( errCode != NULL );
	if ( mem == NULL ) {
		*errCode = T2K_ERR_MEM_IS_NULL;
	} else if ( (*errCode = CLIENT_SETJMP(mem->env)) == 0 ) {
		
		register T2K *t = (T2K *)tsi_AllocMem( mem, sizeof( T2K ) );

		CLIENT_MEMCPY(t, srct, sizeof(T2K));

		if(t->glyph)
			t->glyph = NULL;

		if(t->baseAddr)
			t->baseAddr = NULL;

		if(t->baseARGB)
			t->baseARGB = NULL;

#ifdef ENABLE_FONT_STRING
		if(t->nameString8)
			t->nameString8 = NULL;

		if(t->nameString16)
			t->nameString16 = NULL;
#endif 

		if(srct->tAdapt) {

			t->tAdapt = (dropoutAdaptationClass*)tsi_AllocMem( mem, sizeof( dropoutAdaptationClass ) );
			CLIENT_MEMCPY(t->tAdapt, srct->tAdapt, sizeof(dropoutAdaptationClass));

			if(t->tAdapt->noNeedForXDropout) {

				const int n = sizeof( uint8 ) * (t->tAdapt->length);
				t->tAdapt->noNeedForXDropout = (uint8 *)tsi_AllocMem( mem, n );
				CLIENT_MEMCPY( t->tAdapt->noNeedForXDropout, srct->tAdapt->noNeedForXDropout, n );

				t->tAdapt->noNeedForYDropout = &t->tAdapt->noNeedForXDropout[t->tAdapt->length >>1];
			}

		}

#ifdef ENABLE_AUTO_GRIDDING_CORE
		t->hintHandle = NULL;
		t->ag_xPixelsPerEm = t->ag_yPixelsPerEm = -1;
#endif

		return t; 

	} else {
		
		tsi_EmergencyShutDown( mem );
	}

	return NULL; 
}
#endif  

#ifdef ENABLE_TTF_FONT
static void T2KDoGriddingSetUp( T2K *t )
{

#ifdef ENABLE_AUTO_GRIDDING_CORE
	int err;

	if (t->font->useAutoHints &&
		t->hintHandle == NULL ) {
		int maxPointCount;
		uint16 unitsPerEm;

		maxPointCount = GetMaxPoints( t->font );
		unitsPerEm	  = t->upem;

		err = ag_HintInit( t->mem, maxPointCount, (int16)unitsPerEm, (void**)&t->hintHandle );
		tsi_Assert( t->mem, err == 0, err );
		t->fontCategory = GetNumGlyphs_sfntClass( t->font ) < 1000 ? ag_ROMAN : ag_KANJI; 
		if ( t->font->globalHintsCache == NULL ) {
			InputStream *in = NULL;
			ag_GlobalDataType globalHints;

#ifdef ENABLE_T1
			if ( t->font->T1 != NULL ) {
				; 
			} else
#endif
#ifdef ENABLE_CFF
			if ( t->font->T2 != NULL ) {
				; 
			} else
#endif
#ifdef ENABLE_PFR
			if ( t->font->PFR != NULL ) {
				; 
			} else
#endif
#ifdef ENABLE_SPD
			if ( t->font->SPD != NULL ) {
				; 
			} else
#endif
#ifdef ENABLE_PCL
			if ( t->font->PCLeo != NULL ) {
				; 
			} else
#endif
			
			if ( t->font->StyleFunc == NULL ) {
				in = GetStreamForTable( t->font, (int32)tag_T2KG );
			}
			if ( in != NULL ) {
				t2k_ReadGHints( &globalHints, in);
				Delete_InputStream( in, NULL );
			} else {
				t2k_ComputeGlobalHints( t->font, t->hintHandle, &globalHints, t->fontCategory == ag_KANJI  );
			}
			t->font->globalHintsCache = tsi_AllocMem( t->mem, sizeof(ag_GlobalDataType) );
			CLIENT_MEMCPY(t->font->globalHintsCache, &globalHints, sizeof(ag_GlobalDataType));
		}
		err = ag_SetHintInfo( t->hintHandle, (ag_GlobalDataType *)t->font->globalHintsCache, t->fontCategory );
		tsi_Assert( t->mem, err == 0, err );
	}
#endif 

	if ( ((t->ag_xPixelsPerEm != t->xPixelsPerEm) || (t->ag_yPixelsPerEm != t->yPixelsPerEm))  ) {
#ifdef ENABLE_AUTO_GRIDDING_CORE
		if (t->font->useAutoHints) {
			err = ag_SetScale( t->hintHandle, t->xPixelsPerEm, t->yPixelsPerEm, &t->xWeightIsOne );
			tsi_Assert( t->mem, err == 0, err );
		}
#endif
#ifdef ENABLE_NATIVE_TT_HINTS
		if ( t->font->t2kTT != NULL )
		{
		int8 non90DegreeTransformation;

			
			if ( ((t->t00 | t->t11) == 0) ||
				 ((t->t01 | t->t10) == 0) )
				non90DegreeTransformation = 0;
			else
				non90DegreeTransformation = 1;

			t->xWeightIsOne = false;

			SetScale_T2KTTClass( (T2KTTClass *)(t->font->t2kTT), t->xPixelsPerEm, t->yPixelsPerEm, non90DegreeTransformation );
		}
#endif

		t->ag_xPixelsPerEm = t->xPixelsPerEm;
		t->ag_yPixelsPerEm = t->yPixelsPerEm;
	}
}
#endif 



#ifdef ENABLE_TTF_FONT
static void scalePoints( register int16 *ooz, register F26Dot6 *z, register int32 n, T2KScaleInfo *si )
{
	register int i;
	register F26Dot6 tmp32;
	register int16 nScale		= si->nScale;
	register int32 dScaleDiv2	= si->dScaleDiv2;


	switch ( si->scaleType ) {
	case T2K_IMULSHIFT:
	{
		register int16 dShift = si->dShift;
		for ( i = 0; i < n; i++ ) {
			tmp32   = ooz[i];
			tmp32  *= nScale;
			tmp32  += dScaleDiv2;
			tmp32 >>= dShift;
			z[i]    = tmp32;
		}
	}
	break; 
	case T2K_IMULDIV:
	{
		register int32 dScale = si->dScale;
		for ( i = 0; i < n; i++ ) {
			tmp32   = ooz[i];
			tmp32  *= nScale;
			if ( tmp32 >= 0 ) {
				tmp32 += dScaleDiv2; tmp32 /= dScale;
			} else {
				tmp32 = -tmp32;
				tmp32 += dScaleDiv2; tmp32 /= dScale;
				tmp32 = -tmp32;
			}
			z[i]    = tmp32;
		}
	}
	break; 
	case T2K_FIXMUL:
	{
		register F16Dot16 fixedScale = si->fixedScale;
		for ( i = 0; i < n; i++ ) {
			z[i] = util_FixMul( fixedScale, ooz[i] );
		}
	}
	break; 

	}
}
#endif 

#ifdef ALGORITHMIC_STYLES
#ifdef ENABLE_POSTHINT_ALGORITHMIC_STYLES

static int IsFlippingTransformation(T2K *t)
{
	int16 ptA;
	F16Dot16 tmpX, tmpY, xPtr[3],yPtr[3];
	F16Dot16 x1, y1, area;
	F16Dot16 t00, t01, t10, t11;

	

	xPtr[0] = 0; xPtr[1] = (F16Dot16)(3<<16); xPtr[2] = (F16Dot16)(7<<16);
	yPtr[0] = 0; yPtr[1] = (F16Dot16)(7<<16); yPtr[2] = (F16Dot16)(3<<16); 
	
	
	t00 = t->t00;
	t01 = t->t01;
	t10 = t->t10;
	t11 = t->t11;

	
	for(ptA = 0; ptA < 3; ptA++)
	{
		tmpX = xPtr[ptA];
		tmpY = yPtr[ptA];

		xPtr[ptA] = util_FixMul( t00, tmpX ) + util_FixMul( t01, tmpY );
		yPtr[ptA] = util_FixMul( t10, tmpX ) + util_FixMul( t11, tmpY );
	}
	
	
	x1 = xPtr[2];
	y1 = yPtr[2];
	area = 0;
	for(ptA = 0; ptA < 3; ptA++)
	{
		area += (F16Dot16)util_FixMul((xPtr[ptA] - x1),(yPtr[ptA] + y1));
		x1 = xPtr[ptA];
		y1 = yPtr[ptA];
	}
	return (int)(area <= 0);

}
#endif
#endif


static void T2K_NewTransformationInternal( T2K *t, int doSetUpNow, int32 xPixelsPerEm, int32 yPixelsPerEm, T2K_TRANS_MATRIX *trans )
{
	t->t00 = trans->t00;
	t->t01 = trans->t01;
	t->t10 = trans->t10;
	t->t11 = trans->t11;

	t->is_Identity =	t->t00 == ONE16Dot16 &&
						t->t01 == 0 &&
						t->t10 == 0 &&
						t->t11 == ONE16Dot16;

	t->xPixelsPerEm = xPixelsPerEm;
	t->yPixelsPerEm = yPixelsPerEm;

	
	t->font->useNativeHints = (uint16)(T2K_NAT_GRID_FIT);
	t->font->useAutoHints   = (uint16)(T2K_GRID_FIT);

#ifdef ENABLE_T2KS
	
	if (t->font->sloc) {
		t->font->useAutoHints   = 1;
		t->font->useNativeHints = 0;
	}
#endif

	t->font->greyScaleLevel = GREY_SCALE_BITMAP_HIGH_QUALITY;

#ifdef ENABLE_STRKCONV
		
		FF_SET_STROKING( t->font,  !(t->xPixelsPerEm <= ENABLE_STRKCONV ||
									 t->yPixelsPerEm <= ENABLE_STRKCONV) );
#else
		
		FF_SET_STROKING( t->font, 1 );
#endif
	
#if defined (ENABLE_BDF) && !defined (ENABLE_WINFNT)
		if(t->font->bdf == NULL)
#elif !defined (ENABLE_BDF) && defined (ENABLE_WINFNT)
		if(t->font->winFnt == NULL)
#elif defined (ENABLE_BDF) && defined (ENABLE_WINFNT)
		if((t->font->bdf == NULL) && (t->font->winFnt == NULL))
#endif 
	{
#ifdef ENABLE_TTF_FONT
		if (doSetUpNow) {
			T2KDoGriddingSetUp(t);

			
			t->font->useNativeHints = 0;
			t->font->useAutoHints   = 0;
		}
#endif 
	}
}

void T2K_TransformXFunits( T2K *t, int16 xValueInFUnits, F16Dot16 *x, F16Dot16 *y )
{
	F16Dot16 x16Dot16, y16Dot16;
	F16Dot16 tmpX;

	x16Dot16 = xValueInFUnits; x16Dot16 <<= 16;
	y16Dot16 = 0;
#ifdef ENABLE_EXTRA_PRECISION
	x16Dot16 = (F16Dot16)(((float)x16Dot16 * t->xMul) + 0.5f);
#else
	x16Dot16 = util_FixMul( x16Dot16, t->xMul );
#endif 
	if ( !t->is_Identity ) {
		tmpX = x16Dot16; 
		x16Dot16 = util_FixMul( t->t00, tmpX ) ;
		y16Dot16 = util_FixMul( t->t10, tmpX ) ;
	}
	*x = x16Dot16;
	*y = y16Dot16;
}

void T2K_TransformYFunits( T2K *t, int16 yValueInFUnits, F16Dot16 *x, F16Dot16 *y )
{
	F16Dot16 x16Dot16, y16Dot16;
	F16Dot16 tmpY;

	x16Dot16 = 0;
	y16Dot16 = yValueInFUnits; y16Dot16 <<= 16;
#ifdef ENABLE_EXTRA_PRECISION
	y16Dot16 = (F16Dot16)(((float)y16Dot16 * t->yMul) + 0.5f);
#else
	y16Dot16 = util_FixMul( y16Dot16, t->yMul );
#endif 
	if ( !t->is_Identity ) {
		tmpY = y16Dot16; 
		x16Dot16 =  + util_FixMul( t->t01, tmpY );
		y16Dot16 =  + util_FixMul( t->t11, tmpY );
	}
	*x = x16Dot16;
	*y = y16Dot16;
}



#ifdef ENABLE_TTF_FONT


static void ConcatFontMatrix( sfntClass *t, T2K_TRANS_MATRIX *trans )
{
#if !defined ENABLE_T1 && !defined ENABLE_CFF
	UNUSED(t);
	UNUSED(trans);
#endif
#ifdef ENABLE_T1
	if ( t->T1 != NULL ) {
	trans->t00 = util_FixMul( t->T1->m00, trans->t00 ) +
				 util_FixMul( t->T1->m10, trans->t01 );
	trans->t10 = util_FixMul( t->T1->m00, trans->t10 ) +
				 util_FixMul( t->T1->m10, trans->t11 );
	trans->t01 = util_FixMul( t->T1->m01, trans->t00 ) +
				 util_FixMul( t->T1->m11, trans->t01 );
	trans->t11 = util_FixMul( t->T1->m01, trans->t10 ) +
				 util_FixMul( t->T1->m11, trans->t11 );
	}
#endif
#ifdef ENABLE_CFF
	if ( t->T2 != NULL ) {
	trans->t00 = util_FixMul( t->T2->topDictData.m00, trans->t00 ) +
				 util_FixMul( t->T2->topDictData.m10, trans->t01 );
	trans->t10 = util_FixMul( t->T2->topDictData.m00, trans->t10 ) +
				 util_FixMul( t->T2->topDictData.m10, trans->t11 );
	trans->t01 = util_FixMul( t->T2->topDictData.m01, trans->t00 ) +
				 util_FixMul( t->T2->topDictData.m11, trans->t01 );
	trans->t11 = util_FixMul( t->T2->topDictData.m01, trans->t10 ) +
				 util_FixMul( t->T2->topDictData.m11, trans->t11 );
	}
#endif
}
#endif 


void T2K_NewTransformation( T2K *t, int doSetUpNow, int32 xRes, int32 yRes, T2K_TRANS_MATRIX *trans_arg, int enableSbits, int *errCode )
{
	F16Dot16 xPointSize, yPointSize;
	F16Dot16 xResRatio, yResRatio;
	int32 xPixelsPerEm, yPixelsPerEm;
	register uint16 UPEM;
#ifdef ENABLE_EXTRA_PRECISION 
	float xpointsize;  
	float ypointsize; 
#endif 

	T2K_TRANS_MATRIX local_trans;
	T2K_TRANS_MATRIX *trans;

	
	trans = &local_trans;

	CLIENT_ASSERT( errCode != NULL );
	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 ) {
		
		tsi_Assert( t->mem, trans_arg != NULL, T2K_ERR_TRANS_IS_NULL );
		tsi_Assert( t->mem, xRes > 0 && yRes > 0, T2K_ERR_RES_IS_NOT_POS );

		
		trans->t00 = trans_arg->t00;
		trans->t01 = trans_arg->t01;
		trans->t10 = trans_arg->t10;
		trans->t11 = trans_arg->t11;

#ifdef ENABLE_TTF_FONT
		
		ConcatFontMatrix( t->font, trans );
#endif 
        
		t->upem = UPEM = GetUPEM( t->font );

		if ( (trans->t10 != 0) && (trans->t01 != 0) ) {
			xPointSize = util_EuclidianDistance( trans->t00, trans->t10 );
			yPointSize = util_EuclidianDistance( trans->t01, trans->t11 );
		} else {
			xPointSize = trans->t00;
			if (xPointSize < 0)
				xPointSize = -xPointSize;

			yPointSize = trans->t11;
			if (yPointSize < 0)
				yPointSize = -yPointSize;
		}

		xResRatio = (xRes << 16) / 72;
		yResRatio = (yRes << 16) / 72;

		xPixelsPerEm = util_FixMul( xPointSize, xResRatio );
		yPixelsPerEm = util_FixMul( yPointSize, yResRatio );
		t->xPixelsPerEm16Dot16 = xPixelsPerEm;
		t->yPixelsPerEm16Dot16 = yPixelsPerEm;
#ifdef ENABLE_EXTRA_PRECISION
		xpointsize = (float) ((float)xPointSize / 65536.0f);
		ypointsize = (float) ((float)yPointSize / 65536.0f);

		
		t->xMul = (float)((((float)xRes * xpointsize) / (float)UPEM) / 72.0f);
		t->yMul = (float)((((float)yRes * ypointsize) / (float)UPEM) / 72.0f);
#else
		t->xMul = util_FixDiv( t->xPixelsPerEm16Dot16, ((int32)(UPEM)) << 16);
		t->yMul = util_FixDiv( t->yPixelsPerEm16Dot16, ((int32)(UPEM)) << 16);
#endif 
		
		xPixelsPerEm += 0x00008000; xPixelsPerEm >>= 16;
		yPixelsPerEm += 0x00008000; yPixelsPerEm >>= 16;

		
		if ( xPixelsPerEm > 0 && yPixelsPerEm > 0 ) {
			trans->t00 = util_FixDiv( trans->t00, xPointSize );
			trans->t10 = util_FixDiv( trans->t10, xPointSize );
			trans->t11 = util_FixDiv( trans->t11, yPointSize );
			trans->t01 = util_FixDiv( trans->t01, yPointSize );
		} else {
			trans->t00 = 0;
			trans->t10 = 0;
			trans->t11 = 0;
			trans->t01 = 0;
		}

		if (t->font != NULL) {
			t->font->xPPEm = xPixelsPerEm;
			t->font->yPPEm = yPixelsPerEm;
		}

		T2K_NewTransformationInternal( t, doSetUpNow, xPixelsPerEm, yPixelsPerEm, trans );
		
#ifdef ENABLE_FRACTIONAL_SIZE
		if(t->bFracSize)
		{
			setT2KScaleFactors(t->xPixelsPerEm16Dot16, UPEM, &t->xScale);
			setT2KScaleFactors(t->yPixelsPerEm16Dot16, UPEM, &t->yScale);
		}
		else
#endif 
		{
			setT2KScaleFactors(xPixelsPerEm << 16, UPEM, &t->xScale);
			setT2KScaleFactors(yPixelsPerEm << 16, UPEM, &t->yScale);
		}
		
		CLIENT_ASSERT( t != NULL && t->font != NULL );

#ifdef ENABLE_DROPOUT_ADAPTATION
		if ( t->tAdapt == NULL ) {
			t->tAdapt = New_dropoutAdaptationClass( t->mem, T2K_GetNumGlyphsInFont(t) );
		}
		setDropoutSize( t->tAdapt, xPixelsPerEm, xPixelsPerEm);
#endif
		{
			int32 minPixelsPerEm = xPixelsPerEm;
			if ( yPixelsPerEm < minPixelsPerEm ) minPixelsPerEm = yPixelsPerEm;
			t->oneHalfFUnit = (minPixelsPerEm << 6) / (UPEM + UPEM);
		}

		t->horizontalFontMetricsAreValid	= false;
		t->verticalFontMetricsAreValid		= false;

#ifdef ENABLE_SBIT
#ifdef ENABLE_PFR
		if ( t->font->PFR != NULL ) {
			t->enableSbits = enableSbits && t->font->PFR->nBmapStrikes
#ifndef ENABLE_SBITS_TRANSFORM
												&& t->is_Identity
#endif 
												;
		}
		else
#endif 
		{
#ifdef ENABLE_BDF
			
			if ( t->font->bdf != NULL )
			{
				enableSbits = true;
			}
#endif 

#ifdef ENABLE_WINFNT
			
			if ( t->font->winFnt != NULL )
			{
				enableSbits = true;
			}
#endif 
			t->enableSbits = enableSbits && T2K_FontSbitsExists(t)
#ifndef ENABLE_SBITS_TRANSFORM
											    && t->is_Identity
#endif 
											    ;
		}
#else
        
#ifdef ENABLE_BDF
        
        if ( t->font->bdf != NULL )
        {
            enableSbits = true;
            t->enableSbits = true;
        }
#else
		UNUSED(enableSbits);
		t->enableSbits = false;
#endif 
#endif 
		{
			T2K_FontWideMetrics hori, vert;
#ifdef ENABLE_TTF_FONT
			int usedOutlines = false;
#endif 

			
			
			
			CLIENT_MEMSET(&hori, 0, sizeof(hori));
			vert = hori;

#ifdef ENABLE_SBIT
			if ( t->enableSbits
#ifdef ENABLE_PFR
				&& (t->font->PFR == NULL)
#endif
								)
			{
#ifdef ENABLE_BDF
				if ( (t->font->bdf != NULL) ) {
					Bdf_GetFontWideMetrics( t, &hori, &vert );
				} else
#endif 

#ifdef ENABLE_WINFNT				
				if ( (t->font->winFnt != NULL) ) {
					WinFnt_GetFontWideMetrics( t, &hori, &vert );
				} else
#endif 
				{
#ifdef ENABLE_TTF_FONT
					hori.underlinePosition		= t->font->post_underlinePosition;
					hori.underlineThickness		= t->font->post_underlinePosition;
					vert.underlinePosition		= 0;
					vert.underlineThickness		= 0;
					GetFontWideSbitMetrics( t->font->bloc, t->font->ebsc, (uint16)xPixelsPerEm, (uint16)yPixelsPerEm, &hori, &vert );
#endif 
				}

				t->horizontalFontMetricsAreValid	= hori.isValid;
				t->verticalFontMetricsAreValid		= vert.isValid;
			}
#endif 
            
#ifdef ENABLE_BDF
            if ( (t->font->bdf != NULL) ) 
            {
                Bdf_GetFontWideMetrics( t, &hori, &vert );
            }
#endif 
            
#ifdef ENABLE_TTF_FONT
			if ( !t->horizontalFontMetricsAreValid &&
				 !t->verticalFontMetricsAreValid )
			{
				GetFontWideOutlineMetrics( t->font, &hori, &vert );
				usedOutlines = true;
			}
#endif 

			if ( hori.isValid )
			{
				t->yAscender 	= hori.Ascender;	t->yAscender	<<= 16;
				t->xAscender 	= 0;
				t->yDescender	= hori.Descender;	t->yDescender	<<= 16;
				t->xDescender	= 0;
				t->yLineGap		= hori.LineGap;		t->yLineGap		<<= 16;
				t->xLineGap		= 0;
				t->xMaxLinearAdvanceWidth	= hori.maxAW;	t->xMaxLinearAdvanceWidth	<<= 16;
				t->yMaxLinearAdvanceWidth	= 0;
				t->caretDx		= hori.caretDx;
				t->caretDy		= hori.caretDy;
				t->yUnderlinePosition = hori.underlinePosition;
				t->yUnderlineThickness = hori.underlineThickness;

				t->horizontalFontMetricsAreValid = true;
#ifdef ENABLE_TTF_FONT
				if ( usedOutlines )
				{
					
					if ( !t->is_Identity )
					{
						F16Dot16 tmpX = t->caretDx;
						F16Dot16 tmpY = t->caretDy;
						t->caretDx = util_FixMul( t->t00, tmpX ) + util_FixMul( t->t01, tmpY );
						t->caretDy = util_FixMul( t->t10, tmpX ) + util_FixMul( t->t11, tmpY );
					}
					T2K_TransformYFunits( t, hori.Ascender,		&t->xAscender,		&t->yAscender);
					T2K_TransformYFunits( t, hori.Descender,	&t->xDescender,		&t->yDescender);
					T2K_TransformYFunits( t, hori.LineGap,		&t->xLineGap,		&t->yLineGap);
					T2K_TransformXFunits( t, (int16)hori.maxAW,
											&t->xMaxLinearAdvanceWidth,
											&t->yMaxLinearAdvanceWidth );

					
					T2K_TransformYFunits( t, hori.underlinePosition,
											&t->xUnderlinePosition,
											&t->yUnderlinePosition);
					T2K_TransformYFunits( t, hori.underlineThickness,
											&t->xUnderlineThickness,
											&t->yUnderlineThickness);
				}
#endif 
			}
			if ( vert.isValid )
			{
				t->vert_xAscender 	= vert.Ascender;	t->vert_xAscender	<<= 16;
				t->vert_yAscender 	= 0;
				t->vert_xDescender	= vert.Descender;	t->vert_xDescender	<<= 16;
				t->vert_yDescender	= 0;
				t->vert_xLineGap	= vert.LineGap;		t->vert_xLineGap	<<= 16;
				t->vert_yLineGap	= 0;
				t->vert_yMaxLinearAdvanceWidth	= vert.maxAW;	t->vert_yMaxLinearAdvanceWidth		<<= 16;
				t->vert_xMaxLinearAdvanceWidth	= 0;
				t->vert_caretDx		= vert.caretDx;
				t->vert_caretDy		= vert.caretDy;
				t->xUnderlinePosition = vert.underlinePosition;
				t->xUnderlineThickness = vert.underlineThickness;

				t->verticalFontMetricsAreValid = true;
#ifdef ENABLE_TTF_FONT
				if ( usedOutlines ) {
					
					if ( !t->is_Identity ) {
						F16Dot16 tmpX = t->vert_caretDx;
						F16Dot16 tmpY = t->vert_caretDy;
						t->vert_caretDx = util_FixMul( t->t00, tmpX ) + util_FixMul( t->t01, tmpY );
						t->vert_caretDy = util_FixMul( t->t10, tmpX ) + util_FixMul( t->t11, tmpY );
					}
					T2K_TransformXFunits( t, vert.Ascender,	&t->vert_xAscender,		&t->vert_yAscender);
					T2K_TransformXFunits( t, vert.Descender,&t->vert_xDescender,	&t->vert_yDescender);
					T2K_TransformXFunits( t, vert.LineGap, 	&t->vert_xLineGap,		&t->vert_yLineGap);
					T2K_TransformYFunits( t, (int16)vert.maxAW,
											&t->vert_xMaxLinearAdvanceWidth,
											&t->vert_yMaxLinearAdvanceWidth );
				}
#endif 
			}
		}
#ifdef ALGORITHMIC_STYLES
#ifdef ENABLE_POSTHINT_ALGORITHMIC_STYLES
		t->isFlippingTx = IsFlippingTransformation(t);
#endif
#endif
	} else {
		
		tsi_EmergencyShutDown( t->mem );
	}
}


#ifdef ENABLE_TTF_FONT
static F26Dot6 scaleValue( T2K *t, F26Dot6 value, int32 ppem )
{
	register int16 UPEM = (int16)t->upem;

	value *= ppem*64;
	value += UPEM>>1;
	value /= UPEM;
	return value;
}
#endif 


static void T2K_PurgeMemoryInternal( register T2K *t, int level )
{
#ifdef ENABLE_TTF_FONT
	Delete_GlyphClass( t->glyph ); 
    t->glyph = NULL;
#endif 
	

	if ( level > 0 ) {
		if ( t->baseAddr != NULL && t->internal_baseAddr ) {
			tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP ); t->baseAddr = NULL;
			if ( level > 99 && tsi_FastSizeN(t->mem, T2K_FB_SC_BITMAP) > 256 ) {
				tsi_FastReleaseN( t->mem, T2K_FB_SC_BITMAP );
			}
			
			t->internal_baseAddr = false;
		}
		if ( t->baseARGB != NULL && t->internal_baseARGB ) {
			tsi_DeAllocMem( t->mem, t->baseARGB ); t->baseARGB = NULL;
			
			t->internal_baseARGB = false;
		}

#ifdef ENABLE_AUTO_GRIDDING_CORE
			if ( level > 1 ) {
				int32 err;
				err = ag_HintEnd( t->hintHandle ); t->hintHandle = NULL;
				t->ag_xPixelsPerEm = t->ag_yPixelsPerEm = -1;
				tsi_Assert( t->mem, err == 0, err  );
			}
#endif
	}
}

void T2K_PurgeMemory( register T2K *t, int level, int *errCode )
{
	CLIENT_ASSERT( errCode != NULL );
	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 ) {
		
		T2K_PurgeMemoryInternal( t, level );
	} else {
		
		tsi_EmergencyShutDown( t->mem );
	}
}


#ifdef ENABLE_TTF_FONT

static void T2K_RenderGlyphInternal( T2K *t, uint32 aCode, int depth, int8 xFracPenDelta, int8 yFracPenDelta, uint8 greyScaleLevel, uint16 cmd )
{
	F26Dot6 *xPtr, *yPtr;
	int pointCount;
	int32 i, n;
	register GlyphClass *glyph;
	int isFigure = false;
	uint16 aw, ah;
	register uint16 UPEM;
	int doNativeHints;
	int doAutoHints;
	int16 agCmd = 0;
	int smart_droput = true;
	int include_stubs = false;

	
	int isTTfont = 0;
	int isT1font = 0;
	int isPFRfont = 0;
	int isStrokeFont = 0;

	int N;

#ifdef ENABLE_NATIVE_TT_HINTS
	int activate_droputcontrol	= true;
#endif

	doNativeHints = cmd & T2K_NAT_GRID_FIT;
	
	if ( doNativeHints )
	{
		
		
		if(cmd & T2K_USE_FRAC_PEN)
		{
			doNativeHints = false;
		}
		
		
		isTTfont = !(t->font->head == NULL ||
					(t->font->head->glyphDataFormat >= 2000 &&
					 t->font->head->glyphDataFormat <= 2002));

#ifdef ENABLE_CFF
		
		isTTfont = isTTfont && (t->font->CFF.offset == 0);
#endif
#ifdef ENABLE_T1
		
		isT1font = (t->font->T1 != NULL);
#endif
#ifdef ENABLE_PFR
		
		isPFRfont = (t->font->PFR != NULL);
#endif
#ifdef ENABLE_T2KS
		
		isStrokeFont = (t->font->head != NULL) && (t->font->head->glyphDataFormat == 2002);
#endif

		
		cmd &= ~T2K_GRID_FIT;

		if (isTTfont)
		{
#ifndef ENABLE_NATIVE_TT_HINTS
			include_stubs = true;
			doNativeHints = false;		
			cmd &= ~T2K_NAT_GRID_FIT;	

#ifdef ENABLE_AUTO_GRIDDING_CORE
			cmd |= T2K_GRID_FIT;		
#endif
#endif 
		}
		else if (isT1font || isPFRfont )
		{
			include_stubs = true;
#ifdef ENABLE_NATIVE_T1_HINTS
			; 
#else
			doNativeHints = false;		
			cmd &= ~T2K_NAT_GRID_FIT;	
#ifdef ENABLE_AUTO_GRIDDING_CORE
			cmd |= T2K_GRID_FIT;		
#endif
#endif
		} else if ( isStrokeFont ) {
			doNativeHints = false; 
			cmd &= ~T2K_NAT_GRID_FIT; 
			CLIENT_ASSERT( !(cmd & T2K_GRID_FIT )); 
		} else {
			doNativeHints = false;
			cmd &= ~T2K_NAT_GRID_FIT;	
#ifdef ENABLE_AUTO_GRIDDING_CORE
			cmd |= T2K_GRID_FIT;		
#endif
		}
	}

#ifdef ENABLE_AUTO_GRIDDING_CORE
	doAutoHints = !doNativeHints && (cmd & (T2K_GRID_FIT | T2K_NAT_GRID_FIT | T2K_Y_ALIGN ));
	agCmd = (int16)(cmd & T2K_Y_ALIGN ? CMD_AUTOGRID_YHEIGHTS : CMD_AUTOGRID_ALL);
#else
	CLIENT_ASSERT(( cmd & (T2K_Y_ALIGN | T2K_GRID_FIT )) == 0 ); 
	agCmd = 0;
	doAutoHints = false;
#endif

	tsi_Assert( t->mem, greyScaleLevel <= GREY_SCALE_BITMAP_EXTREME_QUALITY, T2K_ERR_BAD_GRAY_CMD );

	UPEM = t->upem;
	T2K_PurgeMemoryInternal( t, 1 );
	FF_SET_FONT_SCALE( t->font, t->xScale.fixedScale, t->yScale.fixedScale ); 

#ifdef ENABLE_OPENTYPE_VERT
	if((cmd & T2K_VERT_SUB) && (t->font->otf != NULL))
	{
		uint32 newGIndex;

		newGIndex = applyOTFFeaturesOnGlyph(t->font->otf, t, (uint16)aCode, (uint16)(cmd & T2K_CODE_IS_GINDEX), GSUBPOS_VERT, 1);
		
		if(newGIndex)
		{
			cmd = (uint16)(cmd | T2K_CODE_IS_GINDEX);
			aCode = newGIndex;
		}
	}
#endif 
	
	
	if ( cmd & T2K_CODE_IS_GINDEX ) {
		glyph = GetGlyphByIndex( t->font, aCode, (int8)doNativeHints, &aw, &ah );
		tsi_Assert( t->mem, glyph != NULL, T2K_ERR_GOT_NULL_GLYPH );
		isFigure = IsFigure( t->font, (uint16)aCode );

		
		if ( depth == 0 ) {
			t->glyphIndex = (uint16)aCode;

			
			if (greyScaleLevel == 0)
				t->bitDepth = 1;
			else
				if (t->bitRange255)
					t->bitDepth = 8;
				else
					t->bitDepth = 7;
		}

	} else {
	
		glyph = GetGlyphByCharCode( t->font, aCode, (int8)doNativeHints, &aw, &ah );
		tsi_Assert( t->mem, glyph != NULL, T2K_ERR_GOT_NULL_GLYPH );
		if ( aCode >= '0' && aCode <= '9' ) isFigure = true;
		if ( depth == 0 ) {
			t->glyphIndex = glyph->myGlyphIndex;

#ifdef ENABLE_PCLETTO

		
		if ( t->font->PCLetto && t->font->Vert_Rotate ) {
			T2K_TRANS_MATRIX rot, save;
			int32 save_XPPEM, save_YPPEM;
			uint16 rot_cmd = (uint16)(cmd | T2K_RETURN_OUTLINES | T2K_CODE_IS_GINDEX);

			
			Delete_GlyphClass( glyph );

			
			save_XPPEM = t->xPixelsPerEm;
			save_YPPEM = t->yPixelsPerEm;

			
			t->font->Vert_Rotate = 0;
			t->font->Vertical = 0;

			
			save.t00 = t->t00;
			save.t01 = t->t01;
			save.t10 = t->t10;
			save.t11 = t->t11;

			
			rot.t00 = 0;
			rot.t01 = -save.t00;
			rot.t10 =  save.t11;
			rot.t11 = 0;

			
			T2K_NewTransformationInternal( t, false, t->xPixelsPerEm, t->yPixelsPerEm, &rot );

			
			T2K_RenderGlyphInternal( t, t->glyphIndex, 0, xFracPenDelta, yFracPenDelta, 0, rot_cmd );

			
			T2K_NewTransformationInternal( t, false, save_XPPEM, save_YPPEM, &save );

			
			t->font->Vertical = 1;

			
			t->xAdvanceWidth16Dot16 = t->xLinearAdvanceWidth16Dot16 = -t->fLeft26Dot6 << 10;
			t->fLeft26Dot6 = 0;

			
			if (t->font->PCLetto && t->font->PCLetto->VR) {

				
				t->fLeft26Dot6 = t->font->PCLetto->VR->descender * 64;
				t->fTop26Dot6  = (t->height << 6) + t->fLeft26Dot6;
			}

			
			return;

		}
#endif	

#ifdef ENABLE_COMMON_DEFGLYPH
			
			if(!t->glyphIndex && (t->theCache != NULL)){

				

				t->defGlyfFoundInCache = (void*)t->searchDefGlyf((void*)t->theCache, cmd);

				if(t->defGlyfFoundInCache != NULL){
					t->glyph = glyph;
					T2K_PurgeMemoryInternal( t, 0 );
					return;
				}
			}
#endif	

			if (greyScaleLevel == 0)
				t->bitDepth = 1;
			else
				if (t->bitRange255)
					t->bitDepth = 8;
				else
					t->bitDepth = 7;
		}
	}

	t->glyph = glyph;
	if ( glyph->contourCount < 0 ) {
		GlyphClass *base = NULL;
		uint16 comp_cmd;
		uint16 flags, oredFlags = 0;
		T2K_TRANS_MATRIX save, newbie;
		int32 save_XPPEM, save_YPPEM;
		int32 newT;
		int16 *componentData	= glyph->componentData;	
		uint8 *hintFragment		= glyph->hintFragment;	
		int32 hintLength		= glyph->hintLength;

		glyph->componentData	= NULL;
		glyph->hintFragment		= NULL;
		glyph->hintLength		= 0;

		save.t00 = t->t00;
		save.t01 = t->t01;
		save.t10 = t->t10;
		save.t11 = t->t11;

		save_XPPEM = t->xPixelsPerEm;
		save_YPPEM = t->yPixelsPerEm;

		comp_cmd = (uint8)(cmd & (T2K_GRID_FIT | T2K_Y_ALIGN | T2K_NAT_GRID_FIT | T2K_USE_FRAC_PEN) );
		comp_cmd |= T2K_RETURN_OUTLINES | T2K_CODE_IS_GINDEX;


#define KOREA_EXPERIMENT
#ifdef KOREA_EXPERIMENT
		if ( t->fontCategory == ag_KANJI || (agCmd == CMD_AUTOGRID_YHEIGHTS) ) {
			comp_cmd &= ~(T2K_GRID_FIT | T2K_Y_ALIGN);
		}
#endif
		i = 0;
		do {
			uint32 gIndex;
			int32 arg1, arg2;

			flags  = (uint16)componentData[i++]; oredFlags |= flags;
			gIndex = (uint16)componentData[i++];
			if ( (flags & ARG_1_AND_2_ARE_WORDS) != 0 ) {
				arg1 = componentData[i++];
				arg2 = componentData[i++];
			} else {
				arg1 = componentData[i++];
				if ( flags & ARGS_ARE_XY_VALUES ) {
					arg2 = (int32)((int8)(arg1 & 0xff));
					arg1 >>= 8;
				} else {
					arg2 = arg1 & 0xff;
					arg1 >>= 8;
					arg1 &= 0xff;
				}
			}

			if ( flags & ARGS_ARE_XY_VALUES ) {
				arg1 = scaleValue( t, arg1, t->xPixelsPerEm );
				arg2 = scaleValue( t, arg2, t->yPixelsPerEm );
			}
			if ( (flags & WE_HAVE_A_SCALE) != 0 ) {
				newbie.t00 = ((F16Dot16)componentData[i]) << 2;
				newbie.t01 = 0;
				newbie.t10 = 0;
				newbie.t11 = ((F16Dot16)componentData[i]) << 2;
				i++;
				newT = true;
			} else if ( (flags & WE_HAVE_AN_X_AND_Y_SCALE) != 0 ) {
				newbie.t00 = ((F16Dot16)componentData[i++]) << 2;
				newbie.t01 = 0;
				newbie.t10 = 0;
				newbie.t11 = ((F16Dot16)componentData[i++]) << 2;
				newT = true;
			} else if ( (flags & WE_HAVE_A_TWO_BY_TWO) != 0 ) {
				newbie.t00 = ((F16Dot16)componentData[i++]) << 2;
				newbie.t10 = ((F16Dot16)componentData[i++]) << 2;
				newbie.t01 = ((F16Dot16)componentData[i++]) << 2;
				newbie.t11 = ((F16Dot16)componentData[i++]) << 2;
				newT = true;
			} else {
				newbie.t00 = ONE16Dot16;
				newbie.t01 = 0;
				newbie.t10 = 0;
				newbie.t11 = ONE16Dot16;
				newT = true;
			}

			if ( newT ) {
				T2K_NewTransformationInternal( t, false, t->xPixelsPerEm, t->yPixelsPerEm, &newbie );
			}

			T2K_RenderGlyphInternal( t, gIndex, depth+1, xFracPenDelta, yFracPenDelta, 0, comp_cmd );

			if ( newT ) {
				T2K_NewTransformationInternal( t, false, save_XPPEM, save_YPPEM, &save );
			}

			Add_GlyphClass( &base, t->glyph, flags, arg1, arg2 );
			if ( base != t->glyph ) {
				Delete_GlyphClass( t->glyph );
			}

			t->glyph = NULL;

		} while ( flags & MORE_COMPONENTS );

		t->glyph = glyph = base;

		tsi_FastDeAllocN( t->mem, glyph->hintFragment, T2K_FB_HINTS );
		glyph->hintFragment		= hintFragment; 
		glyph->hintLength		= hintLength;
		tsi_DeAllocMem( t->mem, componentData );
		xPtr = glyph->x;
		yPtr = glyph->y;
		pointCount = glyph->pointCount; n = pointCount + SbPtCount;

		if ( !(oredFlags & USE_MY_METRICS) ) {
			glyph->oox[glyph->pointCount + 0] = 0;
			glyph->oox[glyph->pointCount + 1] = (int16)(glyph->oox[t->glyph->pointCount + 0] + aw);
			glyph->x[glyph->pointCount + 1]   = scaleValue( t, glyph->oox[glyph->pointCount + 1], t->xPixelsPerEm );
			if (cmd & (T2K_GRID_FIT | T2K_NAT_GRID_FIT) ) {
				glyph->x[glyph->pointCount + 1] += 32;
				glyph->x[glyph->pointCount + 1] &= ~63;
			}
			glyph->x[glyph->pointCount + 0]   = 0; 
		}

#ifdef KOREA_EXPERIMENT
		if ( (cmd & T2K_NAT_GRID_FIT) || (agCmd == CMD_AUTOGRID_YHEIGHTS) || (t->fontCategory == ag_KANJI && doAutoHints ) 
#if defined(ALGORITHMIC_STYLES) && defined(ENABLE_POSTHINT_ALGORITHMIC_STYLES) && defined(ENABLE_CHECK_CONTOUR_DIRECTION)
			 
			|| (t->font->StyleFunc)
#endif
			) {
			
			register F26Dot6 tmpX, tmpY;
			register F16Dot16 xMul = util_FixDiv( UPEM, t->xPixelsPerEm*64 );
			register F16Dot16 yMul = util_FixDiv( UPEM, t->yPixelsPerEm*64 );

			pointCount = glyph->pointCount;
			n		   = pointCount + SbPtCount;
			for ( i = 0; i < n; i++ ) {
				tmpX = xPtr[i];
				tmpY = yPtr[i];
				tmpX = util_FixMul( tmpX, xMul );
				tmpY = util_FixMul( tmpY, yMul );
				glyph->oox[i] = (int16)tmpX;
				glyph->ooy[i] = (int16)tmpY;
			}
#ifdef ENABLE_NATIVE_TT_HINTS
				if ( doNativeHints && isTTfont) {
					GridOutline_T2KTTClass( (T2KTTClass *)t->font->t2kTT, glyph );
				}
#endif
#ifdef ENABLE_AUTO_GRIDDING_CORE
				if ( doAutoHints ) {
					int32 err;
					ag_ElementType elem;

					T2KDoGriddingSetUp( t );
					elem.contourCount   = glyph->contourCount;
					tsi_Assert( t->mem, pointCount <= 32000, T2K_ERR_TOO_MANY_POINTS  );

					elem.pointCount 	= (int16)glyph->pointCount;
					elem.sp 			= glyph->sp;
					elem.ep 			= glyph->ep;
					elem.oox 			= glyph->oox;
					elem.ooy 			= glyph->ooy;
					elem.onCurve 		= glyph->onCurve;
					elem.x 				= xPtr;
					elem.y 				= yPtr;
					
					err = ag_AutoGridOutline( t->hintHandle, &elem, agCmd, (int16)isFigure, glyph->curveType, (int16)(greyScaleLevel > BLACK_AND_WHITE_BITMAP), SbPtCount );
					if ( err == CMD_AUTOGRID_YHEIGHTS_DISABLED ) {
						err = 0;
						scalePoints(glyph->ooy, yPtr, n, &t->yScale );
					}
					tsi_Assert( t->mem, err == 0, err  );
				}
#endif 
		}
#endif 
	} else {
		pointCount	= glyph->pointCount;
		n			= pointCount + SbPtCount;
		xPtr		= glyph->x;
		yPtr		= glyph->y;

#ifdef ENABLE_T2KE
		if ( t->font != NULL && t->font->T2KE != NULL && t->font->T2KE->properties[T2KE_PROP_HINTS_DISABLED] != 0 ) {
			cmd &= ~(T2K_GRID_FIT | T2K_Y_ALIGN | T2K_NAT_GRID_FIT);
		}
#endif
		if ( (doNativeHints || doAutoHints) && (pointCount > 0) ) {
			;
			
			if(!(cmd & T2K_USE_FRAC_PEN))
			{
#ifdef ENABLE_NATIVE_TT_HINTS
				if ( doNativeHints && isTTfont) {
					
					scalePoints(glyph->oox, xPtr, n, &t->xScale );
					scalePoints(glyph->ooy, yPtr, n, &t->yScale );
					GridOutline_T2KTTClass( (T2KTTClass *)t->font->t2kTT, glyph );
				}
#endif
				
#ifdef ENABLE_NATIVE_T1_HINTS
#ifdef ENABLE_T1
				if ( doNativeHints && isT1font) {
					
					
					SetScale_FFT1HintClass( t->font->ffhint, t->xPixelsPerEm, t->yPixelsPerEm );
					
					SetupGlobalHints(t->font->ffhint,
									 t->font->T1->numBlueValues,
									 t->font->T1->BlueFuzz,
									 t->font->T1->BlueScale,
									 t->font->T1->BlueShift,
									 t->font->T1->BlueValues,
									 t->font->T1->StdVW,
									 t->font->T1->StdHW,
									 t->font->T1->StemSnapV,
									 t->font->T1->StemSnapH,
									 t->font->T1->numStemSnapV,
									 t->font->T1->numStemSnapH
									 );
					
					ApplyHints_FFT1HintClass( t->font->ffhint, (int16)pointCount, (int16)SbPtCount, glyph );
				}
#endif
#endif
				
#ifdef ENABLE_NATIVE_T1_HINTS
#ifdef ENABLE_PFR
				if ( doNativeHints && isPFRfont) {
					
					SetScale_FFT1HintClass( t->font->ffhint, t->xPixelsPerEm, t->yPixelsPerEm );
					
					SetupGlobalHints(t->font->ffhint,
									 t->font->PFR->numBlueValues,
									 t->font->PFR->BlueFuzz,
									 t->font->PFR->BlueScale,
									 t->font->PFR->BlueShift,
									 t->font->PFR->BlueValues,
									 t->font->PFR->StdVW,
									 t->font->PFR->StdHW,
									 t->font->PFR->StemSnapV,
									 t->font->PFR->StemSnapH,
									 t->font->PFR->nStemSnapV,
									 t->font->PFR->nStemSnapH
									 );
					
					ApplyHints_FFT1HintClass( t->font->ffhint, (int16)pointCount, (int16)SbPtCount, glyph );
				}
#endif
#endif
			}
#ifdef ENABLE_AUTO_GRIDDING_CORE
			if (doAutoHints ) {
				int32 err;
				ag_ElementType elem;
				
				T2KDoGriddingSetUp( t );
				elem.contourCount   = glyph->contourCount;
				tsi_Assert( t->mem, pointCount <= 32000, T2K_ERR_TOO_MANY_POINTS  );
				
				elem.pointCount 	= (int16)pointCount;
				elem.sp 			= glyph->sp;
				elem.ep 			= glyph->ep;
				elem.oox 			= glyph->oox;
				elem.ooy 			= glyph->ooy;
				elem.onCurve 		= glyph->onCurve;
				elem.x 				= xPtr;
				elem.y 				= yPtr;
				
				
				scalePoints(glyph->oox, xPtr, n, &t->xScale );
				
				if ( agCmd != CMD_AUTOGRID_YHEIGHTS )
					scalePoints(glyph->ooy, yPtr, n, &t->yScale );
				
				err = ag_AutoGridOutline( t->hintHandle, &elem, agCmd, (int16)isFigure, glyph->curveType, (int16)(greyScaleLevel > BLACK_AND_WHITE_BITMAP), SbPtCount );
				if ( err == CMD_AUTOGRID_YHEIGHTS_DISABLED ) {
					err = 0;
					scalePoints(glyph->ooy, yPtr, n, &t->yScale );
				}
				
				tsi_Assert( t->mem, err == 0, err  );
			}
#endif 
		} else  {
			
			scalePoints(glyph->oox, xPtr, n, &t->xScale );
			scalePoints(glyph->ooy, yPtr, n, &t->yScale );
		}

		if ( !doNativeHints && (cmd & T2K_USE_FRAC_PEN) ) {
			
			if ( xFracPenDelta != 0 ) {
				for ( i = 0; i < pointCount; i++ ) {
					xPtr[i] += xFracPenDelta;
				}
			}
			if ( yFracPenDelta != 0 ) {
				for ( i = 0; i < pointCount; i++ ) {
					yPtr[i] -= yFracPenDelta;
				}
			}
		}
	}
	
	t->xLinearAdvanceWidth16Dot16 = aw;
	t->xLinearAdvanceWidth16Dot16 <<= 16;
	t->yLinearAdvanceWidth16Dot16 = 0;

	t->vert_yLinearAdvanceWidth16Dot16 = ah;
	t->vert_yLinearAdvanceWidth16Dot16 <<= 16;
	t->vert_xLinearAdvanceWidth16Dot16 = 0;

	if ( depth == 0 ) {
		int xMicroPosition = (cmd & (T2K_TV_MODE | T2K_LCD_MODE)) && !doNativeHints;
		{
			register F26Dot6 error = xPtr[pointCount]; 
			if ( error != 0 ) {
				for ( i = 0; i < n; i++ ) {
					xPtr[i] -= error;
				}
			}
			error = yPtr[pointCount]; 
			if ( error != 0 ) {
				for ( i = 0; i < n; i++ ) {
					yPtr[i] -= error;
				}
			}
		}

		if ( !(cmd & T2K_USE_FRAC_PEN) ) {
			
			F26Dot6 x1Old, x1New;
			F26Dot6 x2Old, x2New;
			F26Dot6 wOld, wNew;
			x1Old 	= xPtr[pointCount];
			x2Old 	= xPtr[pointCount+1];
			wOld	= x2Old - x1Old;

			x1New	= x1Old;					
			wNew	= wOld;

			x1New	+=  32; x1New &= ~63; 		
			wNew	+=  32; wNew &= ~63;
			x2New	= x1New + wNew;

			xPtr[pointCount] 	= x1New;		
			xPtr[pointCount+1]  = x2New;		

			if ( xMicroPosition && pointCount > 0 ) {
				F26Dot6 xShift = (x1New - x1Old + x2New - x2Old) >> 1; ;

				if ( xShift != 0 ) {
					for ( i = 0; i < pointCount; i++ ) {
						xPtr[i] += xShift;
					}
				}
			}
		}
	}

	{
#ifdef ENABLE_EXTRA_PRECISION
		
		t->xLinearAdvanceWidth16Dot16		= (F16Dot16)(((float)t->xLinearAdvanceWidth16Dot16 * t->xMul) + 0.5f);
		t->vert_yLinearAdvanceWidth16Dot16	= (F16Dot16)(((float)t->vert_yLinearAdvanceWidth16Dot16 * t->yMul) + 0.5f);
#else
		t->xLinearAdvanceWidth16Dot16		= util_FixMul( t->xLinearAdvanceWidth16Dot16, t->xMul );
		t->vert_yLinearAdvanceWidth16Dot16	= util_FixMul( t->vert_yLinearAdvanceWidth16Dot16, t->yMul );
#endif 

		
		xPtr[pointCount]   <<= 10;
		yPtr[pointCount]   <<= 10;
		xPtr[pointCount+1] <<= 10;
		yPtr[pointCount+1] <<= 10;

#if SbPtCount >= 4
		xPtr[pointCount+2] <<= 10;
		yPtr[pointCount+2] <<= 10;
		xPtr[pointCount+3] <<= 10;
		yPtr[pointCount+3] <<= 10;
#endif
	}

	if ( !t->is_Identity  ) {
		F16Dot16 t00 = t->t00;
		F16Dot16 t01 = t->t01;
		F16Dot16 t10 = t->t10;
		F16Dot16 t11 = t->t11;
		register F26Dot6 tmpX, tmpY;

		if ( t01 == 0 && t10 == 0 ) {
			for ( i = 0; i < n; i++ ) {
				tmpX = xPtr[i]; tmpY = yPtr[i];
				xPtr[i] = util_FixMul( t00, tmpX ) + 0;
				yPtr[i] = 0 + util_FixMul( t11, tmpY );
			}
		} else {
			for ( i = 0; i < n; i++ ) {
				tmpX = xPtr[i]; tmpY = yPtr[i];
				xPtr[i] = util_FixMul( t00, tmpX ) + util_FixMul( t01, tmpY );
				yPtr[i] = util_FixMul( t10, tmpX ) + util_FixMul( t11, tmpY );
			}
		}
		tmpX = t->xLinearAdvanceWidth16Dot16; 
		t->xLinearAdvanceWidth16Dot16 = util_FixMul( t00, tmpX ) ;
		t->yLinearAdvanceWidth16Dot16 = util_FixMul( t10, tmpX ) ;

		; tmpY = t->vert_yLinearAdvanceWidth16Dot16;
		t->vert_xLinearAdvanceWidth16Dot16 =  util_FixMul( t01, tmpY );
		t->vert_yLinearAdvanceWidth16Dot16 =  util_FixMul( t11, tmpY );
	}
	t->xAdvanceWidth16Dot16	= xPtr[pointCount+1] - xPtr[pointCount];
	t->yAdvanceWidth16Dot16	= yPtr[pointCount+1] - yPtr[pointCount];

#if SbPtCount >= 4
	t->vert_xAdvanceWidth16Dot16	= -(xPtr[pointCount+3] - xPtr[pointCount+2]);
	t->vert_yAdvanceWidth16Dot16	= -(yPtr[pointCount+3] - yPtr[pointCount+2]);
#endif

	
	xPtr[pointCount]   >>= 10;
	yPtr[pointCount]   >>= 10;
	xPtr[pointCount+1] >>= 10;
	yPtr[pointCount+1] >>= 10;

#if SbPtCount >= 4
	xPtr[pointCount+2] >>= 10;
	yPtr[pointCount+2] >>= 10;
	xPtr[pointCount+3] >>= 10;
	yPtr[pointCount+3] >>= 10;
#endif

	
	t->baseARGB = NULL;
	t->baseAddr = NULL;
	t->rowBytes = 0;
	t->width = 0;
	t->height = 0;
	t->fTop26Dot6 = 0;
	t->fLeft26Dot6 = 0;
	t->vert_fTop26Dot6 = 0;
	t->vert_fLeft26Dot6 = 0;

	glyph->dropOutControl = true;
	{
		int32 maxSize = 32;
#ifdef ENABLE_NATIVE_TT_HINTS
		if ( doNativeHints  && isTTfont && (t->font->t2kTT != NULL)) {
			if ( t->is_Identity ) {
				if ( (t->font->t2kTT->globalGS.localParBlock.scanControl & 0xff ) != 0xff ) {
					maxSize = t->font->t2kTT->globalGS.localParBlock.scanControl & 0xff;
				}
				
				if ( t->font->t2kTT->globalGS.localParBlock.scanControl & (2<<12) ) {
					maxSize = 0;
				}
			}
			activate_droputcontrol	= (t->font->t2kTT->globalGS.localParBlock.scanControl & ACTIVATE_DROPOUTCONTROL) ? true : false;
			smart_droput 			= (t->font->t2kTT->globalGS.localParBlock.scanControl & SMART_DROPOUT) ? true : false;
			include_stubs 			= (t->font->t2kTT->globalGS.localParBlock.scanControl & INCLUDE_STUBS) ? true : false;
			glyph->dropOutControl   = (int8)((int32)glyph->dropOutControl && activate_droputcontrol);

		}
#endif
		if ( t->xPixelsPerEm > maxSize ) {
			glyph->dropOutControl = false;
		}
	}
#ifdef ALGORITHMIC_STYLES
#ifdef ENABLE_POSTHINT_ALGORITHMIC_STYLES
	if( !depth && t->xScale.nScale && t->yScale.nScale && t->font->StyleFunc)
	{
		t->font->StyleFunc(t, t->mem, t->font->fontType, UPEM, t->font->params);
		xPtr = glyph->x;
		yPtr = glyph->y;

		pointCount = glyph->pointCount;
	}
#endif
#endif

	if ( cmd & T2K_SCAN_CONVERT && glyph->pointCount > 0 ) {
#ifdef ENABLE_STRKCONV
		ffStrkConv *sk = NULL;
#endif
		tsiScanConv *sc = NULL;
#ifdef ENABLE_T2KE
		tsiColorScanConv *scc = NULL;
#endif

		int8 xWeightIsOne = (int8)(t->xWeightIsOne && (cmd & T2K_GRID_FIT) && t->ag_xPixelsPerEm <= 24);

		if ( glyph->colorPlaneCount > 0 ) {
#ifdef ENABLE_T2KE
			CLIENT_ASSERT( t->font->T2KE != NULL );
			scc = tsi_NewColorScanConv( t->mem, (void*)t->font->T2KE, (void*)t, glyph->contourCount, glyph->sp, glyph->ep,
									glyph->colors, glyph->colorPlaneCount,
									xPtr, yPtr, (int8*)glyph->onCurve, greyScaleLevel, glyph->oox, glyph->ooy, t->upem, t->oneHalfFUnit );
			MakeColorBits( scc, greyScaleLevel, xWeightIsOne, (int8)(cmd & T2K_SKIP_SCAN_BM), t->GetCacheMemory, t->theCache );
			t->internal_baseARGB = scc->internal_baseARGB;
			t->width			 = scc->right  - scc->left;
			t->height			 = scc->bottom - scc->top;
			t->fTop26Dot6		 = scc->fTop26Dot6;
			t->fLeft26Dot6		 = scc->fLeft26Dot6;
			t->vert_fTop26Dot6	 = scc->fTop26Dot6;
			t->vert_fLeft26Dot6	 = scc->fLeft26Dot6;
			t->rowBytes			 = scc->rowBytes;
#else
			CLIENT_ASSERT( false );
#endif
		} else {
			int8 xDropOutControl, yDropOutControl;

#ifdef ENABLE_DROPOUT_ADAPTATION
			uint32 gIndex = T2K_GetGlyphIndexFast(t);
#endif

			xDropOutControl = yDropOutControl = glyph->dropOutControl;

#ifdef ENABLE_DROPOUT_ADAPTATION
			if ( greyScaleLevel == 0 && t->is_Identity  && xDropOutControl ) {
				if ( !needXDropout( t->tAdapt, gIndex )) xDropOutControl = false;
				if ( !needYDropout( t->tAdapt, gIndex )) yDropOutControl = false;
			}
#endif
#ifdef ENABLE_STRKCONV
			if ( t->font->head != NULL && t->font->head->glyphDataFormat == 2002 && !t->font->strokeGlyph )  {
				int32 xRadius, yRadius, radius;

				CLIENT_ASSERT( t->font->ffst != NULL );
				radius = t->font->ffst->minRadius + util_FixMul( t->font->currentCoordinate[0], t->font->ffst->maxRadius - t->font->ffst->minRadius );
				xRadius = util_FixMul( radius, t->font->xScale );
				yRadius = util_FixMul( radius, t->font->yScale );

#ifdef ENABLE_EXTENDED_LCD_OPTION
				
				if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ||
					 (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {
					F26Dot6 a, b;
					xRadius *= 3;
					N = glyph->ep[ glyph->contourCount - 1] + 1;
					for ( i = 0 ; i < N ; i++ ) {
						a = xPtr[i];
						b = a+a+a;
						xPtr[i] = b;
					}
					a = t->fLeft26Dot6;
					b = a+a+a;
					t->fLeft26Dot6 = b;
					a = t->vert_fLeft26Dot6;
					b = a+a+a;
					t->vert_fLeft26Dot6 = b;
				}
				
				else if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ||
						  (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {
						F26Dot6 a, b;
						N = glyph->ep[ glyph->contourCount - 1] + 1;
						yRadius *= 3;
						for ( i = 0 ; i < N ; i++ ) {
							a = yPtr[i];
							b = a+a+a;
							yPtr[i] = b;
						}
						a = t->fTop26Dot6;
						b = a+a+a;
						t->fTop26Dot6 = b;
						a = t->vert_fTop26Dot6;
						b = a+a+a;
						t->vert_fTop26Dot6 = b;
					}
#endif 

				sk = ff_NewStrkConv( t->mem, glyph->contourCount, glyph->sp, glyph->ep,
										xPtr, yPtr, (int8*)glyph->onCurve );
				if ( t->okForBitCreationToTalkToCache ) {
					MakeStrkBits( sk, (int8)(cmd & T2K_SKIP_SCAN_BM), t->GetCacheMemory, t->theCache, t->bitRange255, t->remapBits, xRadius, yRadius );
				} else {
					MakeStrkBits( sk, (int8)(cmd & T2K_SKIP_SCAN_BM), NULL, NULL ,t->bitRange255, t->remapBits, xRadius, yRadius);
				}
				t->internal_baseAddr = sk->internal_baseAddr;
				t->width			 = sk->right  - sk->left;
				t->height			 = sk->bottom - sk->top;
				t->fTop26Dot6		 = sk->fTop26Dot6;
				t->fLeft26Dot6		 = sk->fLeft26Dot6;
				t->vert_fTop26Dot6	 = sk->fTop26Dot6;
				t->vert_fLeft26Dot6	 = sk->fLeft26Dot6;
				t->rowBytes			 = sk->rowBytes;
			} else
#endif
			{

#ifdef TEST_CURVE_CONVERSION_CODE
				glyph = FF_ConvertGlyphSplineTypeInternal( glyph, 2 );
				xPtr = glyph->x;yPtr = glyph->y;pointCount = glyph->pointCount;
				CLIENT_ASSERT( false );
#endif

				int32 extraDimension = 0;

#ifdef ENABLE_EXTENDED_LCD_OPTION
				if ( cmd & T2K_LCD_MODE && (cmd & EXT_VER_RGB) == 0 && (cmd & EXT_VER_BGR) == 0 ) {
					extraDimension = 1; 
				}
				else if ( (cmd & EXT_VER_RGB ) == EXT_VER_RGB ||
						(cmd & EXT_VER_BGR ) == EXT_VER_BGR ) {
					extraDimension = 2; 
				}
#endif
				if ( (cmd & EXT_VER_RGB ) != EXT_VER_RGB &&
					 (cmd & EXT_VER_BGR ) != EXT_VER_BGR ) {
					if ( cmd & T2K_LCD_MODE )
						extraDimension = 1; 
					}

#ifdef ENABLE_EXTENDED_LCD_OPTION
				
				if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ||
					 (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {
					F26Dot6 a, b;
					N = glyph->ep[ glyph->contourCount - 1] + 1;
					for ( i = 0 ; i < N ; i++ ) {
						a = xPtr[i];
						b = a+a+a;
						xPtr[i] = b;
					}
					a = t->fLeft26Dot6;
					b = a+a+a;
					t->fLeft26Dot6 = b;
					a = t->vert_fLeft26Dot6;
					b = a+a+a;
					t->vert_fLeft26Dot6 = b;
				}
				
				else if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ||
						  (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {
						F26Dot6 a, b;
						N = glyph->ep[ glyph->contourCount - 1] + 1;
						for ( i = 0 ; i < N ; i++ ) {
							a = yPtr[i];
							b = a+a+a;
							yPtr[i] = b;
						}
						a = t->fTop26Dot6;
						b = a+a+a;
						t->fTop26Dot6 = b;
						a = t->vert_fTop26Dot6;
						b = a+a+a;
						t->vert_fTop26Dot6 = b;
					}
#endif 

				
				if ( t->expandXOutlinesBy3 == 1 ) {
					N = glyph->ep[ glyph->contourCount - 1 ] + 1;

					for ( i = 0; i < N; i++ ) {
						F26Dot6 a = xPtr[i];
						F26Dot6 b = a+a+a;
						xPtr[i] = b;
					}
				} else {
					if ( t->expandYOutlinesBy3 == 1 ) {
						N = glyph->ep[ glyph->contourCount - 1 ] + 1;

						for ( i = 0; i < N; i++ ) {
							F26Dot6 a = yPtr[i];
							F26Dot6 b = a+a+a;
							yPtr[i] = b;
						}
					}
				}

				sc = tsi_NewScanConv( t->mem, glyph->contourCount,
										glyph->sp, glyph->ep,
										xPtr, yPtr,
										(int8*)glyph->onCurve, greyScaleLevel,
										(int8)glyph->curveType,
										xDropOutControl, yDropOutControl,
										smart_droput, include_stubs, t->oneHalfFUnit,
										t->force_same_bm_size);

				if (t->okForBitCreationToTalkToCache) {
					MakeBits( sc, xWeightIsOne, (int8)(cmd & T2K_SKIP_SCAN_BM), t->GetCacheMemory,
								t->theCache, t->bitRange255, t->remapBits, extraDimension );
				} else {
					MakeBits( sc, xWeightIsOne, (int8)(cmd & T2K_SKIP_SCAN_BM), NULL, NULL ,
								t->bitRange255, t->remapBits, extraDimension );
				}

				t->internal_baseAddr = sc->internal_baseAddr;
				t->width			 = sc->right  - sc->left;
				t->height			 = sc->bottom - sc->top;
				t->fTop26Dot6		 = sc->fTop26Dot6;
				t->fLeft26Dot6		 = sc->fLeft26Dot6;
				t->vert_fTop26Dot6	 = sc->fTop26Dot6;
				t->vert_fLeft26Dot6	 = sc->fLeft26Dot6;
				t->rowBytes			 = sc->rowBytes;
#ifdef ENABLE_PSEUDOFONT_SUPPORT
				if( t->font->PFR &&
					t->font->PFR->bFleftCorrection)
				{
					F26Dot6 fleftCorrection;
					{
						scalePoints(&(glyph->fleftCorrection),&fleftCorrection,1,&t->xScale);
						t->fLeft26Dot6 -= fleftCorrection;
						if(cmd& T2K_RETURN_OUTLINES)
						{
							int k;						
							for(k = 0; k < glyph->pointCount; k++)
							{
								xPtr[k] -= fleftCorrection;
							}
						}
					}
				}
#endif

#ifdef ENABLE_DROPOUT_ADAPTATION
				if ( greyScaleLevel == 0 &&
					 t->is_Identity &&
					 !(cmd & T2K_SKIP_SCAN_BM) ) {
					if ( !sc->weDidXDropouts ) xDropoutNotUsed( t->tAdapt, gIndex );
					if ( !sc->weDidYDropouts ) yDropoutNotUsed( t->tAdapt, gIndex );
				}
#endif
			}
		}
		{
			
			t->vert_fLeft26Dot6	 = t->vert_fLeft26Dot6 - xPtr[pointCount+2];
			t->vert_fTop26Dot6	 = t->vert_fTop26Dot6  - yPtr[pointCount+2];
		}

		if ( glyph->colorPlaneCount > 0 ) {
#ifdef ENABLE_T2KE
			t->baseARGB = scc->baseARGB; scc->baseARGB = NULL; 
			t->baseAddr = NULL;
#else
			CLIENT_ASSERT( false );
#endif
		} else {
#ifdef ENABLE_STRKCONV
			if ( sk != NULL ) {
				t->baseAddr = sk->baseAddr; sk->baseAddr = NULL; 
			} else
#endif
			{
				t->baseAddr = sc->baseAddr; sc->baseAddr = NULL; 
			}
			t->baseARGB = NULL;
		}

		
		if ( (i=xPtr[pointCount]) != 0 ) {
			t->fLeft26Dot6 -= i;
		}
		if ( (i=yPtr[pointCount]) != 0 ) {
			t->fTop26Dot6 -= i;
		}

		t->fLeft26Dot6 &= ~63;
		t->fTop26Dot6  &= ~63;

#ifdef ENABLE_T2KE
		tsi_DeleteColorScanConv( scc );
#endif
		tsi_DeleteScanConv( sc );
#ifdef ENABLE_STRKCONV
		ff_DeleteStrkConv( sk );
#endif
	}

	if ( cmd & T2K_RETURN_OUTLINES ) {
		;
	} else {
		T2K_PurgeMemoryInternal( t, 0 );
	}
}
#endif 

#if (defined ENABLE_T1) && (defined ENABLE_CFF) && (defined ENABLE_T2KE) && (defined ENABLE_T2KS)
int32 T2K_GetNumAxes(T2K *t)
{
	int32 numAxes = 0;

	CLIENT_ASSERT( t->font != NULL );

#if !defined ENABLE_T1 && !defined ENABLE_CFF && !defined ENABLE_T2KE && !defined ENABLE_T2KS
	UNUSED( t );
#endif

#ifdef ENABLE_T1
	if ( t->font->T1 != NULL ) {
		numAxes = t->font->T1->numAxes;
	}
#endif
#ifdef ENABLE_CFF
	if ( t->font->T2 != NULL ) {
		numAxes = t->font->T2->topDictData.numAxes;
	}
#endif
#ifdef ENABLE_T2KE
	if ( t->font->T2KE != NULL ) {
		numAxes = t->font->T2KE->numAxes;
	}
#endif
#ifdef ENABLE_T2KS
	if ( t->font->head != NULL && t->font->head->glyphDataFormat == 2002 ) {
		CLIENT_ASSERT( t->font->ffst != NULL );
		numAxes = t->font->ffst->numAxes;
	}
#endif

	
	return numAxes; 
}

F16Dot16 T2K_GetAxisGranularity(T2K *t, int32 n)
{
	F16Dot16 granularity = ONE16Dot16;

	CLIENT_ASSERT( t->font != NULL );
	CLIENT_ASSERT( n >= 0 && n < T2K_GetNumAxes( t ) );

#ifdef ENABLE_T2KE
	if ( t->font->T2KE != NULL ) {
		granularity = t->font->T2KE->granularity[n];
	}
#else
	UNUSED( t );
	UNUSED( n );
#endif
	return granularity; 
}

F16Dot16 T2K_GetCoordinate(T2K *t, int32 n )
{
	F16Dot16 coordinate;

	CLIENT_ASSERT( t->font != NULL );
	CLIENT_ASSERT( n >= 0 && n < T2K_GetNumAxes( t ) );

#ifdef ENABLE_T2KE
	if ( t->font->T2KE != NULL ) {
		coordinate = t->font->T2KE->currentCoordinate[n];
	}
#else
#ifdef ENABLE_T2KS
		coordinate = t->font->currentCoordinate[n];
#else
		UNUSED( t );
		UNUSED( n );
		coordinate = 0;
#endif
#endif
	return coordinate; 
}

void T2K_SetCoordinate(T2K *t, int32 n, F16Dot16 value )
{

	CLIENT_ASSERT( t->font != NULL );
	CLIENT_ASSERT( n >= 0 && n < T2K_GetNumAxes( t ) );

#ifdef ENABLE_T2KE
	if ( t->font->T2KE != NULL ) {
		t->font->T2KE->currentCoordinate[n] = value;
	}
#else
#ifdef ENABLE_T2KS
		t->font->currentCoordinate[n] = value;
#else
		UNUSED( t );
		UNUSED( n );
		UNUSED( value );
#endif
#endif
}
#endif 


#ifdef ENABLE_SBIT

int T2K_GlyphSbitsExists( T2K *t, uint16 glyphIndex, int *errCode  )
{
	int result = false; 

	uint16 ppemX = (uint16)t->xPixelsPerEm;
	uint16 ppemY = (uint16)t->yPixelsPerEm;
	CLIENT_ASSERT( errCode != NULL );

	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 ) {
		
		tsi_Assert( t->mem, t->mem->state == T2K_STATE_ALIVE, T2K_ERR_USE_PAST_DEATH );
		
		if ( t->is_Identity && t->font->bloc != NULL && t->font->bdatOffset != 0 ) {
			result = FindGlyph_blocClass( t->font->bloc, t->font->ebsc,
											t->font->in, glyphIndex,
											ppemX, ppemY, &(t->font->bloc->gInfo) );
		}
	} else {
		
		tsi_EmergencyShutDown( t->mem );
	}
	return result; 
}


void T2K_SetEBBitDepth( T2K *scaler, uint8 bitDepth )
{
	if ( scaler->font ) {
		
		if ( scaler->font->bloc ) {
			scaler->font->bloc->requestedBitDepth = (uint8)bitDepth;
		}
#ifdef ENABLE_BDF
		else if ( scaler->font->bdf )
			scaler->font->bdf->requestedBitDepth = (uint8)bitDepth;
#endif 

#ifdef ENABLE_WINFNT
		else if ( scaler->font->winFnt )
			scaler->font->winFnt->requestedBitDepth = (uint8)bitDepth;
#endif 
	}
}


static int32 T2K_GetSbits(T2K *scaler, int32 aCode, uint8 greyScaleLevel, uint16 cmd
#ifdef ENABLE_SBITS_TRANSFORM
											, int8 xFracPenDelta, int8 yFracPenDelta
#endif 
													)
{
	int result = false;	
	blocClass *bloc = scaler->font->bloc;
	ebscClass *ebsc = scaler->font->ebsc;
	uint8 requestedBitDepth;

	
	scaler->baseARGB = NULL;
	scaler->baseAddr = NULL;
	scaler->rowBytes = 0;
	scaler->width = 0;
	scaler->height = 0;

	
	if (
#ifndef ENABLE_SBITS_TRANSFORM
		 scaler->is_Identity &&
#endif 
		 bloc != NULL && scaler->font->bdatOffset != 0 ) {

		uint16 ppemX = (uint16)scaler->xPixelsPerEm;
		uint16 ppemY = (uint16)scaler->yPixelsPerEm;
		sbitGlypInfoData *gInfo = &(bloc->gInfo);
		uint32 glyphIndex;

#ifdef ENABLE_SBITS_TRANSFORM
		sbitGlypInfoData originalgInfo = *gInfo;

		T2K_TRANS_MATRIX sBitstrans;

		sBitstrans.t00 = scaler->t00;
		sBitstrans.t01 = scaler->t01;
		sBitstrans.t10 = scaler->t10;
		sBitstrans.t11 = scaler->t11;
#endif 

		
		glyphIndex = (cmd & T2K_CODE_IS_GINDEX) ? (uint32)(aCode) : GetSfntClassGlyphIndex(scaler->font, aCode);

#ifdef ENABLE_COMMON_DEFGLYPH
		if((glyphIndex == 0) && (scaler->theCache != NULL))
		{
			scaler->defGlyfFoundInCache = (void*)scaler->searchDefGlyf((void*)scaler->theCache, cmd);

			if(scaler->defGlyfFoundInCache != NULL)
			{
				scaler->glyphIndex = 0;
				return 1;
			}
		}
#endif 


		
		if (bloc->requestedBitDepth != 0)
			requestedBitDepth = (uint8)bloc->requestedBitDepth;
		else
			if (greyScaleLevel == 0)
				requestedBitDepth = 1;
			else
				if (scaler->bitRange255)
					requestedBitDepth = 8;
				else
					requestedBitDepth = 7;

		
		result = gInfo->glyphIndex			== glyphIndex &&
				 gInfo->ppemX				== ppemX &&
				 gInfo->ppemY				== ppemY &&
				 gInfo->substitutePpemX		== ppemX &&
				 gInfo->substitutePpemY		== ppemY &&
				 gInfo->substituteBitDepth	== requestedBitDepth &&
				 gInfo->offset				!= 0;

		
		if ( !result ) {
			FindGlyph_blocClass( bloc, ebsc, scaler->font->in, glyphIndex, ppemX, ppemY, gInfo );
			result = gInfo->glyphIndex == glyphIndex &&
										  ppemX == gInfo->ppemX &&
										  ppemY == gInfo->ppemY &&
										  gInfo->offset != 0;
		}

		
		if ( bloc->requestedBitDepth != 0 &&
			 bloc->requestedBitDepth != gInfo->bitDepth )
			result = 0;

		if ( result ) {
			uint8 blackValue;
			uint8 greyLevel = greyScaleLevel;

			
			if ( bloc->requestedBitDepth != 0 ) {
				blackValue = (uint8)((1 << bloc->requestedBitDepth) - 1);
				
				greyLevel = (uint8)0xFF;
			} else {
				
				if (greyLevel == 0)
					blackValue = 0x01;
				else
					blackValue = (uint8)((scaler->bitRange255) ? 255 : 126);
			}

			
			if ( cmd & T2K_SKIP_SCAN_BM )
				blackValue = 0;

			
			ExtractBitMap_blocClass( bloc, ebsc, gInfo, scaler->font->in,
									 scaler->font->bdatOffset, greyLevel, 0,
									 (int)blackValue, cmd);

#ifdef ENABLE_SBITS_TRANSFORM
			if ( bloc->fontIsSbitOnly && gInfo->baseAddr &&
				 ( !scaler->is_Identity || gInfo->substitutePpemX != gInfo->ppemX ||
				    gInfo->substitutePpemY != gInfo->ppemY
#ifdef ENABLE_EXTENDED_LCD_OPTION
					|| (cmd & (EXT_HOR_RGB | EXT_HOR_BGR | EXT_VER_RGB | EXT_VER_BGR)) != 0
#endif 
				 ) ) {

				F16Dot16 tmp;

				tmp = util_FixDiv( gInfo->ppemX << 16, gInfo->substitutePpemX <<16 );
				sBitstrans.t00 = util_FixMul(scaler->t00,tmp);
				sBitstrans.t10 = util_FixMul(scaler->t10,tmp);

				tmp = util_FixDiv( gInfo->ppemY << 16, gInfo->substitutePpemY <<16 );
				sBitstrans.t01 = util_FixMul(scaler->t01,tmp);
				sBitstrans.t11 = util_FixMul(scaler->t11,tmp);

				transformSbits( bloc->mem, gInfo, xFracPenDelta, yFracPenDelta, &sBitstrans, greyLevel, cmd );
			} 
#endif 

			if (gInfo->baseAddr) {
				scaler->baseAddr = gInfo->baseAddr;
				gInfo->baseAddr = NULL; 
				scaler->internal_baseAddr = true;
			} else {
				scaler->internal_baseAddr = false;
			}

			
			scaler->glyphIndex = glyphIndex;
			
			scaler->bitDepth = gInfo->bitDepth;

			
			if ((cmd & T2K_SKIP_SCAN_BM) == 0 &&			
				 scaler->internal_baseAddr    &&			
				 scaler->okForBitCreationToTalkToCache)		
			{
				uint8 *baseAddr;
				baseAddr = (uint8 *)scaler->GetCacheMemory(scaler->theCache, gInfo->N);
				if (baseAddr != NULL)
				{
					register uint32 i, N = gInfo->N;
					for (i = 0; i < N; i++)
					{
						baseAddr[i] = scaler->baseAddr[i];
					}
					tsi_DeAllocMem(scaler->mem, scaler->baseAddr);
					scaler->baseAddr = baseAddr;
					scaler->internal_baseAddr = false;
				}
			}
		}

		
		scaler->rowBytes	= gInfo->rowBytes;
		gInfo->rowBytes		= 0;
		scaler->width		= gInfo->bigM.width;
		scaler->height		= gInfo->bigM.height;

		
		scaler->horizontalMetricsAreValid	= true;
		scaler->xAdvanceWidth16Dot16		= gInfo->bigM.horiAdvance  << 16;
		scaler->yAdvanceWidth16Dot16		= 0;
		scaler->fLeft26Dot6					= gInfo->bigM.horiBearingX <<  6;
		scaler->fTop26Dot6					= gInfo->bigM.horiBearingY <<  6;

#ifdef ENABLE_SBITS_TRANSFORM
		if ( bloc->fontIsSbitOnly &&
			 ( !scaler->is_Identity || gInfo->substitutePpemX != gInfo->ppemX ||
				gInfo->substitutePpemY != gInfo->ppemY
#ifdef ENABLE_EXTENDED_LCD_OPTION
				|| (cmd & (EXT_HOR_RGB | EXT_HOR_BGR | EXT_VER_RGB | EXT_VER_BGR)) != 0
#endif 
			  ) ) {

			scaler->xLinearAdvanceWidth16Dot16	= scaler->xAdvanceWidth16Dot16 =
												  util_FixMul(gInfo->bigM.horiAdvance<<16,sBitstrans.t00);
			scaler->yAdvanceWidth16Dot16 = scaler->yLinearAdvanceWidth16Dot16 =
												  util_FixMul(gInfo->bigM.horiAdvance<<16,sBitstrans.t10);
		}
		else
#endif 
		{
			scaler->xLinearAdvanceWidth16Dot16	= scaler->xAdvanceWidth16Dot16;
			scaler->yAdvanceWidth16Dot16 		= scaler->yLinearAdvanceWidth16Dot16 = 0;
		}

		
		scaler->verticalMetricsAreValid		= true;
		scaler->vert_yAdvanceWidth16Dot16	= gInfo->bigM.vertAdvance  << 16;
		scaler->vert_xAdvanceWidth16Dot16	= 0;
		scaler->vert_fLeft26Dot6			= gInfo->bigM.vertBearingX <<  6;
		scaler->vert_fTop26Dot6				= gInfo->bigM.vertBearingY <<  6;

#ifdef ENABLE_SBITS_TRANSFORM
		if ( bloc->fontIsSbitOnly &&
			 ( !scaler->is_Identity || gInfo->substitutePpemX != gInfo->ppemX ||
				gInfo->substitutePpemY != gInfo->ppemY
#ifdef ENABLE_EXTENDED_LCD_OPTION
				|| (cmd & (EXT_HOR_RGB | EXT_HOR_BGR | EXT_VER_RGB | EXT_VER_BGR)) != 0
#endif 
			  ) ) {

			scaler->vert_yLinearAdvanceWidth16Dot16	= scaler->vert_yAdvanceWidth16Dot16 =
														util_FixMul(gInfo->bigM.vertAdvance<<16,sBitstrans.t11);
			scaler->vert_xAdvanceWidth16Dot16		= scaler->vert_xLinearAdvanceWidth16Dot16 =
														util_FixMul(gInfo->bigM.vertAdvance<<16,sBitstrans.t01);
		}
		else
#endif 
		{
			scaler->vert_yLinearAdvanceWidth16Dot16	= scaler->vert_yAdvanceWidth16Dot16;
			scaler->vert_xAdvanceWidth16Dot16		= scaler->vert_xLinearAdvanceWidth16Dot16 = 0;
		}

		if ( result ) {
			if ( gInfo->smallMetricsUsed ) {
				if ( !(gInfo->flags & SBIT_SMALL_METRIC_DIRECTION_IS_HORIZONTAL) ) {
					scaler->horizontalMetricsAreValid = false;
				}
				if ( !(gInfo->flags & SBIT_SMALL_METRIC_DIRECTION_IS_VERTICAL) ) {
					scaler->verticalMetricsAreValid = false;
				}
			}
		}

#ifdef ENABLE_SBITS_TRANSFORM
		
		*gInfo = originalgInfo;
		gInfo->rowBytes = 0;
		gInfo->baseAddr = NULL;
#endif 
	}

	return result; 

}
#endif 

#ifdef ENABLE_TTF_FONT

void T2K_GaspifyTheCmds( T2K *t, uint8 *greyScaleLevelPtr, uint16 *cmdInPtr )
{
	uint8 greyScaleLevel	= *greyScaleLevelPtr;
	uint16 cmdIn 			= *cmdInPtr;

#ifdef ENABLE_GASP_TABLE_SUPPORT
	int useGridFitting = 0;
	int useGrayScaleRendering = 0;
	if ( t->font && !(cmdIn & (T2K_LCD_MODE|T2K_TV_MODE)) &&
		Read_gasp( t->font->gasp, t->font, (int)t->xPixelsPerEm, (int*)&useGridFitting, (int*)&useGrayScaleRendering ) ) {
		if ( !useGrayScaleRendering && (cmdIn & (T2K_GRID_FIT | T2K_NAT_GRID_FIT)) ) {
			greyScaleLevel = BLACK_AND_WHITE_BITMAP;
		}
		if ( !useGridFitting ) {
			cmdIn &= ~(T2K_GRID_FIT | T2K_NAT_GRID_FIT);
		}
	}
#else
	UNUSED(t);
#endif 
	*greyScaleLevelPtr	= greyScaleLevel;
	*cmdInPtr			= cmdIn;
}
#endif 


void T2K_RenderGlyph( T2K *t, uint32 aCode, int8 xFracPenDelta, int8 yFracPenDelta, uint8 greyScaleLevel, uint16 cmdIn, int *errCode )
{
	uint16 cmd = cmdIn;
	CLIENT_ASSERT( errCode != NULL );
    
#ifndef ENABLE_TTF_FONT
    UNUSED(xFracPenDelta);
    UNUSED(yFracPenDelta);
#endif 

	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 )
	{
		
		tsi_Assert( t->mem, t->mem->state == T2K_STATE_ALIVE, T2K_ERR_USE_PAST_DEATH );

#ifdef ENABLE_NATIVE_TT_HINTS
		cmd = (uint16)(cmd & ~(t->font->hintsAvailable));
#endif

		FF_SET_NATIVE_HINTS( t->font, cmd & T2K_NAT_GRID_FIT);
		
		FF_SET_AUTO_HINTS( t->font, cmd & (T2K_GRID_FIT | T2K_Y_ALIGN));

#ifdef ENABLE_STRKCONV
		
		FF_SET_STROKING( t->font,  !(greyScaleLevel != 0 &&
									(t->xPixelsPerEm <= ENABLE_STRKCONV ||
									 t->yPixelsPerEm <= ENABLE_STRKCONV)) );
#else
		
		FF_SET_STROKING( t->font, 1 );
#endif

		
		t->font->Vert_Sub = (uint8)((cmdIn & T2K_VERT_SUB) != 0);

#ifdef ENABLE_PCLETTO
		if (t->font->fontType == FONT_TYPE_PCLETTO) {
			
			t->font->Vertical = (uint8)((cmdIn & T2K_VERTICAL) != 0);
		}
#endif

		t->font->greyScaleLevel = greyScaleLevel;

#ifndef ENABLE_AUTO_GRIDDING_CORE
		cmd &= ~T2K_GRID_FIT; 
#endif

		CLIENT_ASSERT( !( (cmd & (T2K_GRID_FIT | T2K_NAT_GRID_FIT) ) && (cmd & T2K_TV_MODE)) ); 

		t->okForBitCreationToTalkToCache = (int)((t->GetCacheMemory != NULL) &&
												!( t->BitmapFilter ||
												 (cmd & T2K_LCD_MODE ) ));

		t->okForFilterToTalkToCache = (int)!(cmd & T2K_LCD_MODE);

#ifdef ENABLE_BDF
#ifdef ENABLE_EXTENDED_BDF        
        t->enableSbits = true;
#endif 
#endif 
        
#ifdef ENABLE_SBIT
#ifdef ENABLE_PFR
		if (t->font->PFR != NULL &&
			t->enableSbits &&
			(cmd & T2K_SCAN_CONVERT) &&
			PFR_GetSbits(t, aCode, greyScaleLevel, cmd))
		{
			t->embeddedBitmapWasUsed = true;
#ifdef REVERSE_SC_Y_ORDER
			T2K_InvertBitmap(t);
#endif
		} else
#endif 
		if ( t->enableSbits &&
			(cmd & T2K_SCAN_CONVERT) &&
			T2K_GetSbits( t, aCode, greyScaleLevel, cmd
#ifdef ENABLE_SBITS_TRANSFORM
						, xFracPenDelta, yFracPenDelta
#endif 
										) )
		{
			t->embeddedBitmapWasUsed = true;
#ifdef REVERSE_SC_Y_ORDER
			T2K_InvertBitmap(t);
#endif
		} else
#endif 

#ifdef ENABLE_BDF
		if (t->font->bdf != NULL &&
			t->enableSbits &&
			(cmd & T2K_SCAN_CONVERT) &&
			tsi_BDFGetSbits (t, aCode, greyScaleLevel, cmd
#ifdef ENABLE_SBITS_TRANSFORM
			, xFracPenDelta, yFracPenDelta
#endif 
			)	)
		{
			t->embeddedBitmapWasUsed = true ;
#ifdef REVERSE_SC_Y_ORDER
			T2K_InvertBitmap(t);
#endif
		} else
#endif 

#ifdef ENABLE_WINFNT
		if ( t->font->winFnt != NULL &&
			 t->enableSbits && 
			 (cmd & T2K_SCAN_CONVERT) &&
			 tsi_winFntGetSbits (t, aCode, greyScaleLevel, cmd
#ifdef ENABLE_SBITS_TRANSFORM
			 , xFracPenDelta, yFracPenDelta
#endif 	 
			)
			)
		{
			t->embeddedBitmapWasUsed = true ;
#ifdef REVERSE_SC_Y_ORDER
			T2K_InvertBitmap(t);
#endif
		} else
#endif 

		{
#ifdef ENABLE_TTF_FONT
			t->embeddedBitmapWasUsed = false;

			T2KDoGriddingSetUp( t );

			T2K_RenderGlyphInternal( t, aCode, 0, xFracPenDelta, yFracPenDelta, greyScaleLevel, cmd );

#ifdef ENABLE_SMARTSCALE
			if(t->bSmartScaleEnable) {
				T2K_SmartScaleGlyph(t, aCode, xFracPenDelta, yFracPenDelta, greyScaleLevel, cmd);
			}
#endif
#endif 

#ifdef ENABLE_PCLETTO

			
			if ( t->font->PCLetto && t->font->Vert_Pos != 0 ) {

				
				if ( t->font->Vert_Pos == 1 ) {

					
					t->fTop26Dot6 = t->height << 5;
				}

				
				if ( t->font->Vert_Pos == 2 ) {

					
					t->fTop26Dot6 = t->height << 6;
				}
			}
#endif

			t->horizontalMetricsAreValid	= true;
			t->verticalMetricsAreValid		= false;
		}

#ifdef ENABLE_COMMON_DEFGLYPH
		if(t->defGlyfFoundInCache != NULL) {
			return;
		}
#endif

		if ( t->BitmapFilter != NULL ) {
			t->BitmapFilter( t, t->filterParamsPtr );
		}

#ifdef ENABLE_EXTENDED_LCD_OPTION
		
		if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ||
			 (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {
			
			CLIENT_ASSERT ( t->baseARGB == NULL );
			T2K_WriteToExtHorLCDPixels( t, cmd );
		}
		else if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ||
				  (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {
			
			CLIENT_ASSERT ( t->baseARGB == NULL );
				T2K_WriteToExtVerLCDPixels( t, cmd );
			}
#endif 

#ifdef ENABLE_LCD_OPTION
		if (  ( (cmd &  EXT_HOR_RGB) != EXT_HOR_RGB) &&
				( (cmd &  EXT_HOR_BGR) != EXT_HOR_BGR) &&
				( (cmd &  EXT_VER_RGB) != EXT_VER_RGB) &&
				( (cmd &  EXT_VER_BGR) != EXT_VER_BGR) ) {
			if( cmd & T2K_LCD_MODE ) {
				
				CLIENT_ASSERT ( t->baseARGB == NULL );
				T2K_WriteToGrayPixels( t );
			}
		}
#endif 
	}
	else
	{
		
		tsi_EmergencyShutDown( t->mem );
	}
}

#ifdef ENABLE_FF_CURVE_CONVERSION

void T2K_ConvertGlyphSplineType( T2K *t, int16 curveTypeOut, int *errCode )
{
	CLIENT_ASSERT( errCode != NULL );
	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 ) {
		
		CLIENT_ASSERT( t->glyph != NULL );
		t->glyph = FF_ConvertGlyphSplineTypeInternal( t->glyph, curveTypeOut);
	} else {
		
		tsi_EmergencyShutDown( t->mem );
	}
}
#endif 


#ifdef ENABLE_FONT_STRING
void T2K_SetNameString( T2K *t, uint16 languageID, uint16 nameID, int *errCode )
{
	sfntClass *font = t->font;
	CLIENT_ASSERT( errCode != NULL );

	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 )
	{
			
			tsi_DeAllocMem( t->mem, (void*)t->nameString8);
			t->nameString8 = NULL;
			tsi_DeAllocMem( t->mem, (void*)t->nameString16 );
			t->nameString16 = NULL;

#ifdef ENABLE_T1
			if ( font->T1 != NULL )
			{
				t->nameString8 = GetT1NameProperty( font->T1, languageID, nameID );
				return; 
			}
#endif
#ifdef ENABLE_CFF
			if ( font->T2 != NULL )
#ifdef ENABLE_OTF
				if ( font->CFF.length == 0 )
#endif
			{
				t->nameString8 = GetT2NameProperty( font->T2, languageID, nameID );
				return; 
			}
#endif
#ifdef ENABLE_PFR
			if ( font->PFR != NULL )
			{
				t->nameString8 = GetPFRNameProperty( font->PFR, languageID, nameID );
				return; 
			}
#endif
#ifdef ENABLE_SPD
			if ( font->SPD != NULL )
			{
				t->nameString8 = GetSPDNameProperty( font->SPD, languageID, nameID );
				return; 
			}
#endif
#ifdef ENABLE_PCL
			if ( font->PCLeo != NULL )
			{
				t->nameString8 = GetPCLNameProperty( font->PCLeo, languageID, nameID );
				return; 
			}
#endif
#ifdef ENABLE_BDF
			if ( font->bdf != NULL )
			{
				t->nameString8 = GetBdfNameProperty( font->bdf, languageID, nameID );
				return; 
			}
#endif 
#ifdef ENABLE_WINFNT
			if ( font->winFnt != NULL )
			{
				t->nameString8 = GetWinFntNameProperty( font->winFnt, languageID, nameID );
				return; 
			}
#endif 

#ifdef ENABLE_TTF_FONT
			GetTTNameProperty( font, languageID, nameID, &t->nameString8, &t->nameString16);
#endif 

	} else {
		
		tsi_EmergencyShutDown(t->mem);
	}
}
#endif 


void DeleteT2K( T2K *t, int *errCode )
{
	CLIENT_ASSERT( errCode != NULL );
	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 ) {
		
		tsi_Assert( t->mem, t->stamp1 == (int32)T2K_MAGIC1 &&
							t->stamp2 == (int32) T2K_MAGIC2,
							T2K_ERR_BAD_T2K_STAMP);

		T2K_PurgeMemoryInternal( t, 2 );

		tsi_DeAllocMem( t->mem, (void*)t->font->globalHintsCache );
		t->font->globalHintsCache = NULL;

#ifdef ENABLE_FONT_STRING
		tsi_DeAllocMem( t->mem, (void*)t->nameString8);
		tsi_DeAllocMem( t->mem, (void*)t->nameString16);
#endif 

#ifdef ENABLE_DROPOUT_ADAPTATION
		Delete_dropoutAdaptationClass( t->tAdapt );
#endif

#ifndef ENABLE_T2K_CLONING
		tsi_FreeFastMemBlocks( t->mem );
#endif

		tsi_DeAllocMem( t->mem, (void*)t );

	} else {
		
		tsi_EmergencyShutDown( t->mem );
	}
}



uint32 T2K_GetGlyphIndex( T2K *t, uint32 charCode, int *errCode )
{
	CLIENT_ASSERT( errCode != NULL );
	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0)
	{
		
		return GetSfntClassGlyphIndex( t->font, charCode ); 
	} else
	{
		
		tsi_EmergencyShutDown(t->mem);
		return 0;
	}
}

#ifdef ENABLE_LINE_LAYOUT


uint32 T2K_MeasureTextInX(T2K *t, const uint16 *text, int16 *xKernValuesInFUnits, uint32 numChars )
{
	uint32 i;
	uint32 totalWidth, thisWidth;
	uint16 glyphIndex, prevGlyphIndex;
	uint16 charCode, prevCharCode;

#ifdef LAYOUT_CACHE_SIZE
	uint32 cachePos, cacheTag;
#endif

#ifdef ENABLE_KERNING
	int16 xKern, yKern;
	CLIENT_ASSERT( xKernValuesInFUnits != NULL );
#endif

	CLIENT_ASSERT( t != NULL );
	CLIENT_ASSERT( t->font != NULL );
	CLIENT_ASSERT( t->font->GetAWFuncPtr1 != NULL );

	totalWidth		= 0;
	prevCharCode	= 32; 
	prevGlyphIndex	= 0xffff;

	for ( i = 0; i < numChars; i++ )
	{
		charCode = text[i];

#ifdef LAYOUT_CACHE_SIZE
		cachePos   = prevCharCode;
		cachePos <<= 4;
		cachePos  ^= charCode;
		cachePos  %= LAYOUT_CACHE_SIZE;

		cacheTag   = prevCharCode;
		cacheTag <<= 16;
		cacheTag  |= charCode;

		if ( t->tag[cachePos] == cacheTag )
		{
			thisWidth	= t->kernAndAdvanceWidth[ cachePos ];
#ifdef ENABLE_KERNING
			xKern		= t->kern[ cachePos ];
#endif
			glyphIndex	= 0xffff;
		}
		else
		{
#endif	
			glyphIndex	= (uint16)GetSfntClassGlyphIndex( t->font, charCode );
			thisWidth	= t->font->GetAWFuncPtr1( t->font->GetAWParam1, glyphIndex );

#ifdef ENABLE_KERNING
			{
				if ( prevGlyphIndex == 0xffff )
				{
					prevGlyphIndex = (uint16)GetSfntClassGlyphIndex( t->font, prevCharCode );
				}
				GetSfntClassKernValue( t->font, prevGlyphIndex, glyphIndex, &xKern, &yKern );
				thisWidth += xKern;
			}
#endif 

#ifdef LAYOUT_CACHE_SIZE
			
			t->tag[cachePos]					= cacheTag;
			t->kernAndAdvanceWidth[ cachePos ]	= (int16)thisWidth;
#ifdef ENABLE_KERNING
			t->kern[ cachePos ]					= xKern;
#endif
		}
#endif	

#ifdef ENABLE_KERNING
		xKernValuesInFUnits[i] = xKern; 
#else
		if (xKernValuesInFUnits != NULL)
			xKernValuesInFUnits[i] = 0;
#endif
		totalWidth		+= thisWidth;
		prevGlyphIndex	 = glyphIndex;
		prevCharCode	 = charCode;
	}

	
#ifdef ENABLE_EXTRA_PRECISION
	
	totalWidth = (uint32)(((float)totalWidth * t->xMul) + 0.5f);
#else
	totalWidth = (uint32)((util_FixMul( totalWidth<<16, t->xMul ) + 0x8000) >> 16);
#endif 
	return totalWidth; 
}


void T2K_GetIdealLineWidth( T2K *t, const T2KCharInfo cArr[], int32 lineWidth[], T2KLayout out[] )
{
	int i;
	const T2KCharInfo *cd;
	int totalIntWidthX, totalIntWidthY;
	F16Dot16 totSumX, totSumY;
	uint16 prevIndex = 0;

#ifndef ENABLE_KERNING
	UNUSED(t);
#endif

	totalIntWidthX = totalIntWidthY = 0;
	totSumX = totSumY = 0;
	for ( i = 0; (cd = &cArr[ i ])->charCode != 0 ; i++ ) {
		totSumX += cd->LinearAdvanceWidth16Dot16[ T2K_X_INDEX ];
		totSumY += cd->LinearAdvanceWidth16Dot16[ T2K_Y_INDEX ];
		
		out[i].BestAdvanceWidth16Dot16[ T2K_X_INDEX ] = cd->AdvanceWidth16Dot16[ T2K_X_INDEX ];
		out[i].BestAdvanceWidth16Dot16[ T2K_Y_INDEX ] = cd->AdvanceWidth16Dot16[ T2K_Y_INDEX ];
#ifdef ENABLE_KERNING
		if ( i != 0 )
		{
			int16 xKern, yKern;
			F16Dot16 delta;
			GetSfntClassKernValue( t->font, prevIndex, cd->glyphIndex, &xKern, &yKern );
			if ( xKern != 0 )
			{
				delta = xKern; delta <<= 16;
#ifdef  ENABLE_EXTRA_PRECISION
				delta = (F16Dot16)(((float)delta * t->xMul) + 0.5f);
#else
				delta = util_FixMul( delta, t->xMul );
#endif 
				totSumX += delta;
				
				delta &= 0xffff0000;
				out[i].BestAdvanceWidth16Dot16[ T2K_X_INDEX ] += delta;
			}
			if ( yKern != 0 )
			{
				delta = yKern; delta <<= 16;
#ifdef ENABLE_EXTRA_PRECISION
				delta = (F16Dot16)(((float)delta * t->yMul) + 0.5f);
#else
				delta = util_FixMul( delta, t->yMul );
#endif 
				totSumY += delta;
				
				delta &= 0xffff0000;
				out[i].BestAdvanceWidth16Dot16[ T2K_Y_INDEX ] += delta;
			}
		}
#endif 
		totalIntWidthX += totSumX >> 16; totSumX &= 0x0000ffff;
		totalIntWidthY += totSumY >> 16; totSumY &= 0x0000ffff;
		prevIndex = cd->glyphIndex;
	}
	lineWidth[ T2K_X_INDEX ] = totalIntWidthX;
	lineWidth[ T2K_Y_INDEX ] = totalIntWidthY;
}


void T2K_LayoutString( const T2KCharInfo cArr[], const int32 LineWidthGoal[], T2KLayout out[] )
{
	int i, j, MY_INDEX;
	const T2KCharInfo *cd;
	int totalIntWidth;
	F16Dot16 fracSum, spaceAdvance = 0;
	int error, goal, delta, deltaI, spaceCount, strLen;

	
	if ( LineWidthGoal[ T2K_X_INDEX ] >= LineWidthGoal[ T2K_Y_INDEX ] )
	{
		goal = LineWidthGoal[ T2K_X_INDEX ];
		MY_INDEX = T2K_X_INDEX;
	}
	else
	{
		goal = LineWidthGoal[ T2K_Y_INDEX ];
		MY_INDEX = T2K_Y_INDEX;
	}
	totalIntWidth = 0; fracSum = 0;
	for ( spaceCount = 0, strLen = 0, i = 0; (cd = &cArr[ i ])->charCode != 0; i++ ) {
		fracSum += out[i].BestAdvanceWidth16Dot16[ MY_INDEX ];
		totalIntWidth += fracSum >> 16; fracSum &= 0x0000ffff;
		if ( cd->charCode == 32 ) {
			spaceCount++;
			spaceAdvance = cd->LinearAdvanceWidth16Dot16[ MY_INDEX ];
		}
		strLen++;
	}
	error = totalIntWidth - goal;
	if ( strLen == 0 )
		return; 

	if ( error > 0 ) {
		deltaI = -1;
		delta  = -ONE16Dot16;
	} else {
		deltaI = 1;
		delta  = ONE16Dot16;
	}
	if ( spaceCount > 0 ) {
		int32 tmp 		= spaceAdvance;
		int32 minSpace	= spaceAdvance/2 + 1;
		int32 maxSpace	= spaceAdvance*4;
		while ( error != 0 && tmp >= minSpace && tmp <= maxSpace) {
			for ( i = 0; i < strLen; i++ ) {
				cd = &cArr[ i ];
				if ( cd->charCode == 32 ) {
					tmp = out[i].BestAdvanceWidth16Dot16[ MY_INDEX ] + delta;
					if ( tmp < minSpace || tmp > maxSpace )
						break; 
					out[i].BestAdvanceWidth16Dot16[ MY_INDEX ] = tmp;
					error += deltaI;
					if ( error == 0 ) break; 
				}
			}
		}
	}
	if ( error >= strLen || error <= -strLen ) {
		int32 mul = error/strLen;
		if ( mul < 0 )
			mul = -mul;
		for ( i = 0; i < strLen; i++ ) {
			cd = &cArr[ i ];
			out[i].BestAdvanceWidth16Dot16[ MY_INDEX ] += delta*mul;
			error += deltaI*mul;
		}
	}

	if ( error != 0 ) {
		int absError = error > 0 ? error : -error;
		int inc = strLen / ( absError + 1 );

		for ( i = inc>>1; error != 0; i = i % strLen ) {
			cd = &cArr[ i ];
			if ( out[i].BestAdvanceWidth16Dot16[ MY_INDEX ] > 0 ) {
				out[i].BestAdvanceWidth16Dot16[ MY_INDEX ] += delta;
				error += deltaI;
				i += inc;
			} else {
				i++;
			}
		}
	}

	
	for ( j = 0; j < T2K_NUM_INDECES; j++ ) {
		if ( j == MY_INDEX ) continue; 
		for ( i = 0; i < strLen; i++ ) {
			F16Dot16 scaleFactor;
			scaleFactor = cd->AdvanceWidth16Dot16[ j ] > 0 ? util_FixDiv( out[i].BestAdvanceWidth16Dot16[ MY_INDEX ], cd->AdvanceWidth16Dot16[ MY_INDEX ] ) : 0;
			out[i].BestAdvanceWidth16Dot16[ j ] = util_FixMul( out[i].BestAdvanceWidth16Dot16[ j ], scaleFactor );
		}
	}
}
#endif 


#ifdef ENABLE_KERNING

T2K_KernPair *T2K_FindKernPairs( T2K *t, uint16 *baseSet, int baseLength, uint32 charCode, int *pairCountPtr )
{
	register T2K_KernPair *pairs;
	register sfntClass *font = t->font;
	register int i, pairCount = 0;
	int16 xKern, yKern;
	uint32 glyphIndexA, glyphIndexB;

	
	glyphIndexA = GetSfntClassGlyphIndex( font, charCode );

	
	pairs = (T2K_KernPair *)tsi_AllocMem( t->mem, sizeof(T2K_KernPair) * baseLength);

	
	for ( i = 0; i < baseLength; i++ )
	{

		
		glyphIndexB = GetSfntClassGlyphIndex( font, baseSet[i] );

		
		GetSfntClassKernValue( font, glyphIndexA, glyphIndexB, &xKern, &yKern );
		if ( xKern != 0 || yKern != 0 ) {
			pairs[pairCount].left  = (uint16)charCode;
			pairs[pairCount].right = baseSet[i] ;
			pairs[pairCount].xKern = xKern;
			pairs[pairCount].yKern = yKern;
			pairCount++;
		}
	}

	
	if (pairCount == 0)
	{
		tsi_DeAllocMem( t->mem, (void*)pairs );
		pairs = NULL;
	}

	*pairCountPtr = pairCount;
	return pairs; 
}
#endif 

#ifdef DRIVE_8BIT_LCD


static const ff_ColorTableType ff_ColorTable = {122,
{
0x0,      
0x151515, 
0x2b2b2b, 
0x404040, 
0x555555, 
0x6a6a6a, 
0x808080, 
0x959595, 
0xaaaaaa, 
0xbfbfbf, 
0xd5d5d5, 
0xeaeaea, 
0xffffff, 
0x15,     
0x2b,     
0x40,     
0x1540,   
0x150000, 
0x151500, 
0x15152b, 
0x151540, 
0x152b55, 
0x152b6a, 
0x2b1500, 
0x2b2b00, 
0x2b2b15, 
0x2b2b40, 
0x2b2b55, 
0x2b4055, 
0x2b406a, 
0x2b4080, 
0x402b00, 
0x402b15, 
0x404000, 
0x404015, 
0x40402b, 
0x404055, 
0x40406a, 
0x404080, 
0x40556a, 
0x405580, 
0x405595, 
0x4055aa, 
0x554015, 
0x55402b, 
0x55552b, 
0x555540, 
0x55556a, 
0x555580, 
0x556a95, 
0x556aaa, 
0x6a4015, 
0x6a5515, 
0x6a552b, 
0x6a5540, 
0x6a6a40, 
0x6a6a55, 
0x6a6a80, 
0x6a6a95, 
0x6a806a, 
0x6a8080, 
0x6a8095, 
0x6a80aa, 
0x6a80bf, 
0x6a80d5, 
0x6a95aa, 
0x6a95bf, 
0x6a95d5, 
0x806a2b, 
0x806a40, 
0x806a55, 
0x808040, 
0x808055, 
0x80806a, 
0x808095, 
0x809580, 
0x809595, 
0x8095aa, 
0x80aad5, 
0x958040, 
0x958055, 
0x95806a, 
0x959555, 
0x95956a, 
0x959580, 
0x9595aa, 
0x9595bf, 
0x95aa95, 
0x95aaaa, 
0x95aabf, 
0xaa9540, 
0xaa9555, 
0xaa956a, 
0xaa9580, 
0xaaaa55, 
0xaaaa6a, 
0xaaaa80, 
0xaaaa95, 
0xaaaabf, 
0xaabf80, 
0xaabfaa, 
0xaabfbf, 
0xaabfd5, 
0xbfaa95, 
0xbfbf95, 
0xbfbfaa, 
0xbfbfd5, 
0xbfd595, 
0xbfd5bf, 
0xbfeaff, 
0xd5bfaa, 
0xd5d5aa, 
0xd5d5bf, 
0xd5d5ea, 
0xd5d5ff, 
0xd5eaff, 
0xeaeabf, 
0xeaead5, 
0xeaeaff, 
0xeaffff, 
0xffffd5, 
0xffffea, 
}};

ff_ColorTableType *FF_GetColorTable( void )
{
	return (ff_ColorTableType *)&ff_ColorTable;
}



ff_ColorTableType *FF_NewColorTable( tsiMemObject *mem, uint16 Rb, uint16 Gb, uint16 Bb, uint16 Rf, uint16 Gf, uint16 Bf )
{
	register ff_ColorTableType *t;
	ff_ColorTableType *origTable = FF_GetColorTable();

	CLIENT_ASSERT( Rb <= 255 && Gb <= 255 && Bb <= 255 );
	CLIENT_ASSERT( Rf <= 255 && Gf <= 255 && Bf <= 255 );

	t = (ff_ColorTableType *)tsi_AllocMem( mem, sizeof(ff_ColorTableType) );
	t->N = origTable->N;

	
	FF_ModifyColorTable(t, Rb, Gb, Bb, Rf, Gf, Bf);

	return t; 
}


void FF_DeleteColorTable( tsiMemObject *mem, ff_ColorTableType *t )
{
	tsi_DeAllocMem( mem, (void*)t );
}



void FF_ModifyColorTable(register ff_ColorTableType *t,
						 uint16 Rb, uint16 Gb, uint16 Bb,
						 uint16 Rf, uint16 Gf, uint16 Bf)
{
	register uint32 ARGB;
	register uint16 Ra, Ga, Ba;
	register int i, N;
	ff_ColorTableType *origTable = FF_GetColorTable();

	CLIENT_ASSERT( Rb <= 255 && Gb <= 255 && Bb <= 255 );
	CLIENT_ASSERT( Rf <= 255 && Gf <= 255 && Bf <= 255 );

	N = (int)t->N;

	if ( Rf == 0 && Gf == 0 && Bf == 0 && Rb == 0xff && Gb == 0xff && Bb == 0xff )
	{
		
		for ( i = 0; i < N; i++ )
		{
			ARGB = origTable->ARGB[i];
			Ba = (uint16)(ARGB & 0xff); ARGB >>= 8;
			Ga = (uint16)(ARGB & 0xff); ARGB >>= 8;
			Ra = (uint16)(ARGB & 0xff);

			ARGB  = (uint32)(255 - Ra); ARGB <<= 8;
			ARGB |= (uint32)(255 - Ga); ARGB <<= 8;
			ARGB |= (uint32)(255 - Ba);

			t->ARGB[i] = ARGB;
		}	
	}
	else
	{
		
		for ( i = 0; i < N; i++ )
		{
			ARGB = origTable->ARGB[i];
			Ba = (uint16)(ARGB & 0xff); ARGB >>= 8;
			Ga = (uint16)(ARGB & 0xff); ARGB >>= 8;
			Ra = (uint16)(ARGB & 0xff);

			
			Ba = (uint16)(Ba + ((Ba & 80)>>7));
			Ga = (uint16)(Ga + ((Ga & 80)>>7));
			Ra = (uint16)(Ra + ((Ra & 80)>>7));

			
			ARGB  = (((uint32)(256-Ra) * (Rb) 	+ Ra * Rf ) >> 8 );
			ARGB <<= 8;
			ARGB |= (((uint32)(256-Ga) * (Gb) 	+ Ga * Gf ) >> 8 );
			ARGB <<= 8;
			ARGB |= (((uint32)(256-Ba) * (Bb) 	+ Ba * Bf ) >> 8 );

			t->ARGB[i] = ARGB;
		}	
	}	

}	

#endif 

#ifdef ENABLE_TTF_FONT

void T2K_ListChars(void *userArg, T2K *scaler, int ListCharsFn(void *userArg, void *scaler, uint16 code), int *errCode)
{
	T2K_SfntListChars(userArg, scaler->font, (void*)scaler, ListCharsFn, errCode);
}


int FF_PSNameToCharCode(T2K *t, int8 *PSName, int *errCode)
{
int ret = 0;

	CLIENT_ASSERT( errCode != NULL );
	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 ) {
		ret = (int)SfntClassPSNameTocharCode( t->font, PSName);
	} else {
		
		tsi_EmergencyShutDown( t->mem );
	}

	return ret;
}
#endif 


#ifdef ENABLE_SBIT
#ifdef REVERSE_SC_Y_ORDER

static void T2K_InvertBitmap(T2K *t)
{
	uint8 *rowPtr1, *rowPtr2, *scanLine;
	size_t N;
	if (t->height > 1)
	{
		N = t->rowBytes;
		scanLine = (uint8 *)tsi_AllocMem( t->mem, N );
		if (scanLine)
		{
			rowPtr1 = t->baseAddr;
			rowPtr2 = t->baseAddr + (t->height - 1) * N;
			do
			{
				CLIENT_MEMCPY ((void *)scanLine, (const void *)rowPtr1, N);
				CLIENT_MEMCPY ((void *)rowPtr1,  (const void *)rowPtr2, N);
				CLIENT_MEMCPY ((void *)rowPtr2,  (const void *)scanLine, N);
				rowPtr1 += N;
				rowPtr2 -= N;
			} while (rowPtr2 > rowPtr1);
			tsi_DeAllocMem( t->mem, (void*)scanLine );
		}
	}
}
#endif 
#endif 


#ifdef ENABLE_TTF_FONT

uint8 *FF_GetTTTablePointer(T2K *t,					
							int32 tag,				
							uint8 **ppTbl,			
							size_t *bufSize,		
							int *errCode )			
{
InputStream *in = NULL;
uint8 *pInBuf, *pOutBuf = NULL;

	CLIENT_ASSERT( errCode != NULL );
	*errCode = 0;

	
	*ppTbl = pOutBuf;
	*bufSize = 0;

#ifdef ENABLE_T1
	if ( t->font->T1 != NULL ) {
		return pOutBuf;
	} else
#endif
#ifdef ENABLE_CFF
	if ( t->font->T2 != NULL ) {
#ifdef ENABLE_OTF
		if ( t->font->CFF.length == 0 )
#endif
			return pOutBuf;
	} else
#endif
#ifdef ENABLE_PFR
	if ( t->font->PFR != NULL ) {
		return pOutBuf;
	} else
#endif
#ifdef ENABLE_SPD
	if ( t->font->SPD != NULL ) {
		return pOutBuf;
	} else
#endif
#ifdef ENABLE_PCL
	if ( t->font->PCLeo != NULL ) {
		return pOutBuf;
	} else
#endif
	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 ) {
		
		in = GetStreamForTable( t->font, tag );
		if ( in != NULL ) {
			
			int table_size = (int)(in->maxPos - in->posZero);
			pOutBuf = (uint8 *)tsi_AllocMem( t->mem, table_size );
			tsi_Assert( t->mem, pOutBuf != NULL, T2K_ERR_MEM_MALLOC_FAILED );
			*ppTbl = pOutBuf;
			*bufSize = (size_t)table_size;
			pInBuf = GetEntireStreamIntoMemory( in  );
			CLIENT_MEMCPY(pOutBuf, pInBuf, (size_t)table_size );
			Delete_InputStream( in, errCode  );
		}
	} else {
		
		tsi_EmergencyShutDown( t->mem );
	}

	return pOutBuf;
}
#endif 


#ifdef ENABLE_TTF_FONT

void FF_ForceCMAPChange(T2K *t, int *errCode)
{
	CLIENT_ASSERT( errCode != NULL );
	*errCode = 0;

	
#ifdef ENABLE_T1
	if ( t->font->T1 != NULL ) {
		return;
	} else
#endif
#ifdef ENABLE_PFR
	if ( t->font->PFR != NULL ) {
		return;
	} else
#endif
#ifdef ENABLE_SPD
	if ( t->font->SPD != NULL ) {
		return;
	} else
#endif
#ifdef ENABLE_PCL
	if ( t->font->PCLeo != NULL ) {
		return;
	} else
#endif
#ifdef ENABLE_CFF
	if ( (t->font->T2 != NULL)
#ifdef ENABLE_OTF
		&& (t->font->CFF.length == 0)
#endif
		) {
			return;
	} else
#endif
#ifdef ENABLE_BDF
	if ( t->font->bdf != NULL ) {
		return;
	}
#endif
#ifdef ENABLE_WINFNT
	if ( t->font->winFnt != NULL ) {
		return;
	}
#endif
	
	if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 ) {
		Purge_cmapMemory( t->font );
		ff_LoadCMAP( t->font );
	} else {
		
		tsi_EmergencyShutDown( t->mem );
	}
}
#endif 

#ifndef ENABLE_BDF

int FF_GlyphExists( T2K *t, uint32 code, uint16 cmd, int *errCode )
{
int ret = false;
uint32 glyphIndex = 0;

	CLIENT_ASSERT( errCode != NULL );
	*errCode = 0;

	if ( cmd & T2K_CODE_IS_GINDEX )
	{
		if (code < (uint32)t->font->numGlyphs)
		{
			glyphIndex = code;
			ret = true;
		}
	}
	else if ( (*errCode = CLIENT_SETJMP(t->mem->env)) == 0 )
	{
		
		glyphIndex = GetSfntClassGlyphIndex( t->font, code );
		if (glyphIndex == 0)
		{

			ret = false;    

#ifdef ENABLE_T1
			if ( t->font->T1 != NULL ) {
				ret = t->font->T1->glyphExists;
			}
#endif
#ifdef ENABLE_CFF
			if ( t->font->T2 != NULL ) {
#ifdef ENABLE_OTF
				if ( t->font->CFF.length == 0 )
					ret = t->font->T2->glyphExists;
#endif
			}
#endif
#ifdef ENABLE_PFR
			if ( t->font->PFR != NULL ) {
				ret = t->font->PFR->glyphExists;
			}
#endif
#ifdef ENABLE_SPD
			if ( t->font->SPD != NULL ) {
				ret = t->font->SPD->glyphExists;
			}
#endif

		}
		else
			ret = true;
	}
	else
	{
		tsi_EmergencyShutDown( t->mem );
	}

	
	t->glyphIndex = (uint16)glyphIndex;

	return ret;
}
#endif 

#ifdef ENABLE_SBITS_TRANSFORM
void transformSbits( tsiMemObject *mem, sbitGlypInfoData *gInfo, int8 xFracPenDelta,
				int8 yFracPenDelta, T2K_TRANS_MATRIX *trans, uint8 greyScaleLevel, uint16 cmd )
{
	uint8 *baseAddr = gInfo->baseAddr;
	uint16 height   = gInfo->bigM.height;
	uint16 width    = gInfo->bigM.width;
	uint8 bitDepth  = gInfo->bitDepth;

	int16 fTop  = gInfo->bigM.horiBearingY;
	int16 fLeft = gInfo->bigM.horiBearingX;

	F16Dot16 t00,t01,t10,t11;	

	F16Dot16 pixh,pixw;			
								

	uint8 *buf = NULL;			
	uint8 *dstPix;				

	F16Dot16 minx, miny;		
	uint16 newH,newW;			

	uint32 sRB,					
		   dRB;					
	uint32 srcK, dstK;

	F16Dot16 Sx,Sy;				

	
	F16Dot16 a;
	F16Dot16 h,w;
	int32 x1,x2,y1,y2;
	F16Dot16 val;

	
	F16Dot16 R;
	F16Dot16 G;
	F16Dot16 B;

	F16Dot16 x, y;

	F16Dot16 tx, ty;
	uint8 flg;

#ifndef ENABLE_EXTENDED_LCD_OPTION
	UNUSED(cmd);
#endif

	gInfo->bigM.height = 0;
	gInfo->bigM.width  = 0;
	gInfo->rowBytes    = 0;

	if (height != 0 && width != 0) {

		sRB = 0; 

		if( bitDepth <= 1 ) {
			
			sRB = (((uint32)width + 7)>>3);
		}
		else {
			
			sRB = (uint32)width;
		} 

		{
		

			
			t00 = trans->t00;  t01 = trans->t01;
			t10 = trans->t10;  t11 = trans->t11;

			
			minx = 0xfffffff; miny = 0xfffffff;
			
			w = -minx; h = -miny;

			newH = newW = 0;

			if(baseAddr != NULL) {

				y1 = ((int32)fTop-(int32)height+1);		
														
				srcK = sRB * ((int32)fTop - y1);		

				
				Sx = util_FixMul((-1 + fLeft)<<16,t00) + util_FixMul(y1<<16,t01);
				Sy = util_FixMul((-1 + fLeft)<<16,t10) + util_FixMul(y1<<16,t11);

				for (; y1 <= (int32)fTop ; y1++) {

					x = Sx;
					y = Sy;
					flg = 0;
					for(x1 = 0, x2 = (int32)width - 1; flg < 3 && x1 <= x2;) {
								
								

						if(!(flg & 0x1)) {

							
							x += t00;
							y += t10;

							if( bitDepth <= 8 && (
												  ( !greyScaleLevel && baseAddr[srcK+(x1>>3)]&(0x80>>(x1&7)) )
												|| (greyScaleLevel && baseAddr[srcK+x1]) )
								|| bitDepth > 8 && ((uint32*)baseAddr)[srcK + x1] & 0xff000000 ) {
								flg |= 0x1;
							}
							else {
								x1++;
							} 
						} 

						if(!(flg & 0x2)) {

							if( bitDepth <= 8 && (
												  ( !greyScaleLevel && baseAddr[srcK+(x2>>3)]&(0x80>>(x2&7)) )
												|| (greyScaleLevel && baseAddr[srcK+x2]) )
								|| bitDepth > 8 && ((uint32*)baseAddr)[srcK + x2] & 0xff000000 ) { 
								flg |= 0x2;
							}
							else {
								x2--;
							} 
						} 
					} 

					
					if(flg) {

						
						if (x < minx) minx = x;
						if (y < miny) miny = y;
						if (x > w) w = x;
						if (y > h) h = y;

						
						if (x + t01 < minx) minx = x + t01;
						if (x + t01 > w   ) w    = x + t01;
						if (y + t11 < miny) miny = y + t11;
						if (y + t11 > h   ) h    = y + t11;

						
						x2 -= (x1 - 1);

						while( x2-- ) {

							x += t00;
							y += t10;
						} 

						
						if (x < minx) minx = x;
						if (y < miny) miny = y;
						if (x > w) w = x;
						if (y > h) h = y;

						
						if (x + t01 < minx) minx = x + t01;
						if (x + t01 > w   ) w    = x + t01;
						if (y + t11 < miny) miny = y + t11;
						if (y + t11 > h   ) h    = y + t11;

					} 

					Sx += t01;
					Sy += t11;

					srcK -= sRB;
				} 

				if( minx <= w && miny <= h ) {
					
					minx += ((F16Dot16)xFracPenDelta <<10);
					miny -= ((F16Dot16)yFracPenDelta <<10);
					w    += ((F16Dot16)xFracPenDelta <<10);
					h    -= ((F16Dot16)yFracPenDelta <<10);

					
					minx = ((minx) & ~0xffff);
					miny = ((miny) & ~0xffff);
					
					w = ( (w + 0xffff) & ~0xffff );
					h = ( (h + 0xffff) & ~0xffff );

					newH = (uint16)((h - miny)>>16); 
					newW = (uint16)((w - minx)>>16); 

					gInfo->bigM.horiBearingY = (int16) (h>>16);
					gInfo->bigM.horiBearingX = (int16) (minx>>16);

					
					x1 = fLeft - gInfo->bigM.vertBearingX;
					y1 = fTop - gInfo->bigM.vertBearingY;

					
					tx = util_FixMul(x1<<16,t00) + util_FixMul(y1<<16,t01);
					ty = util_FixMul(x1<<16,t10) + util_FixMul(y1<<16,t11);

					
					gInfo->bigM.vertBearingX = (int16)((minx - tx)>>16);
					gInfo->bigM.vertBearingY = (int16)((h - ty)>>16);

				} 
			} 

			if( minx > w && miny > h ) {

				gInfo->bigM.horiBearingY
					= gInfo->bigM.horiBearingX = (int16) 0;

				minx = miny = 0;
				newH = newW = 0;
			} 
		} 

		if(newW == 0 || newH == 0 ) {
			if(gInfo->baseAddr) {
				tsi_DeAllocMem(mem,gInfo->baseAddr);
				gInfo->baseAddr = NULL;
			} 

			return;
		} 

#ifdef ENABLE_EXTENDED_LCD_OPTION
		if( bitDepth <= 8 ) 
		{
		
		if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ||
			 (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {

			int16 a;

			a = gInfo->bigM.horiBearingX;
			gInfo->bigM.horiBearingX = (int16)(a+a+a);
			a = gInfo->bigM.vertBearingX;
			gInfo->bigM.vertBearingX = (int16)(a+a+a);
			newW = (uint16)(newW + newW + newW);
		}
		
		else if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ||
				  (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {
				int16 a;

				a = gInfo->bigM.horiBearingY;
				gInfo->bigM.horiBearingY = (int16)(a+a+a);
				a = gInfo->bigM.vertBearingY;
				gInfo->bigM.vertBearingY = (int16)(a+a+a);
				newH = (uint16)(newH + newH + newH);
			} 
		} 
#endif 

		if( bitDepth <= 1 ) {
			dRB = ((newW + 7)>>3);
		}
		else {
			
			dRB = newW;
		} 

		if( bitDepth <= 8 ) {
			
			buf = (uint8*) tsi_AllocMem( mem, newH * dRB * sizeof( uint8 ) );
			CLIENT_MEMSET(buf,0,sizeof( uint8 )*newH*dRB);
		}
		else {
			
			buf = (uint8*) tsi_AllocMem( mem, newH * dRB * sizeof( uint32 ) );
			CLIENT_MEMSET(buf,0,sizeof( uint32 )*newH*dRB);
		} 

		
		dstK = dRB * ((int32)newH - 1);

		
		tx	= util_FixMul(trans->t00,trans->t11)
			- util_FixMul(trans->t10,trans->t01);

		if(tx != 0 ) {

			F16Dot16 pixArea; 

			
			t00 = util_FixDiv( trans->t11,tx);
			t01 = util_FixDiv(-trans->t01,tx);
			t10 = util_FixDiv(-trans->t10,tx);
			t11 = util_FixDiv( trans->t00,tx);

			
			x = y = pixw = pixh = 0;

			
				if(t00       > pixw ) pixw = t00;
				if(t01       > pixw ) pixw = t01;
				if(t00 + t01 > pixw ) pixw = t00 + t01;
			
				if(t00       <  x ) x = t00;
				if(t01       <  x ) x = t01;
				if(t00 + t01 <  x ) x = t00 + t01;
			
			pixw -= (x-1);

			
				if(t10       > pixh ) pixh = t10;
				if(t11       > pixh ) pixh = t11;
				if(t10 + t11 > pixh ) pixh = t10 + t11;
			
				if(t10       < y ) y = t10;
				if(t11       < y ) y = t11;
				if(t10 + t11 < y ) y = t10 + t11;
			
			pixh -= (y-1);

			pixArea = util_FixMul(pixh,pixw); 

			
			minx += ( (F16Dot16)0x8000 - ( (F16Dot16)xFracPenDelta <<10 ) );
			miny += ( (F16Dot16)0x8000 + ( (F16Dot16)yFracPenDelta <<10 ) );

			
			Sx = util_FixMul(minx,t00) + util_FixMul(miny,t01);
			Sy = util_FixMul(minx,t10) + util_FixMul(miny,t11);

			
			Sx -= ( t00 + (pixw>>1) + (((int32)fLeft)<<16) );
			Sy -= ( t10 + (pixh>>1) + (((int32)fTop -(int32)height +1)<<16) );

			for(miny = 0; miny < newH; miny++) {

				x = Sx; y = Sy;

				for(minx = 0; minx < newW; minx++) {

					val = R = G = B = 0;

					
					x += t00; y += t10;

					
					if( y + pixh  < 0 || y >= ((int32)height<<16)
						|| x + pixw < 0 || x >= ((int32)width<<16) ) {

#ifdef ENABLE_EXTENDED_LCD_OPTION
						if( bitDepth <= 8 ) {
							
							if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ||
								 (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {
								minx += 2;
							}
						} 
#endif 
						continue;
					} 

					
					x1 = (x>>16);		x2 = ((x + pixw - 1)>>16);
					y1 = (y>>16);		y2 = ((y + pixh - 1)>>16);

					
					if( bitDepth <= 8 ) {
						
						if( greyScaleLevel ) {
							dstPix = &buf[minx + (int32)dstK];
						} else {
							dstPix = &buf[(minx>>3) + (int32)dstK];
						} 
					}
					else {
						
						dstPix = (uint8*)&( ((uint32*)buf)[minx + (int32)dstK] );
					} 

					srcK = (uint8)sRB * ( (int32)height -1 - y1 );

					
					if( x1 == x2 && y1 == y2) {

						
						if( x1 >= 0 && x1 <= (int32)width
							&& y1 >= 0 && y1 <= (int32)height) { 

							if( bitDepth <= 8 ) {
								if(greyScaleLevel) {
									val = baseAddr[x1 + (int32)srcK];
								} else {
									if( baseAddr[ (x1>>3) + (int32)srcK] & (0x80>>(x1&7) ) ) {
										val = T2K_BLACK_VALUE;
									} 
								} 
							}
							else
							{
								val = (uint8)((((uint32*)baseAddr)[x1 + (int32)srcK] & 0xff000000) >> 24);
								R = (uint8)((((uint32*)baseAddr)[x1 + (int32)srcK] & 0x00ff0000) >> 16);
								G = (uint8)((((uint32*)baseAddr)[x1 + (int32)srcK] & 0x0000ff00) >> 8);
								B = (uint8) (((uint32*)baseAddr)[x1 + (int32)srcK] & 0x000000ff);

								
								R <<= 16;
								G <<= 16;
								B <<= 16;
							} 

							val <<= 16;
						} 
					}
					else {

					

						for ( ty = y1; ty <= y2; ty++, srcK -= (uint8)sRB) {

							if( bitDepth <= 8 && (ty < 0 || ty >= (int32)height) ) {
								
								continue;
							}
							else if ( y1 == y2) {
									h = pixh;
								}
								else if( ty == y1 ) {
										h = ((y1 + 1)<<16) - y;
									}
									else if ( ty == y2 ) {
											h = (y + pixh) - (y2<<16);
										}
										else {
											h = ONE16Dot16;
										} 

							for( tx = x1; tx <= x2; tx ++) {

								if( bitDepth <= 8 && (tx < 0 || tx >= width) ) {
									
									continue;
								}
								else if ( x1 == x2) {
										w = pixw;
									}
									else if( tx == x1 ) {
											w = ((x1 + 1)<<16) - x;
										}
										else if ( tx == x2 ) {
												w = (x + pixw) - (x2<<16);
											}
											else {
												w = ONE16Dot16;
											} 

								a = util_FixMul(h,w); 

								
								if( bitDepth <= 8 ) {
									
									if(greyScaleLevel) {
										val += a * baseAddr[tx + (int32)srcK];
									} else {
										if( baseAddr[ (tx>>3) + (int32)srcK ] & ( 0x80>>(tx&7) ) ) {
											val += a;
										} 
									} 
								}
								else {
									
									if(ty>=0 && ty < (int32)height && tx >= 0 && tx < width )
									{
										val += a * (( ((uint32*)baseAddr)[tx + (int32)srcK] & 0xff000000)>>24);
										R += a * (( ((uint32*)baseAddr)[tx + (int32)srcK] & 0x00ff0000)>>16);
										G += a * (( ((uint32*)baseAddr)[tx + (int32)srcK] & 0x0000ff00)>>8);
										B += a *  ( ((uint32*)baseAddr)[tx + (int32)srcK] & 0x000000ff);
									}
									else
									{
										
										a *= 0xff;
										R += a;
										G += a;
										B += a;
									} 
								} 
							} 
						} 

						val = util_FixDiv(val,pixArea); 

						if( bitDepth > 8 )
						{
							R = util_FixDiv(R,pixArea); 
							G = util_FixDiv(G,pixArea); 
							B = util_FixDiv(B,pixArea); 
						} 

					} 

					
					if( bitDepth <= 8 ) {
						
						CLIENT_ASSERT( ((val+0x8000)>>16) <= T2K_BLACK_VALUE );

						if( greyScaleLevel ) {

							*dstPix = (uint8)((val+0x8000)>>16);

#ifdef ENABLE_EXTENDED_LCD_OPTION
							if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ||
								 (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {
								*(++dstPix) = (uint8)((val+0x8000)>>16);
								*(++dstPix) = (uint8)((val+0x8000)>>16);
								minx += 2;
							}
							else if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ||
									  (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {
									dstPix -= dRB;
									*dstPix = (uint8)((val+0x8000)>>16);
									dstPix -= dRB;
									*dstPix = (uint8)((val+0x8000)>>16);
								}
#endif 
						}
						else {

							if( val >= (F16Dot16)0x8000 ) {

								*dstPix |= (0x80>>(minx&7));
#ifdef ENABLE_EXTENDED_LCD_OPTION
						if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ||
							 (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {

							minx++;
							if( (minx&7) == 0 ) {

								dstPix++;
							}
							*dstPix |= (0x80>>(minx&7));

							minx++;
							if( (minx&7) == 0 ) {

								dstPix++;
							}
						}
						else if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ||
								  (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {

								dstPix -= dRB;
								*dstPix |= (0x80>>(minx&7));
								dstPix -= dRB;
								*dstPix |= (0x80>>(minx&7));
								} 
#endif 
						} 
					} 
					}
					else
					
					{
						*((uint32*)dstPix) =   ((uint8)((val+0x8000)>>16)<<24)
											 | ((uint8)((R+0x8000)>>16)<<16)
											 | ((uint8)((G+0x8000)>>16)<<8)
											 | ((uint8)((B+0x8000)>>16));
					} 
				} 

				Sx += t01; Sy += t11;

				dstK -= dRB;
#ifdef ENABLE_EXTENDED_LCD_OPTION
				if( bitDepth <= 8 ) 
				{
				if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ||
				     (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {
					miny += 2;
					dstK -= (dRB + dRB);
				}
				} 
#endif 
			} 
		}
		else {

			

			if( trans->t00 == - trans->t01 ) {
				

				
				if( trans->t00 > 0 ) {
					w = 1;
				}
				else {
					w = - 1;
				} 

				
				if( trans->t10 > 0 ) {
					h = -1;
				}
				else {
					h = 1;
				} 
			}
			else {

				
				x = util_FixDiv( trans->t10 + trans->t11, trans->t00 + trans->t01);

				
				w = 1;

				
				if ( x > 0 ) {
					h = -1;
				}
				else {
					h = 1;
				} 
			}

			if( w == 1) {
				
				x1 = 0;
				x2 = newW;
			}
			else {
				
				x1 = newW - 1;
				x2 = - 1;
			} 

			if( h == 1) {
				
				y1 = 0;
				y2 = newH;
				dstK = 0;
			}
			else {
				
				y1 = newH -1;
				y2 = -1;
			} 

			while(x1 != x2 && y1 != y2 )
			{
				if( bitDepth > 8 )
				{
					((uint32*)buf)[x1 + (int32)dstK] = 0xff000000;
				}
				else if( greyScaleLevel ) {
					buf[x1 + (int32)dstK] = T2K_BLACK_VALUE;
				}
				else {
					buf[(x1>>3) + (int32)dstK] |= (0x80>>(x1&7));
				} 

				x1 += w;
				y1 += h;

				dstK += h * dRB;
			} 

		} 

		gInfo->bigM.height	= newH;
		gInfo->bigM.width	= newW;
		gInfo->bitDepth		= bitDepth;

		if( bitDepth > 8 )
			gInfo->rowBytes	= dRB * sizeof(uint32);
		else
			gInfo->rowBytes	= dRB;

		gInfo->N = newH * gInfo->rowBytes;

		tsi_DeAllocMem(mem,gInfo->baseAddr);
		gInfo->baseAddr = buf;
	}
	else {

		if( gInfo->baseAddr ) {
			tsi_DeAllocMem(mem,gInfo->baseAddr);
		} 

		gInfo->baseAddr = NULL;

	} 
} 
#endif 

#ifdef ENABLE_SMARTSCALE

#define T2KCM_FREE_LASTCHUNK(); \
	if( theCache && ((!(t->internal_baseAddr) && \
		(t->baseAddr != NULL)) || (!(t->internal_baseARGB) && \
		(t->baseARGB!= NULL)))) \
	{ \
		t->deleteCurrentChar(theCache); \
		t->baseAddr = NULL; \
		t->baseARGB = NULL; \
	}

#ifdef ENABLE_FRACTIONAL_SIZE
#define GET_FIXED_SIZE(val)		(val)
#define GET_INT_SIZE(val)		(val >> 16)

static void T2K_SmartScaleGetBlankLine(T2K * t, uint8 greyScaleLevel, int * numSpaceLines, F16Dot16 * decFactor, int * algorithm, uint8 fontFlag)
{
	int h = t->height;
	int x = 0;
	int y = 0;
	int k = 0;
	int rowBytes = t->rowBytes;
	F16Dot16 oriFactor = *decFactor;
	int algo = *algorithm;

	if((greyScaleLevel == BLACK_AND_WHITE_BITMAP) || (greyScaleLevel == GREY_SCALE_BITMAP_HIGH_QUALITY))
	{
		k = 0;
		for(y = 0; y < h; y++)
		{
			for(x = 0; x < rowBytes; x++)
			{
				if(t->baseAddr[ k + x] != 0)
				{
					goto NON_BLANK_LINE;
				}
			}
			k += rowBytes;
		}

NON_BLANK_LINE:
		*numSpaceLines = y;	
		if(y != 0x00)
		{
			algo = 1;
			if(fontFlag == 0x02)
			{
				
				oriFactor = oriFactor >> 1;
			}
			else if(fontFlag == 0x01)
			{
				
				oriFactor = oriFactor + (ONE16Dot16 >> 2);
			}
			*numSpaceLines = y;
			*decFactor = oriFactor;
			*algorithm = algo;
		}
	}
}
#else
#define GET_FIXED_SIZE(val)		(val << 16)
#define GET_INT_SIZE(val)		(val)
#endif 

static void T2K_SmartScaleGlyph(T2K *t, uint32 aCode, int8 xFracPenDelta, int8 yFracPenDelta, uint8 greyScaleLevel, uint16 cmd)
{
	if(	t->bSmartScaleEnable && !(t->t10) )
	{
		register int32 ascender = (t->yAscender + 0xFFFF) >> 16;
		register int32 descender = (t->yDescender - 0xFFFF) >> 16;

		uint16 height = t->bSmartScaleheight;
		int32 oriHeight = (ascender - descender);

		int flag = false;
		void *theCache;
		T2K_TRANS_MATRIX trans;
		int algorithm =1;
#ifdef ENABLE_FRACTIONAL_SIZE
		F16Dot16 decFactor = (F16Dot16)(ONE16Dot16 >> 1);
		F16Dot16 nPtSize = t->xPixelsPerEm16Dot16;
		int32 yPixelPerEmOld = t->xPixelsPerEm16Dot16 >> 16;
		int numSpaceLines = 0x00;
#else
		int32 nPtSize = t->yPixelsPerEm;
		int32 yPixelPerEmOld = t->yPixelsPerEm;
#endif 
		int32 fTop = (t->fTop26Dot6 >> 6);

		if(height != 0)
		{
			ascender  = util_FixDiv(util_FixMul(height << 16, ascender << 16), oriHeight << 16) >> 16;
			descender = util_FixDiv(util_FixMul(height << 16, descender << 16), oriHeight << 16) >> 16;
		}

		trans.t00 = t->t00;
		trans.t01 = t->t01;
		trans.t10 = t->t10;
		trans.t11 = t->t11;
		theCache = t->theCache;

		if(fTop > (ascender))
		{
			flag =true;
			if(fTop - ascender <= 2)
			{
				algorithm =2;
#ifndef ENABLE_FRACTIONAL_SIZE
				nPtSize--;
#else
				nPtSize = nPtSize - decFactor;
#endif 
			}
			else
#ifndef ENABLE_FRACTIONAL_SIZE
				nPtSize = ((nPtSize)*(ascender))/fTop ;
#else
				nPtSize = (F16Dot16) util_FixDiv(util_FixMul(nPtSize, (F16Dot16)(ascender << 16)), (F16Dot16)(t->fTop26Dot6 << 10)); 
#endif 
		} 
		else if((fTop < t->height) && ((fTop - t->height + 1) < descender))
		{
			flag =true;
			if(descender - (fTop - t->height + 1) <= 2)
			{
				algorithm =2;
#ifndef ENABLE_FRACTIONAL_SIZE
				nPtSize--;
#else
				nPtSize = nPtSize - decFactor;
#endif 
			}
			else
#ifndef ENABLE_FRACTIONAL_SIZE
				nPtSize = nPtSize * (descender)/(fTop - t->height + 1);
#else
				nPtSize = (F16Dot16) util_FixDiv(util_FixMul(nPtSize, (F16Dot16)(descender << 16)), (F16Dot16)(((t->fTop26Dot6 << 10) - ((t->height + 1) << 16)))); 
#endif 
		} 
		
		while(flag )
		{
			algorithm = 2;
			T2KCM_FREE_LASTCHUNK();
			flag = false;

			t->yPixelsPerEm16Dot16 = GET_FIXED_SIZE(nPtSize);
			T2K_NewTransformationInternal( t, false, t->xPixelsPerEm, GET_INT_SIZE(nPtSize), &trans );

			t->font->greyScaleLevel = greyScaleLevel;
#ifdef ENABLE_STRKCONV
			
			FF_SET_STROKING( t->font,  !(greyScaleLevel != 0 &&
				(t->xPixelsPerEm <= ENABLE_STRKCONV ||
				t->yPixelsPerEm <= ENABLE_STRKCONV)) );
#else
			
			FF_SET_STROKING( t->font, 1 );
#endif 
			setT2KScaleFactors(GET_FIXED_SIZE(nPtSize), t->upem, &t->yScale);	

			T2KDoGriddingSetUp( t );
			T2K_RenderGlyphInternal( t, aCode, 0, xFracPenDelta, yFracPenDelta, greyScaleLevel, cmd );
			fTop = (t->fTop26Dot6 >> 6);

#ifdef ENABLE_FRACTIONAL_SIZE
			
			numSpaceLines = 0x00;
			T2K_SmartScaleGetBlankLine(t, greyScaleLevel, &numSpaceLines, &decFactor, &algorithm, 0x02);
			fTop = fTop - numSpaceLines;
#endif 
			
			if(fTop > (ascender) )
			{
				flag =true;
#ifndef ENABLE_FRACTIONAL_SIZE				
				if(algorithm == 2)
					nPtSize--;
				else
					nPtSize = ((nPtSize)*(ascender))/fTop ;
#else
				if(algorithm == 2)
					nPtSize = nPtSize - decFactor;
				else
					nPtSize = (F16Dot16) util_FixDiv(util_FixMul(nPtSize, (F16Dot16)(ascender << 16)), (F16Dot16)(t->fTop26Dot6 << 10)); 
#endif 
			} 
			else if(((t->fTop26Dot6 >> 6) < t->height) && (((t->fTop26Dot6 >> 6) - t->height + 1) < descender) )
			{
				flag=true;
#ifndef ENABLE_FRACTIONAL_SIZE				
				if(algorithm == 2)
					nPtSize--;
				else
					nPtSize = (nPtSize*(descender))/(fTop - t->height + 1);
#else
				if(algorithm == 2)
					nPtSize = nPtSize - decFactor;
				else
					nPtSize = (F16Dot16) util_FixDiv(util_FixMul(nPtSize, (F16Dot16)(descender << 16)), (F16Dot16)(((t->fTop26Dot6 << 10) - ((t->height + 1) << 16))));
#endif 
			} 

			if(!flag && algorithm != 2)
			{
					while(	(fTop < (ascender)) && 
							((fTop - t->height +1 ) > descender))
					{
						T2KCM_FREE_LASTCHUNK();
#ifndef ENABLE_FRACTIONAL_SIZE
						nPtSize++;
#else
						nPtSize = nPtSize + decFactor;	
#endif 

					t->yPixelsPerEm16Dot16 = GET_FIXED_SIZE(nPtSize);
						T2K_NewTransformationInternal( t, false, t->xPixelsPerEm, GET_INT_SIZE(nPtSize), &trans );

					t->font->greyScaleLevel = greyScaleLevel;
#ifdef ENABLE_STRKCONV
					
					FF_SET_STROKING( t->font,  !(greyScaleLevel != 0 &&
						(t->xPixelsPerEm <= ENABLE_STRKCONV ||
						t->yPixelsPerEm <= ENABLE_STRKCONV)) );
#else
					
					FF_SET_STROKING( t->font, 1 );
#endif 
						setT2KScaleFactors(GET_FIXED_SIZE(nPtSize), t->upem, &t->yScale);

						T2KDoGriddingSetUp( t );
						T2K_RenderGlyphInternal( t, aCode, 0, xFracPenDelta, yFracPenDelta, greyScaleLevel, cmd );
						fTop = (t->fTop26Dot6 >> 6);

#ifdef ENABLE_FRACTIONAL_SIZE
						
						numSpaceLines = 0x00;
						T2K_SmartScaleGetBlankLine(t, greyScaleLevel, &numSpaceLines, &decFactor, &algorithm, 0x01);

						if((fTop - numSpaceLines) == ascender)
						{
							numSpaceLines = 0xFF;
							break;
						}
						fTop = fTop - numSpaceLines;
#endif 
					}
					if(	
#ifdef ENABLE_FRACTIONAL_SIZE
						(numSpaceLines != 0xFF) &&
#endif 
						(nPtSize > 0) && ((fTop > (ascender)) || ((fTop - t->height +1 ) < descender)))
					{
						T2KCM_FREE_LASTCHUNK();
#ifndef ENABLE_FRACTIONAL_SIZE
						nPtSize--;
#else
						nPtSize = nPtSize - decFactor;
#endif 

					t->yPixelsPerEm16Dot16 = GET_FIXED_SIZE(nPtSize);
						T2K_NewTransformationInternal( t, false, t->xPixelsPerEm, GET_INT_SIZE(nPtSize), &trans );

					t->font->greyScaleLevel = greyScaleLevel;
#ifdef ENABLE_STRKCONV
					
					FF_SET_STROKING( t->font,  !(greyScaleLevel != 0 &&
						(t->xPixelsPerEm <= ENABLE_STRKCONV ||
						t->yPixelsPerEm <= ENABLE_STRKCONV)) );
#else
					
					FF_SET_STROKING( t->font, 1 );
#endif 
						setT2KScaleFactors(GET_FIXED_SIZE(nPtSize), t->upem, &t->yScale);

						T2KDoGriddingSetUp( t );
						T2K_RenderGlyphInternal( t, aCode, 0, xFracPenDelta, yFracPenDelta, greyScaleLevel, cmd );
						fTop = (t->fTop26Dot6 >> 6);
					}
					
			}
		}

		
		if(GET_INT_SIZE(nPtSize) != yPixelPerEmOld)
		{
			T2K_NewTransformationInternal( t, false, t->xPixelsPerEm, yPixelPerEmOld, &trans );
			setT2KScaleFactors((F16Dot16)yPixelPerEmOld << 16, t->upem, &t->yScale);	
		}
		
#ifndef ENABLE_FRACTIONAL_SIZE
		CLIENT_ASSERT((t->fTop26Dot6 >> 6) <= ascender );
		CLIENT_ASSERT(((t->fTop26Dot6 >> 6) - t->height +1 ) >= descender) ;
#endif 
	}
}
#endif	

#endif 

#ifdef ENABLE_T2KPATH


T2K * NewT2K_Path( tsiMemObject *mem, sfntClass *font, int *errCode )
{
	T2K *t = NULL;
	CLIENT_ASSERT( errCode != NULL );

	if ( mem == NULL )
	{
		*errCode = T2K_ERR_MEM_IS_NULL;
	}
	else if ((*errCode = CLIENT_SETJMP(mem->env)) == 0 )
	{
		
		t = (T2K *)tsi_AllocMem( mem, sizeof( T2K ) );
		t->mem				= mem;
		t->font				= font;

		Init_t2kClass(t);
		t->glyph			= NULL;
		t->glyphIndex		= 0;
		t->hintHandle		= NULL;
		t->baseAddr			= NULL;
		t->baseARGB			= NULL;
		t->internal_baseAddr = false;
		t->internal_baseARGB = false;
        
#ifdef ENABLE_FONT_STRING
		t->nameString8		= NULL;
		t->nameString16		= NULL;
#endif 
		t->theCache			= NULL;
		t->GetCacheMemory	= NULL;
		t->theFM			= NULL;
		t->FMRenderGlyph	= NULL;
		t->BitmapFilter		= NULL;
		t->filterParamsPtr	= NULL;
		t->bitRange255		= false;
		t->bitDepth			= 0;
		t->remapBits		= NULL;
	}
	else
	{
		
		tsi_EmergencyShutDown( mem );
	}

	return t;
}


uint32 T2K_GetPathGID( T2K *scaler )
{
	return (++(scaler->font->numGlyphs));
}

void DeleteT2K_Path( T2K *t, int *errCode )
{
	if ((*errCode = CLIENT_SETJMP(t->mem->env)) == 0 )
	{
		
		tsi_DeAllocMem( t->mem, (void*)t );
		*errCode = 0;
	}
	else
	{
		
		tsi_EmergencyShutDown( t->mem );
	}
}

static void T2K_RenderPathInternal( T2K *t, uint8 greyScaleLevel, uint16 cmd )
{
	T2KPath *path = t->path;
	F26Dot6 *xPtr = NULL;
	F26Dot6 *yPtr = NULL;

	int pointCount = path->pointCount;
	int32 i = 0;
	int n = pointCount + SbPtCount;

	int smart_droput = true;
	int include_stubs = false;
	int xWeightIsOne = 0;
	int xDropOutControl = path->dropOutControl;
	int yDropOutControl = path->dropOutControl;
	int szXPtr, szYPtr;	

	tsiScanConv *sc = NULL;
	int32 extraDimension = 0;

	tsi_Assert( t->mem, greyScaleLevel <= GREY_SCALE_BITMAP_EXTREME_QUALITY, T2K_ERR_BAD_GRAY_CMD );

	T2K_PurgeMemoryInternal( t, 1 );

	szXPtr = szYPtr = n << 2; 
	xPtr = (F26Dot6*)tsi_AllocMem( t->mem, szXPtr + szYPtr  );
	yPtr = (F26Dot6*)&(xPtr[n]);

	CLIENT_MEMCPY(xPtr, path->x, szXPtr );
	CLIENT_MEMCPY(yPtr, path->y, szYPtr );

	
	if (greyScaleLevel == 0)
		t->bitDepth = 1;
	else
	{
		if (t->bitRange255)
			t->bitDepth = 8;
		else
			t->bitDepth = 7;
	}

	t->xLinearAdvanceWidth16Dot16 = 0;
	t->yLinearAdvanceWidth16Dot16 = 0;

	t->vert_yLinearAdvanceWidth16Dot16 = 0;
	t->vert_xLinearAdvanceWidth16Dot16 = 0;

	if ( !t->is_Identity )
	{
		F16Dot16 t00 = path->trnsMtrx.t00;
		F16Dot16 t01 = path->trnsMtrx.t01;
		F16Dot16 t10 = path->trnsMtrx.t10;
		F16Dot16 t11 = path->trnsMtrx.t11;
		register F26Dot6 tmpX, tmpY;

		if ( t01 == 0 && t10 == 0 )
		{
			for ( i = 0; i < n; i++ )
			{
				xPtr[i] = util_FixMul( t00, xPtr[i] );
				yPtr[i] = util_FixMul( t11, yPtr[i] );
			}
		}
		else
		{
			for ( i = 0; i < n; i++ )
			{
				xPtr[i] = util_FixMul( t00, xPtr[i] ) + util_FixMul( t01, yPtr[i] );
				yPtr[i] = util_FixMul( t10, xPtr[i] ) + util_FixMul( t11, yPtr[i] );
			}
		}

		tmpX = t->xLinearAdvanceWidth16Dot16;
		t->xLinearAdvanceWidth16Dot16 = util_FixMul( t00, tmpX );
		t->yLinearAdvanceWidth16Dot16 = util_FixMul( t10, tmpX );

		tmpY = t->vert_yLinearAdvanceWidth16Dot16;
		t->vert_xLinearAdvanceWidth16Dot16 = util_FixMul( t01, tmpY );
		t->vert_yLinearAdvanceWidth16Dot16 = util_FixMul( t11, tmpY );
	}

	xWeightIsOne = (int8)(t->xWeightIsOne && t->ag_xPixelsPerEm <= 24);

	
	t->baseARGB = NULL;
	t->baseAddr = NULL;
	t->rowBytes = 0;
	t->width = 0;
	t->height = 0;
	t->fTop26Dot6 = 0;
	t->fLeft26Dot6 = 0;
	t->vert_fTop26Dot6 = 0;
	t->vert_fLeft26Dot6 = 0;


	sc = tsi_NewScanConv( t->mem, path->contourCount,
							path->sp, path->ep,
							xPtr, yPtr,
							(int8*)path->onCurve, greyScaleLevel,
							(int8)2,
							(int8)xDropOutControl, (int8)yDropOutControl,
							smart_droput, include_stubs, t->oneHalfFUnit,
							t->force_same_bm_size);

	if (t->okForBitCreationToTalkToCache)
	{
		MakeBits( sc, (int8)xWeightIsOne, (int8)(cmd & T2K_SKIP_SCAN_BM), t->GetCacheMemory,
					t->theCache, t->bitRange255, t->remapBits, extraDimension );
	}
	else
	{
		MakeBits( sc, (int8)xWeightIsOne, (int8)(cmd & T2K_SKIP_SCAN_BM), NULL, NULL ,
					t->bitRange255, t->remapBits, extraDimension );
	}

	t->internal_baseAddr = sc->internal_baseAddr;
	t->width			 = sc->right  - sc->left;
	t->height			 = sc->bottom - sc->top;
	t->fTop26Dot6		 = sc->fTop26Dot6;
	t->fLeft26Dot6		 = sc->fLeft26Dot6;
	t->vert_fTop26Dot6	 = sc->fTop26Dot6;
	t->vert_fLeft26Dot6	 = sc->fLeft26Dot6;
	t->rowBytes			 = sc->rowBytes;

	t->xAdvanceWidth16Dot16	= (F16Dot16)t->width << 16;
	t->yAdvanceWidth16Dot16	= (F16Dot16)t->width << 16;

	t->baseAddr = sc->baseAddr;
	sc->baseAddr = NULL; 
	t->baseARGB = NULL;

	t->fLeft26Dot6 &= ~63;
	t->fTop26Dot6  &= ~63;
	tsi_DeleteScanConv( sc );

	T2K_PurgeMemoryInternal( t, 0 );

	tsi_DeAllocMem(t->mem, xPtr);
}


void T2K_RenderPath( T2K *t, uint8 greyScaleLevel, uint16 cmd, int *errCode )
{
#define ABS(x)		(((x) < 0) ? -(x):(x))

	if( (t->path == NULL) || (cmd & T2K_SKIP_SCAN_BM) || !(cmd & T2K_SCAN_CONVERT))
		return;

	CLIENT_ASSERT( errCode != NULL );

	if ((*errCode = CLIENT_SETJMP(t->mem->env)) == 0 )
	{
		
		tsi_Assert( t->mem, t->mem->state == T2K_STATE_ALIVE, T2K_ERR_USE_PAST_DEATH );

		t->font->greyScaleLevel = greyScaleLevel;
		t->okForBitCreationToTalkToCache = (int)((t->GetCacheMemory != NULL) &&
												 (t->BitmapFilter == NULL));

		t->okForFilterToTalkToCache = 1;
		t->embeddedBitmapWasUsed = false;
		T2K_RenderPathInternal( t, greyScaleLevel, (uint16)(cmd & T2K_SCAN_CONVERT) );

		t->horizontalMetricsAreValid	= true;
		t->verticalMetricsAreValid		= false;
	}
	else
	{
		
		tsi_EmergencyShutDown( t->mem );
	}
}


void T2K_SetPath( T2K *t, T2KPath *p )
{
	if(p->pointCount > 1)
	{
		t->path = p;
	}
	else
	{
		t->path = NULL;
	}
}

#endif




