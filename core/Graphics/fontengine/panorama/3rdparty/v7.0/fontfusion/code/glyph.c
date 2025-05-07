/*
	$Header: /home/archive/FontFusion/FontFusion/core/glyph.c,v 1.14 2012/01/19 21:11:59 sflynn Exp $

 * glyph.c
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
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
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_GLYPH_HEADER
#ifdef ENABLE_FF_CURVE_CONVERSION
#include FF_UTIL_HEADER
#endif
#ifdef ENABLE_ORION
#include FF_ORION_HEADER
#endif


#ifdef ENABLE_TTF_FONT

int ReadDeltaXYValue( InputStream *in, int16 *dxPtr, int16 *dyPtr )
{
	int dx, dy;
	int d1, d2; 
	int quadrant;
	uint32 w1;

	w1 = ReadUnsignedByteMacro( in );
	w1 <<= 8;
	w1 |= ReadUnsignedByteMacro( in );
	
	quadrant = (int)(w1 >> 14);
	w1 &= 0x3fff;

	if ( w1 < BASE1 ) {
		
		if ( w1 == 0 && quadrant <= 1 ) {
			int16 theDx, theDy;
			theDx = ReadUnsignedByteMacro( in );
			theDx <<= 8;
			theDx |= ReadUnsignedByteMacro( in );
			theDy = ReadUnsignedByteMacro( in );
			theDy <<= 8;
			theDy |= ReadUnsignedByteMacro( in );
			*dxPtr = theDx;
			*dyPtr = theDy;
			return quadrant == 0 ? 1 : 0; 
		} else {
			d1 = (int)w1;
			d2 = 0;
		}
	} else if ( w1 < BASE2 ) {
		w1 -= BASE1;
		
		d1 = (int)((int16)w1 / 102 + 1);
		d2 = (int)((int16)w1 % 102 + 1);
	} else if ( w1 < BASE3 ) {
		w1 -= BASE2;
		w1 <<= 8;
		w1 |= ReadUnsignedByteMacro( in );
		
		d1 = (int)(w1 / 724 + 1);
		d2 = (int)(w1 % 724 + 1);
	} else {
		w1 -= BASE3;
		w1 <<= 8;
		w1 |= ReadUnsignedByteMacro( in );
		w1 <<= 8;
		w1 |= ReadUnsignedByteMacro( in );
		
		d1 = (int)(w1 / 10650);
		d2 = (int)(w1 % 10650);
	}

	dx = dy = 0; 
	switch ( quadrant ) {
	case 0:
		dx = d1;
		dy = d2;
		break; 
	case 1:
		dx = -d2;
		dy = d1;
		break; 
	case 2:
		dx = -d1;
		dy = -d2;
		break; 
	case 3:
		dx = d2;
		dy = -d1;
		break; 
	}
	d1 = 1 - (dx & 1); 
	*dxPtr = (int16)(dx >>1);
	*dyPtr = (int16)dy;

	return d1;
}


#ifdef ENABLE_ORION
int ReadOrionDeltaXYValue( InputStream *in, void *model, int16 *dxPtr, int16 *dyPtr )
{
	int dx, dy;
	int d1, d2; 
	int quadrant;
	uint32 w1;
	uint8 b0, b1;
	OrionModelClass *orion = (OrionModelClass *)model;

	CLIENT_ASSERT( orion != 0 );

	b0 = SCODER_ReadSymbol( orion->literal[ orion->OrionState ], in );
	
	d2 = (b0+b0) + (orion->OrionState&1);
	d2 = d2 % orion->num_eb2;
	b1 = SCODER_ReadSymbol( orion->literal[ d2 + orion->num_eb1 ], in );

	w1 = b0;
	w1 <<= 8;
	w1 |= b1;
	
	quadrant = (int)(w1 >> 14);
	w1 &= 0x3fff;

	if ( w1 < BASE1 ) {
		
		if ( w1 == 0 && quadrant <= 1 ) {
			int16 theDx, theDy;
			theDx = SCODER_ReadSymbol( orion->literal[orion->num_e-1], in );
			theDx <<= 8;
			theDx |= SCODER_ReadSymbol( orion->literal[orion->num_e-1], in );
			theDy = SCODER_ReadSymbol( orion->literal[orion->num_e-1], in );
			theDy <<= 8;
			theDy |= SCODER_ReadSymbol( orion->literal[orion->num_e-1], in );
			*dxPtr = theDx;
			*dyPtr = theDy;
			return quadrant == 0 ? 1 : 0; 
		} else {
			d1 = (int)w1;
			d2 = 0;
		}
	} else if ( w1 < BASE2 ) {
		w1 -= BASE1;
		
		d1 = (int)(w1 / 102 + 1);
		d2 = (int)(w1 % 102 + 1);
	} else if ( w1 < BASE3 ) {
		w1 -= BASE2;
		w1 <<= 8;
		w1 |= SCODER_ReadSymbol( orion->literal[orion->num_e-1], in );
		
		d1 = (int)(w1 / 724 + 1);
		d2 = (int)(w1 % 724 + 1);
	} else {
		w1 -= BASE3;
		w1 <<= 8;
		w1 |= SCODER_ReadSymbol( orion->literal[orion->num_e-1], in );
		w1 <<= 8;
		w1 |= SCODER_ReadSymbol( orion->literal[orion->num_e-1], in );
		
		d1 = (int)(w1 / 10650);
		d2 = (int)(w1 % 10650);
	}

	dx = dy = 0; 
	switch ( quadrant ) {
	case 0:
		dx = d1;
		dy = d2;
		break; 
	case 1:
		dx = -d2;
		dy = d1;
		break; 
	case 2:
		dx = -d1;
		dy = -d2;
		break; 
	case 3:
		dx = d2;
		dy = -d1;
		break; 
	}
	d1 = 1 - (dx & 1); 
	*dxPtr = (int16)(dx >>1);
	*dyPtr = (int16)dy;
	return d1;
}

#endif 

#ifndef ENABLE_WRITE
void TEST_T2K_GLYPH( tsiMemObject *mem )
{
	UNUSED(mem);
}
#endif



void glyph_AllocContours( GlyphClass *t, int16 contourCountMax )
{
	int16 ctr;
	int16	*sp;			
	int16	*ep;			

	if ( t->contourCountMax < contourCountMax ) {
		t->contourCountMax = contourCountMax;
		sp = (int16*) tsi_AllocMem( t->mem, sizeof(int16) * contourCountMax * 2);
		ep = &sp[ contourCountMax ];

		for ( ctr = 0; ctr < t->contourCount; ctr++ ) {
			sp[ctr] = t->sp[ctr];
			ep[ctr] = t->ep[ctr];
		}
		if ( t->sp != t->ctrBuffer )tsi_DeAllocMem( t->mem, t->sp );
		t->sp = sp;
		t->ep = ep;
	}
}

#ifdef T1_OR_T2_IS_ENABLED
void glyph_CloseContour( GlyphClass *t )
{
	int16 ctr, point;

	
	if ( t->pointCount == 0 || ( t->contourCount > 0 &&
					t->ep[t->contourCount-1] == t->pointCount-1 ) ) {
		return;  
	}

	glyph_AllocContours( t, (int16)(t->contourCount + 2) );

	if ( t->pointCount <= 0 ) {
		t->ep[t->contourCount] = 0;
	} else {
		t->ep[t->contourCount] = (int16)(t->pointCount - 1);
	}
	t->contourCount++;

	point = 0;
	for ( ctr = 0; ctr < t->contourCount; ctr++ ) {
		t->sp[ctr] = point;
		point = (int16)(t->ep[ctr] + 1);
	}
	
	if ( t->pointCount > 0 ) {
		int16 ptA, ptB;

		ptA = t->sp[t->contourCount-1];
		ptB = t->ep[t->contourCount-1];

		if ( ptB > ptA && t->oox[ptA] == t->oox[ptB] && t->ooy[ptA]
				== t->ooy[ptB] && t->onCurve[ptA] == t->onCurve[ptB] ) {
			t->pointCount--;
			t->ep[t->contourCount-1] = (int16)(t->pointCount - 1);
		}
	}
}
#endif 

#ifdef ENABLE_T2KE

static void AllocNewColorPlane( GlyphClass *glyph )
{
	glyph->colorPlaneCount++;

	if ( glyph->colorPlaneCount > glyph->colorPlaneCountMax ) {
		glyph->colorPlaneCountMax = glyph->colorPlaneCount + (glyph->colorPlaneCount>>1) + 8;
		if ( glyph->colors == NULL ) {
			glyph->colors = (tsiColorDescriptor *)tsi_AllocMem( glyph->mem, glyph->colorPlaneCountMax * sizeof(tsiColorDescriptor) );
		} else {
			glyph->colors = (tsiColorDescriptor *)tsi_ReAllocMem( glyph->mem, glyph->colors, glyph->colorPlaneCountMax * sizeof(tsiColorDescriptor) );
		}
	}
	CLIENT_ASSERT( glyph->colors != NULL );
}

void glyph_CloseColorContour( GlyphClass *glyph, tsiColorDescriptor *color )
{
	int16 index = glyph->colorPlaneCount-1;
	glyph_CloseContour( glyph );
	if ( index >= 0 && glyph->colors[index].curveType == color->curveType &&
				glyph->colors[index].paintType 	== color->paintType && color->paintType == 0 &&
				glyph->colors[index].ARGB 		== color->ARGB ) {
		glyph->colors[index].numContoursInThisPlane++;
	} else {
		CLIENT_ASSERT( glyph->contourCount != 1 || glyph->colorPlaneCount == 0 );
		AllocNewColorPlane( glyph );
		index = glyph->colorPlaneCount-1;
		glyph->colors[index] = *color;
		glyph->colors[index].numContoursInThisPlane = 1;
	}
}
#endif


#ifdef ENABLE_PRINTF
void glyph_PrintPoints( GlyphClass *t )
{
	int i;

	printf("+++++\n");
	printf("t->contourCount = %d\n", t->contourCount );
	if ( t->contourCount > 0 ) {
		for ( i = 0; i < t->contourCount; i++ ) {
			printf("%d: sp = %d, ep = %d\n", i, t->sp[i], t->ep[i] );
		}
		for ( i = 0; i <= t->ep[ t->contourCount-1 ]; i++ ) {
			printf("%d: x = %d, y = %d, %s\n", i, t->oox[i], t->ooy[i], t->onCurve[i] ? "on" : "off" );
		}
	}
}
#endif

#ifdef ENABLE_CLIP_EMBOLDENING
void glyph_IncreasePointMemory( GlyphClass *t)
{
	register int16 *oox, *ooy;
	register int16 *ooxOld, *ooyOld;
	register F26Dot6  *x, *y;
	register F26Dot6  *xOld, *yOld;
	register uint8 *onCurve;
	register uint8 *onCurveOld;

	F26Dot6 *memBase;
	int i, limit;

	{
		
		memBase = t->x; ooxOld = t->oox; ooyOld = t->ooy; onCurveOld = t->onCurve;
		xOld = t->x; yOld = t->y;
		limit = t->pointCountMax;
		AllocGlyphPointMemory( t, t->pointCountMax + (t->pointCountMax >> 1 ) + 32 );
		oox = t->oox; ooy = t->ooy; onCurve = t->onCurve; x = t->x; y = t->y;

		
		for ( i = 0; i < limit; i++ ) {
			oox[i]		= ooxOld[i];
			ooy[i]		= ooyOld[i];
			x[i]		= xOld[i];
			y[i]		= yOld[i];
			onCurve[i]	= onCurveOld[i];
		}
		tsi_FastDeAllocN( t->mem, memBase, T2K_FB_POINTS); 
	}

}
#endif

#ifdef T1_OR_T2_IS_ENABLED
void glyph_AddPoint( GlyphClass *t, int32 x, int32 y, uint8 onCurveBit )
{
	register int16 *oox, *ooy;
	register int16 *ooxOld, *ooyOld;
	register uint8 *onCurve;
	register uint8 *onCurveOld;
	F26Dot6 *memBase;
	int i, limit;

	if ( t->pointCount >= t->pointCountMax ) {
		
		memBase = t->x; ooxOld = t->oox; ooyOld = t->ooy; onCurveOld = t->onCurve;
		AllocGlyphPointMemory( t, t->pointCountMax + (t->pointCountMax >> 1 ) + 32 );
		oox = t->oox; ooy = t->ooy; onCurve = t->onCurve;

		limit = t->pointCount + SbPtCount;
		for ( i = 0; i < limit; i++ ) {
			oox[i]		= ooxOld[i];
			ooy[i]		= ooyOld[i];
			onCurve[i]	= onCurveOld[i];
		}
		tsi_FastDeAllocN( t->mem, memBase, T2K_FB_POINTS); 
	}
	i = t->pointCount;
	t->oox[i]		= (int16)x;
	t->ooy[i]		= (int16)y;
	t->onCurve[i]	= onCurveBit;
	t->pointCount	= (int16)(i + 1);
}

void glyph_StartLine( GlyphClass *t, int32 x, int32 y )
{
	int prevPoint = t->pointCount-1;

	
	if (prevPoint < 0 ||	
		t->oox[prevPoint] != x || t->ooy[prevPoint] != y ||	
		(t->contourCount != 0 && (t->ep[t->contourCount-1] == (t->pointCount - 1)) )	
		) {
			glyph_AddPoint( t, x, y, 1 );
		}
}

#endif 



GlyphClass *New_EmptyGlyph( tsiMemObject *mem, int16 lsb, uint16 aw, int16 tsb, uint16 ah )
{
	register int16 *oox, *ooy;
	register int pointCount;
	GlyphClass *t = (GlyphClass *) tsi_FastAllocN( mem, sizeof( GlyphClass ), T2K_FB_GLYPH);

	t->mem				= mem;
	t->sp	= t->ep		= NULL;
	t->componentData	= NULL;
	t->x = t->y			= NULL;

	t->colorPlaneCount		= 0;
	t->colorPlaneCountMax	= 0;
#ifdef ENABLE_T2KE
	t->colors				= NULL;
#endif
	t->curveType			= 2;
	t->contourCountMax		= 0;
	t->pointCountMax		= 0;
	t->componentSizeMax		= 0;

	t->contourCount			= 0;
	t->xmin					= 0;
	t->ymin					= 0;
	t->xmax					= 0;
	t->ymax					= 0;
	pointCount				= 0;
	t->componentSize		= 0;
	t->hintLength			= 0;
	t->hintFragment			= NULL;

	AllocGlyphPointMemory( t, pointCount );
	oox = t->oox; ooy = t->ooy;

	ooy[pointCount + 0] = 0;
	oox[pointCount + 0] = 0;
	UNUSED(lsb);

	ooy[pointCount + 1] = 0;
	oox[pointCount + 1] = (int16)(oox[pointCount + 0] + aw);

#if SbPtCount >= 4
	ooy[pointCount + 2] = (int16)(t->ymax + tsb);
	oox[pointCount + 2] = 0;

	ooy[pointCount + 3] = (int16)(ooy[pointCount + 2] - ah);
	oox[pointCount + 3] = 0;
#else
	UNUSED(tsb);
#endif
	t->pointCount = (int16)pointCount;
	
	return t; 
}


#ifdef ENABLE_ORION
static uint32 ReadScoderUnsignedNumber( InputStream *in, SCODER *sc )
{
	uint8 value;
	uint32 n = 0;
	uint32 shift = 0;

	do {
		value = SCODER_ReadSymbol( sc, in );
		n |= ((value & 0x7f) << shift );
		shift += 7;
	} while (value & 0x80);
	return n; 
}
#endif


#ifdef BAD_CONTOUR_DIRECTION_TEST

static void FlipContourDirection(GlyphClass *glyph)
{
	int16	ctr, j;
	int16	*oox = 	glyph->oox;
	int16	*ooy = 	glyph->ooy;
	uint8	*onCurve = glyph->onCurve;

	for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
		int16	flips, start, end;

		start	= glyph->sp[ctr];
		end		= glyph->ep[ctr];

		flips = (int16)((end - start)/2);
		start++;
		for ( j = 0; j < flips; j++ ) {
			int16	tempX, tempY;
			uint8	pointType;
			int16   indexA = (int16)(start + j);
			int16   indexB = (int16)(end   - j);

			tempX				= oox[indexA];
			tempY				= ooy[indexA];
			pointType			= onCurve[indexA];

			oox[indexA]			= oox[indexB];
			ooy[indexA]			= ooy[indexB];
			onCurve[indexA]		= onCurve[indexB];

			oox[indexB]			= tempX;
			ooy[indexB]			= tempY;
			onCurve[indexB]		= pointType;
		}
	}
}
#endif 


GlyphClass *New_GlyphClassT2K( tsiMemObject *mem, register InputStream *in, int8 readHints, int16 lsb, uint16 aw, int16 tsb, uint16 ah, void *model )
{
	register int i;
	register int16 *oox, *ooy;
	register uint8 *onCurve;
	register int pointCount;
	GlyphClass *t = (GlyphClass *) tsi_FastAllocN( mem, sizeof( GlyphClass ), T2K_FB_GLYPH);
	register int16 xmin, ymax;


	UNUSED(model);
	UNUSED(readHints);

	t->mem				= mem;
	oox	= ooy			= NULL;
	t->sp	= t->ep		= NULL;
	t->componentData	= NULL;
	t->x = t->y 		= NULL;

	t->colorPlaneCount		= 0;
	t->colorPlaneCountMax	= 0;
#ifdef ENABLE_T2KE
	t->colors				= NULL;
#endif
	t->curveType			= 2;
	t->contourCountMax		= 0;
	t->pointCountMax		= 0;

	t->contourCount			= ReadInt16( in );
	t->xmin 				= 0;
	t->ymin 				= 0;
	t->xmax 				= 0;
	t->ymax 				= 0;
	pointCount 				= 0;
	t->componentSize		= 0;
	t->hintLength 			= 0;
	t->hintFragment			= NULL;

	if ( t->contourCount < 0 ) {
		
		int16 flags;
		int glyphIndex;
		register int16 *componentData;
		register int32 componentSize = 0;

		t->componentSizeMax		= 1024;
		componentData			= (int16*)tsi_AllocMem( t->mem, t->componentSizeMax * sizeof(int16) );
		do {
			if ( componentSize >= t->componentSizeMax - 10 ) {
				
				t->componentSizeMax += t->componentSizeMax/2;
				componentData = (int16*) tsi_ReAllocMem( t->mem, componentData, t->componentSizeMax * sizeof(int16) );
				CLIENT_ASSERT( componentData != NULL );
#ifdef KLC_WRK
				if (componentData == NULL)
					return NULL;
#endif
			}
			flags = ReadInt16( in );
			
			componentData[ componentSize++] = flags;

			glyphIndex = ReadInt16( in );
			CLIENT_ASSERT( glyphIndex >= 0 );
			componentData[ componentSize++] = (int16)glyphIndex;
			if ( (flags & ARG_1_AND_2_ARE_WORDS) != 0 ) {
				
				componentData[ componentSize++] = ReadInt16( in );
				componentData[ componentSize++] = ReadInt16( in );
			} else {
				
				componentData[ componentSize++] = ReadInt16( in );
			}

			if ( (flags & WE_HAVE_A_SCALE) != 0 ) {
				
				componentData[ componentSize++] = ReadInt16( in );
			} else if ( (flags & WE_HAVE_AN_X_AND_Y_SCALE) != 0 ) {
				
				componentData[ componentSize++] = ReadInt16( in );
				componentData[ componentSize++] = ReadInt16( in );
			} else if ( (flags & WE_HAVE_A_TWO_BY_TWO) != 0 ) {
				
				componentData[ componentSize++] = ReadInt16( in );
				componentData[ componentSize++] = ReadInt16( in );
				componentData[ componentSize++] = ReadInt16( in );
				componentData[ componentSize++] = ReadInt16( in );
			}
		} while ( (flags & MORE_COMPONENTS) != 0 );

		t->hintLength = 0;
		AllocGlyphPointMemory( t, pointCount );
		oox = t->oox; ooy = t->ooy; 
		t->componentData = componentData;
		t->componentSize = componentSize;
	} else if ( t->contourCount > 0 ) {
		int16 x, y;
		int16 stmp = 0;
#ifdef ENABLE_ORION
		OrionModelClass *orion = (OrionModelClass *)model;
		int32	switchPos, numSwitches;
		uint8	*switchData = NULL;
#endif


		
		if ( t->contourCount <= T2K_CTR_BUFFER_SIZE ) {
			t->sp = t->ctrBuffer;
			t->ep = &t->sp[T2K_CTR_BUFFER_SIZE];
		} else {
			t->sp = (int16*) tsi_AllocMem( t->mem, sizeof(int16) * 2 * t->contourCount);
			t->ep   = &t->sp[t->contourCount];
		}

		for ( i = 0; i < t->contourCount; i++ ) {
			t->sp[i]	= stmp;

#ifdef ENABLE_ORION
			if ( orion != NULL ) {
				t->ep[i] = (int16)(ReadScoderUnsignedNumber( in, orion->ep) + stmp);
			} else {
				t->ep[i] = (int16)(ReadUnsignedNumber( in ) + stmp);
			}
#else
			t->ep[i] = (int16)(ReadUnsignedNumber( in ) + stmp);
#endif

			stmp = (int16)(t->ep[i] + 1);
		}
		pointCount = stmp;

		t->hintLength = 0;

#ifdef ENABLE_ORION
		if ( orion != NULL ) {
			numSwitches = (pointCount+7)/8;;
			switchData = (uint8*) tsi_AllocMem( mem, numSwitches * sizeof( uint8 ) );
			for ( switchPos = 0; switchPos < numSwitches; switchPos++ ) {
				switchData[ switchPos ] = SCODER_ReadSymbol( orion->control, in ); 
			}
			orion->OrionState = ORION_STATE_0 % orion->num_eb1; ;
		}
		switchPos = 0;

#endif

		AllocGlyphPointMemory( t, pointCount );
		oox = t->oox; ooy = t->ooy; onCurve = t->onCurve;

		t->contourCountMax	= t->contourCount;
		t->pointCountMax	= (int16)pointCount;
		x = y = 0;
		xmin = 0x7fff;
		ymax = -0x7fff;
		for ( i = 0; i < pointCount; i++ ) {
			int16 dx, dy;
#ifdef ENABLE_ORION
			if ( orion != NULL ) {
				if ( switchData[ switchPos>>3 ] & (1 << (switchPos&7)) ) {
					uint8 index;
					int i256 = orion->OrionState << 8;
					
					index		= SCODER_ReadSymbol( orion->copy[ orion->OrionState ], in );
					
					i256       += index;
					dx			= orion->dx[i256];
					dy			= orion->dy[i256];
					onCurve[i]	= (uint8)orion->onCurve[i256];
					
				} else {
					
					onCurve[i] = (uint8)ReadOrionDeltaXYValue( in, orion, &dx, &dy );
					
				}
				switchPos++;
				Set_OrionState( orion, dx, dy, (int8)onCurve[i] );
			} else {
				onCurve[i] = (uint8)ReadDeltaXYValue( in, &dx, &dy );
			}

#else
			onCurve[i] = (uint8)ReadDeltaXYValue( in, &dx, &dy );
#endif
			x = (int16)(x + dx);
			y = (int16)(y + dy);
			if ( x < xmin )
				xmin = x;
			if ( y > ymax )
				ymax = y;
			oox[i] = x;
			ooy[i] = y;
		}
		t->xmin = xmin;
		t->ymax = ymax;
#ifdef ENABLE_ORION
		tsi_DeAllocMem( mem, (void*)switchData );
#endif
#ifdef WILL_MESS_UP_COMPOSITES
		if ( t->xmin != lsb ) {
			int16 error = (int16)(t->xmin - lsb);
			for ( i = 0; i < pointCount; i++ ) {
				oox[i] = (int16)(oox[i] - error);
			}
			t->xmin = lsb; t->xmax = (int16)(t->xmax - error);
		}
#endif 
	}

	ooy[pointCount + 0] = 0;
	oox[pointCount + 0] = (int16)(t->xmin - lsb);

	ooy[pointCount + 1] = 0;
	oox[pointCount + 1] = (int16)(oox[pointCount + 0] + aw);

#if SbPtCount >= 4
	{
		int32 xMid = (oox[pointCount + 0] + oox[pointCount + 1]) >> 1;
		ooy[pointCount + 2] = (int16)(t->ymax + tsb);
		oox[pointCount + 2] = (int16)xMid;

		ooy[pointCount + 3] = (int16)(ooy[pointCount + 2] - ah);
		oox[pointCount + 3] = (int16)xMid;
	}
#else
tsb;ah;
#endif
	t->pointCount = (int16)pointCount;
	

#ifdef BAD_CONTOUR_DIRECTION_TEST
	FlipContourDirection(t);
#endif
	return t; 
}



void Add_GlyphClass( GlyphClass **tPtr, GlyphClass *addMe, uint16 flags, int32 arg1, int32 arg2 )
{
	register int i, j;
	GlyphClass *t;
	int pointCount, n, contourCount;
	int16 *sp, *ep, *oox, *ooy;
	uint8 *onCurve;
	F26Dot6 *x, *y, xDelta, yDelta;

	CLIENT_ASSERT( addMe != NULL );
	t = *tPtr;
	if ( t == NULL ) {
		if ( flags & ARGS_ARE_XY_VALUES ) { 
			xDelta = arg1;
			yDelta = arg2; 
			if ( flags & ROUND_XY_TO_GRID ) {
				xDelta = (xDelta+32) & ~63;
				yDelta = (yDelta+32) & ~63;
			}
			if ( xDelta != 0 || yDelta != 0 ) {
				j = addMe->pointCount;
				for ( i = 0; i < j; i++ ) {
					addMe->x[i] += xDelta;
					addMe->y[i] += yDelta;
				}
			}
		}
		*tPtr = addMe;
		return; 
	}

	pointCount = t->pointCount + addMe->pointCount;
	n = pointCount + SbPtCount;
	contourCount = t->contourCount + addMe->contourCount;

	x				= (int32*) tsi_AllocMem( t->mem, n * ( 2 * sizeof(int32) + 2 * sizeof(int16) + sizeof(uint8)) );
	y				= &x[n];
	oox				= (int16*)&y[n];
	ooy				= &oox[n];
	onCurve			= (uint8*)&ooy[n];

	sp				= (int16*) tsi_AllocMem( t->mem, sizeof(int16) * 2 * contourCount);
	ep				= &sp[contourCount];

	t->pointCountMax   = (int16)pointCount;
	t->contourCountMax = (int16)contourCount;

	for ( i = 0; i < t->pointCount; i++ ) {
		x[i]		= t->x[i];
		y[i]		= t->y[i];

		
		onCurve[i]	= t->onCurve[i] ;
	}

	if ( !(flags & USE_MY_METRICS) ) {
		
		x[pointCount + 0] = t->x[t->pointCount+0];
		y[pointCount + 0] = t->y[t->pointCount+0];
		x[pointCount + 1] = t->x[t->pointCount+1];
		y[pointCount + 1] = t->y[t->pointCount+1];
#if SbPtCount >= 4
		x[pointCount + 2] = t->x[t->pointCount + 2];
		y[pointCount + 2] = t->y[t->pointCount + 2];
		x[pointCount + 3] = t->x[t->pointCount + 3];
		y[pointCount + 3] = t->y[t->pointCount + 3];
#endif
	} else {
		
		x[pointCount + 0] = addMe->x[addMe->pointCount + 0];
		y[pointCount + 0] = addMe->y[addMe->pointCount + 0];
		x[pointCount + 1] = addMe->x[addMe->pointCount + 1];
		y[pointCount + 1] = addMe->y[addMe->pointCount + 1];
#if SbPtCount >= 4
		x[pointCount + 2] = addMe->x[addMe->pointCount + 2];
		y[pointCount + 2] = addMe->y[addMe->pointCount + 2];
		x[pointCount + 3] = addMe->x[addMe->pointCount + 3];
		y[pointCount + 3] = addMe->y[addMe->pointCount + 3];
#endif
	}

	if ( flags & ARGS_ARE_XY_VALUES ) {
		xDelta = arg1;
		yDelta = arg2; 
		if ( flags & ROUND_XY_TO_GRID ) {
			xDelta = (xDelta+32) & ~63;
			yDelta = (yDelta+32) & ~63;
		}
	} else {
		xDelta = t->x[arg1] - addMe->x[arg2];
		yDelta = t->y[arg1] - addMe->y[arg2];
	}

	for ( j = 0, i = t->pointCount; i < pointCount; i++, j++ ) {
		x[i]		= addMe->x[j] + xDelta;
		y[i]		= addMe->y[j] + yDelta;
		onCurve[i]	= addMe->onCurve[j];
	}

	CLIENT_ASSERT( t->contourCount == 0 || t->ep[t->contourCount-1] == t->pointCount-1 );

	for ( i = 0; i < t->contourCount; i++ ) {
		sp[i]	= t->sp[i];
		ep[i]	= t->ep[i];
	}

	for ( j = 0, i = t->contourCount; i < contourCount; i++, j++ ) {
		sp[i]	= (int16)(addMe->sp[j] + t->pointCount);
		ep[i]	= (int16)(addMe->ep[j] + t->pointCount);
	}

	t->pointCount	= (int16)pointCount;
	t->contourCount	= (int16)contourCount;

	tsi_FastDeAllocN( t->mem, t->x, T2K_FB_POINTS); 

	if ( t->sp != t->ctrBuffer )
		tsi_DeAllocMem( t->mem, t->sp );

	t->x = x;
	t->y = y;
	t->oox = oox;
	t->ooy = ooy;
	t->onCurve = onCurve;
	t->sp = sp;
	t->ep = ep;

	t->curveType = addMe->curveType;
}

void AllocGlyphPointMemory( GlyphClass *t, int32 pointCountMax )
{
	register int32 n = pointCountMax + SbPtCount;

	t->x				= (int32*)tsi_FastAllocN( t->mem, n * ( 2 * sizeof(int32) + 2 * sizeof(int16) + sizeof(uint8)), T2K_FB_POINTS );
	t->y				= &t->x[n];
	t->oox				= (int16*)&t->y[n];
	t->ooy				= &t->oox[n];
	t->onCurve			= (uint8*)&t->ooy[n];
	t->pointCountMax 	= pointCountMax;
}

void Delete_GlyphClass( GlyphClass *t )
{
	if ( t != NULL ) {
		tsi_FastDeAllocN( t->mem, t->x, T2K_FB_POINTS); 
		
		
		
		
		if ( t->sp != t->ctrBuffer )
			tsi_DeAllocMem( t->mem, (void*)t->sp );
		
		tsi_FastDeAllocN( t->mem, t->hintFragment, T2K_FB_HINTS );
		tsi_DeAllocMem( t->mem, (void*)t->componentData );

#ifdef ENABLE_T2KE
		tsi_DeAllocMem( t->mem, (void*)t->colors );
#endif
		tsi_FastDeAllocN( t->mem, t, T2K_FB_GLYPH );
	}
}

#ifdef ENABLE_FF_CURVE_CONVERSION


static void glyph_AddPointToXY( GlyphClass *t, F26Dot6 xAdd, F26Dot6 yAdd, uint8 onCurveBit )
{
	register int i, limit;
	register F26Dot6 *x, *y, *xOld, *yOld;
	register uint8 *onCurve, *onCurveOld;
	F26Dot6 *memBase;

	if ( t->pointCount >= t->pointCountMax ) {
		
		memBase = t->x; xOld = t->x; yOld = t->y; onCurveOld = t->onCurve;
		AllocGlyphPointMemory( t, t->pointCount + (t->pointCount >> 2 ) + 64 );
		x = t->x; y = t->y; onCurve = t->onCurve;

		limit = t->pointCount + SbPtCount;
		for ( i = 0; i < limit; i++ ) {
			x[i]		= xOld[i];
			y[i]		= yOld[i];
			onCurve[i]	= onCurveOld[i];
		}
		tsi_FastDeAllocN( t->mem, memBase, T2K_FB_POINTS); 
	}
	i = t->pointCount;
	t->x[i]			= xAdd;
	t->y[i]			= yAdd;
	t->onCurve[i]	= onCurveBit;
	t->pointCount	= (int16)(i + 1);
}


static void ComputeIntersection( F26Dot6 line1_pt1_x, F26Dot6 line1_pt1_y, F26Dot6 line1_pt2_x, F26Dot6 line1_pt2_y,
								 F26Dot6 line2_pt1_x, F26Dot6 line2_pt1_y, F26Dot6 line2_pt2_x, F26Dot6 line2_pt2_y,
								 F26Dot6 *x, F26Dot6 *y )
{
	int32 dx1, dy1, dx2, dy2, x1, y1, x2, y2;
	int32 absDX1, absDY1;
	int32 Num,Denom, t;

	dx1 = line1_pt2_x - line1_pt1_x;	dy1 = line1_pt2_y - line1_pt1_y;
	dx2 = line2_pt2_x - line2_pt1_x;	dy2 = line2_pt2_y - line2_pt1_y;

	x1 = line1_pt1_x; y1 = line1_pt1_y;
	x2 = line2_pt1_x; y2 = line2_pt1_y;

	
	absDX1 =  dx1; if ( absDX1 < 0 ) absDX1 = -absDX1;
	absDY1 =  dy1; if ( absDY1 < 0 ) absDY1 = -absDY1;

	if ( absDX1 >  absDY1 ) {
		Num   = (y2 - y1) - util_FixMul( (x2 - x1), util_FixDiv( dy1, dx1 ) );
		Denom = util_FixMul( dx2, util_FixDiv(dy1,dx1) ) - dy2 ;
	} else if ( absDX1 <  absDY1  ) {
		Num   = util_FixMul((y2 - y1), util_FixDiv(dx1,dy1) ) - (x2 - x1);
		Denom = dx2  - util_FixMul(dy2, util_FixDiv(dx1,dy1) );
	} else { 
		if ( absDX1 != 0 ) {
			dx1 /= absDX1;
			dy1 /= absDY1;

			Num   = (y2 - y1) * dx1 - (x2 - x1) * dy1;
			Denom = dx2 * dy1 - dy2 * dx1;
		} else {
			Num = Denom = 0;
		}
	}

	if ( Denom != 0 ) { 
		t = util_FixDiv( Num, Denom );
		*x = (F26Dot6)( x2 + util_FixMul( dx2, t ) );
		*y = (F26Dot6)( y2 + util_FixMul( dy2, t ) );
	} else {
		*x = (F26Dot6)((line1_pt2_x+line2_pt1_x)/2);
		*y = (F26Dot6)((line1_pt2_y+line2_pt1_y)/2);
	}
}



static void SolveQuadratic( int32 a, int32 b, int32 c,
							F16Dot16 tArr[], int *numRoots)

{
	if ( a != 0 ) {
		F16Dot16 t1, t0, dt;
		int32 val, derrivative, a_t0;
		int i, loop;

		
		
		
		
		

		*numRoots = 0;
		t1 = 0; 
		for ( loop = 0; loop < 2; loop++ ) {
			for ( i = 0; i < 8; i++ ) {
				t0			= t1;
				a_t0		= util_FixMul(t0, a);

				val			= util_FixMul( t0, b + a_t0 ) + c;
				if ( val == 0 )
					break;  

				derrivative = (a_t0 + a_t0) + b;
				if ( derrivative == 0 )
					break; 

				t1			= t0 - util_FixDiv(val, derrivative );
				if ( t1 > ONE16Dot16 || t1 < 0  )
					break; 

				dt			= t1 - t0;
				if ( dt < 2 && dt > -2 )
					break;  
			}
			if ( t1 > 0 && t1 < ONE16Dot16 ) {
				*numRoots = 1;
				tArr[0] = t1;
				break; 
			}
			t1 = ONE16Dot16; 
		}
	} else {
		
		*numRoots = 1;
		tArr[0] = util_FixDiv( -c, b );
	}

#ifdef OLD_FLOATING_POINT_WAY
	

	double  d;
	double  root;
	double  t;

	*numRoots = 0; 
	if (a != 0)
	{
		d = (double)b * (double)b - (double)a * (double)c * 4.0;
		if (d >= 0)
		{
			root = sqrt(d);
			t = (root - b) / (double)(a << 1);
			tArr[0] = (F16Dot16)(ONE16Dot16 * t);
			t = (-root - b) / (double)(a << 1);
			tArr[1] = (F16Dot16)(ONE16Dot16 * t);
			*numRoots = 2;
		}
	}
	else
	{
		if (b != 0)
		{
			t = (double)(-c) / (double)b;
			tArr[0] = (F16Dot16)(ONE16Dot16 * t);
			*numRoots = 1;
		}
	}
#endif 
}


static void FindCubicInflections(
	int16 x0,
	int16 y0,
	int16 x1,
	int16 y1,
	int16 x2,
	int16 y2,
	int16 x3,
	int16 y3,
	F16Dot16 *t)

{
	int32  ax;
	int32  bx;
	int32  cx;
	int32  ay;
	int32  by;
	int32  cy;
	int32  a, b, c;
	F16Dot16 tArr[2];
	int numRoots;

#if CSR_DEBUG >= 2
printf("FindCubicInflections(%d, %d, %d, %d, %d, %d, %d, %d)\n", x0, y0, x1, y1, x2, y2, x3, y3);
#endif

	ax = -x0 + (x1 - x2) * 3 + x3;
	bx = (x0 - (x1 << 1) + x2) << 1;
	cx = x1 - x0;

	ay = -y0 + (y1 - y2) * 3 + y3;
	by = (y0 - (y1 << 1) + y2) << 1;
	cy = y1 - y0;

	a = ((int32)ay * bx) - ((int32)by * ax);
	b = (((int32)ay * cx) - ((int32)cy * ax)) << 1;
	c = ((int32)by * cx) - ((int32)cy * bx);
	tArr[0] = ONE16Dot16 + ONE16Dot16; 	
	tArr[1] = ONE16Dot16 + ONE16Dot16;
	*t = ONE16Dot16 + ONE16Dot16; 		
	SolveQuadratic(a, b, c, tArr, &numRoots);
	if ( numRoots > 0 ) {
		if ( tArr[0] > 0 && tArr[0] < ONE16Dot16 ) {
			*t = tArr[0];
			
		} else if ( tArr[1] > 0 && tArr[1] < ONE16Dot16 ) {
			*t = tArr[1];
		}
	}
}



static int SplitCubic(
	int16 x0,
	int16 y0,
	int16 x1,
	int16 y1,
	int16 x2,
	int16 y2,
	int16 x3,
	int16 y3,
	F16Dot16 split_t,
	int16 xA[],
	int16 yA[],
	int16 xB[],
	int16 yB[] )
{
	uint16  c10, c11, c20, c21, c22, c30, c31, c32, c33;
	int16   xSplit, ySplit;

#define rnd16 32768L

	
	CLIENT_ASSERT( split_t > 0 && split_t < 0x10000 );
	c11 = (uint16)split_t;
	c22 = (uint16)(((int32)c11 * c11 + rnd16) >> 16);
	c33 = (uint16)(((int32)c22 * c11 + rnd16) >> 16);
	c10 = (uint16)(-c11);								
	c20 = (uint16)(((int32)c10 * c10 + rnd16) >> 16);
	c30 = (uint16)(((int32)c20 * c10 + rnd16) >> 16);
	c21 = (uint16)-(c22 + c20);         
	c32 = (uint16)((c22 - c33) * 3);
	c31 = (uint16)((c20 - c30) * 3);

	
	xSplit = (int16)(
		((int32)x0 * c30 +
		 (int32)x1 * c31 +
		 (int32)x2 * c32 +
		 (int32)x3 * c33 +
		 rnd16) >> 16);
	ySplit = (int16)(
		((int32)y0 * c30 +
		 (int32)y1 * c31 +
		 (int32)y2 * c32 +
		 (int32)y3 * c33 +
		 rnd16) >> 16);

	
	xA[0] = x0;
	yA[0] = y0;

	xA[1] = (int16)(((int32)x0 * c10 + (int32)x1 * c11 + rnd16) >> 16);
	yA[1] = (int16)(((int32)y0 * c10 + (int32)y1 * c11 + rnd16) >> 16);

	xA[2] = (int16)(((int32)x0 * c20 + (int32)x1 * c21 + (int32)x2 * c22 + rnd16) >> 16);
	yA[2] = (int16)(((int32)y0 * c20 + (int32)y1 * c21 + (int32)y2 * c22 + rnd16) >> 16);

	xA[3] = xSplit;
	yA[3] = ySplit;

	
	xB[0] = xSplit;
	yB[0] = ySplit;

	xB[1] = (int16)(((int32)x1 * c20 + (int32)x2 * c21 + (int32)x3 * c22 +  rnd16) >> 16);
	yB[1] = (int16)(((int32)y1 * c20 + (int32)y2 * c21 + (int32)y3 * c22 +  rnd16) >> 16);

	xB[2] = (int16)(((int32)x2 * c10 + (int32)x3 * c11 + rnd16) >> 16);
	yB[2] = (int16)(((int32)y2 * c10 + (int32)y3 * c11 + rnd16) >> 16);

	xB[3] = x3;
	yB[3] = y3;

	return 0; 
}


static void ComputeMidPointInfo( F26Dot6 x0, F26Dot6 y0, F26Dot6 x1, F26Dot6 y1,
								 F26Dot6 x2, F26Dot6 y2, F26Dot6 x3, F26Dot6 y3,
								 F26Dot6 *midX, F26Dot6 *midY, F26Dot6 *dx, F26Dot6 *dy )
{
	
	*midX = (F26Dot6)((x0 + 3*(x1+x2) + x3 + 4) >> 3);
	*midY = (F26Dot6)((y0 + 3*(y1+y2) + y3 + 4) >> 3);
	
	*dx   = (F26Dot6)(x3 + x2 - x1 - x0);
	*dy   = (F26Dot6)(y3 + y2 - y1 - y0);
}


static void Convert3rdDegreeBezierTo2ndDegreeBSpline(GlyphClass *glyph, F26Dot6 x0, F26Dot6 y0,
													 F26Dot6 x1, F26Dot6 y1, F26Dot6 x2,
													 F26Dot6 y2, F26Dot6 x3, F26Dot6 y3 )
{
	F26Dot6 midX, midY, dx, dy;
	F26Dot6 off1x, off1y, off2x, off2y;
	F26Dot6 xqOut, yqOut;
	uint8 onCurveOut;

	ComputeMidPointInfo( x0, y0, x1, y1, x2, y2, x3, y3, &midX, &midY, &dx, &dy );

	ComputeIntersection( x0, y0, x1, y1, midX, midY, (F26Dot6)(midX-dx), (F26Dot6)(midY-dy), &off1x, &off1y);
	ComputeIntersection( x3, y3, x2, y2, midX, midY, (F26Dot6)(midX+dx), (F26Dot6)(midY+dy), &off2x, &off2y);

	 
	xqOut			= x0;
	yqOut			= y0;
	onCurveOut		= 1;
	glyph_AddPointToXY( glyph, xqOut, yqOut, onCurveOut );

	xqOut			= off1x;
	yqOut			= off1y;
	onCurveOut		= 0;
	glyph_AddPointToXY( glyph, xqOut, yqOut, onCurveOut );

	xqOut			= midX;
	yqOut			= midY;
	onCurveOut		= 1;
	glyph_AddPointToXY( glyph, xqOut, yqOut, onCurveOut );

	xqOut			= off2x;
	yqOut			= off2y;
	onCurveOut		= 0;
	glyph_AddPointToXY( glyph, xqOut, yqOut, onCurveOut );

	
}


static void Convert3rdDegreeBezierTo1stDegreeBSpline(GlyphClass *glyph, F26Dot6 x0, F26Dot6 y0,
													 F26Dot6 x1, F26Dot6 y1, F26Dot6 x2,
													 F26Dot6 y2, F26Dot6 x3, F26Dot6 y3 )
{
	int32 dZ, error,maxError = 8;
	F26Dot6 Arr[16*9], *wp, count, midX, midY;;

	wp = &Arr[0];
	
	
	dZ		= (( 3*(x1+x2-x0-x3) + 4) >> 3);
	if ( dZ < 0 )
		dZ = -dZ;
	error 	= dZ;
	dZ		= (( 3*(y1+y2-y0-y3) + 4) >> 3);
	if ( dZ < 0 )
		dZ = -dZ;
	if ( error < dZ )
		error = dZ;

	for ( count = 0; error > maxError; count++ ) {
		error >>= 2; 
	}

	for (;;) {
		if ( count > 0 ) {
			F26Dot6 xB, yB, xC, yC;

			midX = ((x0 + 3*(x1+x2) + x3 + 4) >> 3);
			midY = ((y0 + 3*(y1+y2) + y3 + 4) >> 3);
			count--;
			xC = ((x2+x3+1)>>1);
			yC = ((y2+y3+1)>>1);
			xB = ((xC + ((x1+x2+1)>>1) + 1 ) >> 1);
			yB = ((yC + ((y1+y2+1)>>1) + 1 ) >> 1);
			

			*wp++ = midX;
			*wp++ = midY;
			*wp++ = xB;
			*wp++ = yB;
			*wp++ = xC;
			*wp++ = yC;
			*wp++ = x3;
			*wp++ = y3;
			*wp++ = count;

			
			xB = ((x0+x1+1)>>1);
			yB = ((y0+y1+1)>>1);
			xC = ((xB + ((x1+x2+1)>>1) + 1 ) >> 1);
			yC = ((yB + ((y1+y2+1)>>1) + 1 ) >> 1);

			x1 = xB;
			y1 = yB;
			x2 = xC;
			y2 = yC;
			x3 = midX;
			y3 = midY;
			continue; 
		} else {
			
			glyph_AddPointToXY( glyph, x0, y0, 1 );

		}
		if ( wp > Arr ) {
			count	= *(--wp);
			y3		= *(--wp);
			x3		= *(--wp);
			y2		= *(--wp);
			x2		= *(--wp);
			y1		= *(--wp);
			x1		= *(--wp);
			y0		= *(--wp);
			x0		= *(--wp);

			continue; 
		}
		break; 
	}

}


static void Convert2ndDegreeParabolaTo3rdDegreeBezier(GlyphClass *glyph, F26Dot6 x0, F26Dot6 y0,
													  F26Dot6 x1, F26Dot6 y1, F26Dot6 x2, F26Dot6 y2 )
{
	F26Dot6 xqOut, yqOut;
	uint8 onCurveOut;

	xqOut			= x0;
	yqOut			= y0;
	onCurveOut		= 1;
	glyph_AddPointToXY( glyph, xqOut, yqOut, onCurveOut );

	xqOut			= ((x0 + x1 + x1 + 1)/3);
	yqOut			= ((y0 + y1 + y1 + 1)/3);
	onCurveOut		= 0;
	glyph_AddPointToXY( glyph, xqOut, yqOut, onCurveOut );

	xqOut			= ((x2 + x1 + x1 + 1)/3);
	yqOut			= ((y2 + y1 + y1 + 1)/3);
	onCurveOut		= 0;
	glyph_AddPointToXY( glyph, xqOut, yqOut, onCurveOut );

	
}


static void Convert2ndDegreeParabolaTo1stDegreeBezier(GlyphClass *glyph, F26Dot6 x0, F26Dot6 y0,
													  F26Dot6 x1, F26Dot6 y1, F26Dot6 x2, F26Dot6 y2 )
{
	int32 dZ, error, maxError = 8;
	F26Dot6 Arr[16*7], *wp, midX, midY, count;

	wp = &Arr[0];
	
	dZ = ((x0 - x1 - x1 + x2 ) >> 2);
	if ( dZ < 0 )
		dZ = -dZ;
	error = dZ;
	dZ = ((y0 - y1 - y1 + y2 ) >> 2);
	if ( dZ < 0 )
		dZ = -dZ;
	if ( dZ > error )
		error = dZ;
	for ( count = 0; error > maxError; count++ ) {
		error >>= 2; 
	}

	for (;;) {
		if ( count > 0 ) {
			midX = ((x0 + x1 + x1 + x2 + 2) >> 2);
			midY = ((y0 + y1 + y1 + y2 + 2) >> 2);
			count--;
			

			*wp++ = midX;
			*wp++ = midY;
			*wp++ = ((x1+x2+1)>>1);
			*wp++ = ((y1+y2+1)>>1);
			*wp++ = x2;
			*wp++ = y2;
			*wp++ = count;
			
			x1 = ((x0+x1+1)>>1);
			y1 = ((y0+y1+1)>>1);
			x2 = midX;
			y2 = midY;
			continue; 
		} else {
			
			glyph_AddPointToXY( glyph, x0, y0, 1 );
		}
		if ( wp > Arr ) {
			count	= *(--wp);
			y2		= *(--wp);
			x2		= *(--wp);
			y1		= *(--wp);
			x1		= *(--wp);
			y0		= *(--wp);
			x0		= *(--wp);

			continue; 
		}
		break; 
	}
}


typedef void (*FF_Convert3rdDegreeFuncPtr)( GlyphClass *glyph, F26Dot6, F26Dot6, F26Dot6, F26Dot6, F26Dot6, F26Dot6, F26Dot6, F26Dot6);
typedef void (*FF_Convert2ndDegreeFuncPtr)( GlyphClass *glyph, F26Dot6, F26Dot6, F26Dot6, F26Dot6, F26Dot6, F26Dot6);


GlyphClass *FF_ConvertGlyphSplineTypeInternal( GlyphClass *glyph, int16 curveTypeOut )
{
	int startPoint, lastPoint, ctr, oldPointCount, first_ptA;
	int ptA, ptB;
	F26Dot6 Ax, Bx, Ay, By;
	register F26Dot6 *x, *y;
	uint8 *onCurve;
	int32 pointCount, totalPointCount;
	FF_Convert3rdDegreeFuncPtr map3F = NULL;
	FF_Convert2ndDegreeFuncPtr map2F = NULL;
	int16 curveTypeIn = glyph->curveType;

	CLIENT_ASSERT( curveTypeOut == 3 || curveTypeOut == 2 || curveTypeOut == 1 );
	CLIENT_ASSERT( curveTypeIn == 3 || curveTypeIn == 2 );
	if ( curveTypeIn == curveTypeOut )
		return glyph; 
	if ( curveTypeIn == 2 ) {
		map2F =  curveTypeOut == 3 ? Convert2ndDegreeParabolaTo3rdDegreeBezier : Convert2ndDegreeParabolaTo1stDegreeBezier;
	} else if ( curveTypeIn == 3 ) {
		map3F =  curveTypeOut == 2 ? Convert3rdDegreeBezierTo2ndDegreeBSpline  : Convert3rdDegreeBezierTo1stDegreeBSpline;
	}

	oldPointCount 	= glyph->pointCount;
	totalPointCount	= oldPointCount + SbPtCount;
	if ( totalPointCount <= SbPtCount )
		return glyph; 

	x = (F26Dot6 *)tsi_AllocMem( glyph->mem, sizeof(F26Dot6) * totalPointCount * 3);
	y = &x[totalPointCount];
	onCurve = (uint8 *)&y[totalPointCount];
	for ( ptA = 0; ptA < totalPointCount; ptA++ ) {
		x[ptA] = glyph->x[ptA];
		y[ptA] = glyph->y[ptA];
		onCurve[ptA] = glyph->onCurve[ptA];
	}
	glyph->pointCount = 0;

	for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
		ptA = startPoint = glyph->sp[ctr];
		lastPoint = glyph->ep[ctr];
		pointCount = lastPoint - startPoint + 1;

		
		glyph->sp[ctr] = glyph->pointCount;

		if ( curveTypeIn == 3 ) {
				while ( !onCurve[ ptA ] && ptA <= lastPoint) {
					ptA = (ptA + 1);
				}
				if ( ptA > lastPoint ) {
					
					for ( ptA = startPoint;  ptA <= lastPoint; ptA++ ) {
						glyph_AddPointToXY( glyph, x[ptA], y[ptA], onCurve[ptA] );
					}
					
					glyph->ep[ctr] = (int16)(glyph->pointCount-1);
					continue; 
				}
				CLIENT_ASSERT ( ptA <= lastPoint );
				CLIENT_ASSERT( onCurve[ ptA ] );
				Ax  = x[ ptA ];	Ay  = y[ ptA ];
		} else {
			if ( !onCurve[ ptA ]  ) {
				ptA = lastPoint;
				if ( onCurve[ptA] ) {
					Ax  = x[ ptA ];	Ay  = y[ ptA ];
				} else {
					Ax  = (F26Dot6)((x[ ptA ] + x[ startPoint ] + 1) >> 1);
					Ay  = (F26Dot6)((y[ ptA ] + y[ startPoint ] + 1) >> 1);
				}
			} else {
				Ax  = x[ ptA ];	Ay  = y[ ptA ];
			}
		}

		first_ptA = ptA;
		while ( pointCount > 0) {
			ptB = (ptA + 1);
			if ( ptB > lastPoint ) ptB = startPoint;
			Bx  = x[ ptB ];	By  = y[ ptB ];
			if ( onCurve[ ptB ] ) {
				
				
				glyph_AddPointToXY( glyph, Ax, Ay, 1 );
				ptA = ptB; Ax = Bx; Ay = By;
				pointCount--;
			} else {
				F26Dot6 Cx, Dx, Cy, Dy;
				int ptC, ptD;
				
				ptC = (ptB + 1);
				if ( ptC > lastPoint ) ptC = startPoint;
				if ( curveTypeIn == 2 ) {
					if ( onCurve[ ptC ] ) {
						Cx  = x[ ptC ];	Cy  = y[ ptC ];
						
						ptA = ptC; pointCount -= 2;
					} else {
						Cx  = (F26Dot6)((Bx + x[ ptC ] + 1) >> 1);
						Cy  = (F26Dot6)((By + y[ ptC ] + 1) >> 1);
						
						ptA = ptB; pointCount--;
					}
					
					map2F( glyph, Ax, Ay, Bx, By, Cx, Cy );
					Ax = Cx; Ay = Cy;
				} else {
					CLIENT_ASSERT( curveTypeIn == 3 );
					ptD = (ptC + 1);
					if ( ptD > lastPoint ) ptD = startPoint;

					CLIENT_ASSERT( !onCurve[ ptC ] );
					CLIENT_ASSERT( onCurve[ ptD ] );
					Cx  = x[ ptC ];	Cy  = y[ ptC ];
					Dx  = x[ ptD ];	Dy  = y[ ptD ];
					
					{
						int dxAB, dxBC, dxCD;
						int dyAB, dyBC, dyCD;
						int32 area1, area2;
						F16Dot16 tInflection;
						int16 Axs, Ays, Bxs, Bys, Cxs, Cys, Dxs, Dys, sc = 0;
						F26Dot6 tmp, max;

						dxAB = Bx - Ax; dyAB = By - Ay;
						dxBC = Cx - Bx; dyBC = Cy - By;
						dxCD = Dx - Cx; dyCD = Dy - Cy;

						area1 = dxAB * dyBC - dyAB * dxBC;
						area2 = dxBC * dyCD - dyBC * dxCD;

						tInflection = 0; 
						Axs = Ays = Bxs = Bys = Cxs = Cys = Dxs = Dys = 0;
						if ( (area1 > 0 && area2 < 0) || (area1 < 0 && area2 > 0) ) {
							
							tmp = Ax; if ( tmp < 0 ) tmp = -tmp; max = tmp;
							tmp = Ay; if ( tmp < 0 ) tmp = -tmp; if ( tmp > max ) max = tmp;
							tmp = Bx; if ( tmp < 0 ) tmp = -tmp; if ( tmp > max ) max = tmp;
							tmp = By; if ( tmp < 0 ) tmp = -tmp; if ( tmp > max ) max = tmp;
							tmp = Cx; if ( tmp < 0 ) tmp = -tmp; if ( tmp > max ) max = tmp;
							tmp = Cy; if ( tmp < 0 ) tmp = -tmp; if ( tmp > max ) max = tmp;
							tmp = Dx; if ( tmp < 0 ) tmp = -tmp; if ( tmp > max ) max = tmp;
							tmp = Dy; if ( tmp < 0 ) tmp = -tmp; if ( tmp > max ) max = tmp;

							if ( max > 32768 ) {
								int16 addMe;

								do {
									sc++;
									max >>= 1;
								} while ( max > 32768 );
								addMe = (int16)(1 << (sc-1));
								Axs = (int16)((Ax + addMe) >> sc);
								Ays = (int16)((Ay + addMe) >> sc);
								Bxs = (int16)((Bx + addMe) >> sc);
								Bys = (int16)((By + addMe) >> sc);
								Cxs = (int16)((Cx + addMe) >> sc);
								Cys = (int16)((Cy + addMe) >> sc);
								Dxs = (int16)((Dx + addMe) >> sc);
								Dys = (int16)((Dy + addMe) >> sc);
							} else {
								Axs = (int16)Ax;
								Ays = (int16)Ay;
								Bxs = (int16)Bx;
								Bys = (int16)By;
								Cxs = (int16)Cx;
								Cys = (int16)Cy;
								Dxs = (int16)Dx;
								Dys = (int16)Dy;
							}

							FindCubicInflections(Axs, Ays, Bxs, Bys, Cxs, Cys, Dxs, Dys, &tInflection );
						}
						if ( tInflection > 0 && tInflection < ONE16Dot16 ) {
							int16 xA[4], yA[4], xB[4], yB[4];

							SplitCubic( Axs, Ays, Bxs, Bys, Cxs, Cys, Dxs, Dys, tInflection, xA, yA, xB, yB );
							map3F( glyph, 	(F26Dot6)xA[0] << sc, (F26Dot6)yA[0] << sc, (F26Dot6)xA[1] << sc, (F26Dot6)yA[1] << sc,
											(F26Dot6)xA[2] << sc, (F26Dot6)yA[2] << sc, (F26Dot6)xA[3] << sc, (F26Dot6)yA[3] << sc );
							map3F( glyph,	(F26Dot6)xB[0] << sc, (F26Dot6)yB[0] << sc, (F26Dot6)xB[1] << sc, (F26Dot6)yB[1] << sc,
											(F26Dot6)xB[2] << sc, (F26Dot6)yB[2] << sc, (F26Dot6)xB[3] << sc, (F26Dot6)yB[3] << sc );
						} else {
							map3F( glyph, Ax, Ay, Bx, By, Cx, Cy, Dx, Dy );
						}
					}
					ptA = ptD; Ax = Dx; Ay = Dy;
					pointCount -= 3;
				}	
			}
		}
		
		glyph->ep[ctr] = (int16)(glyph->pointCount-1);
	}
	ptA = glyph->pointCount;
	for ( ptB = totalPointCount -  SbPtCount; ptB < totalPointCount; ptB++ ) {
		glyph->x[ptA] = x[ptB];
		glyph->y[ptA] = y[ptB];
		glyph->onCurve[ptA] = onCurve[ptB];
		ptA++;
	}

	glyph->curveType = curveTypeOut;
	tsi_DeAllocMem( glyph->mem, x );

	return glyph; 
}

#endif 

#endif 




