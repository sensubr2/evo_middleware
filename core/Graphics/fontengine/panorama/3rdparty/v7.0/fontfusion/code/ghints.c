/*
	$Header: /home/archive/FontFusion/FontFusion/core/ghints.c,v 1.9 2012/01/19 21:11:59 sflynn Exp $

 * ghints.c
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

#ifdef ENABLE_AUTO_GRIDDING_CORE

#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_UTIL_HEADER
#include FF_T2KSTRM_HEADER
#include FF_TRUETYPE_HEADER
#include FF_AUTOGRID_HEADER
#include FF_GHINTS_HEADER
#include FF_AGRIDINT_HEADER

static int GetYMax( GlyphClass *glyph )
{
	int ctr, point, startPoint, endPoint;
	int16 *ooy = glyph->ooy, ymax = -32768;

	for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
		startPoint = glyph->sp[ctr];
		endPoint   = glyph->ep[ctr];
		if ( startPoint < endPoint ) {
			for ( point = startPoint; point <= endPoint; point++ ) {
				if ( ooy[point] > ymax ) {
					ymax = ooy[point];
				}
			}
		}
	}
	return ymax; 
}


static int GetYMin( GlyphClass *glyph )
{
	int ctr, point, startPoint, endPoint;
	int16 *ooy = glyph->ooy, ymin = 32767;

	for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
		startPoint = glyph->sp[ctr];
		endPoint   = glyph->ep[ctr];
		if ( startPoint < endPoint ) {
			for ( point = startPoint; point <= endPoint; point++ ) {
				if ( ooy[point] < ymin ) {
					ymin = ooy[point];
				}
			}
		}
	}
	return ymin; 
}

#define CURRENT_GHINT_VERSION 0

void t2k_ReadGHints( ag_GlobalDataType *gHints, InputStream *in)
{
	int version, i;

	version = ReadInt16( in );
	CLIENT_ASSERT( version == 0 );
	for ( i = 0; i < ag_MAX_HEIGHTS_IN; i++ ) {
		gHints->heights[i].flat		= ReadInt16( in );
		gHints->heights[i].overLap	= ReadInt16( in );
		gHints->heights[i].round	= (int16)(gHints->heights[i].flat + gHints->heights[i].overLap);
	}
	for ( i = 0; i < ag_MAXWEIGHTS; i++ ) {
		gHints->xWeight[i] = ReadInt16( in );
		gHints->yWeight[i] = ReadInt16( in );
	}
}


#ifdef ENABLE_WRITE
void t2k_WriteGHints( ag_GlobalDataType *gHints, OutputStream *out)
{
	int i;

	WriteInt16( out, CURRENT_GHINT_VERSION );
	for ( i = 0; i < ag_MAX_HEIGHTS_IN; i++ ) {
		WriteInt16( out, gHints->heights[i].flat );
		WriteInt16( out, gHints->heights[i].overLap );
	}
	for ( i = 0; i < ag_MAXWEIGHTS; i++ ) {
		WriteInt16( out, gHints->xWeight[i] );
		WriteInt16( out, gHints->yWeight[i] );
	}
}
#endif 


static int16 MedianHeight( sfntClass *font, register const uint8 *s, register int16 MaxOrMin )
{
	int16 n, k, arr[32];
	uint16 charCode;
	GlyphClass *glyph;
	uint16 aw, ah;

	for ( k = n = 0; n < 32 && s[n] != 0 ; n++ ) {
		charCode = s[n];

		glyph = GetGlyphByCharCode( font, charCode, false, &aw, &ah );
		if ( glyph->contourCount < 0 ) {
			uint16 gIndex;
			gIndex = (uint16)glyph->componentData[1];
			Delete_GlyphClass( glyph );
			glyph = GetGlyphByIndex( font, gIndex, false, &aw, &ah );
		}
		if ( glyph->contourCount != 0 && glyph->pointCount > 0 ) { 
			arr[k++] = (int16)(MaxOrMin ? GetYMax( glyph ) : GetYMin( glyph ));
		}
		Delete_GlyphClass( glyph );
	}
	if ( k == 0 ) {
		return 0; 
	} else {
		util_SortShortArray( arr, k );
		return arr[k >> 1];  
	}
}

#ifdef ENABLE_AUTO_HINTING
static void ManuallyEditHints( ag_GlobalDataType *gHints )
{
	int8 buffer[256];
	int value, i;

	printf("**************\n");
	printf("Please edit the weights!\n");
	printf("To enter a new value just input the number followed by <CR>.\n");
	printf("To keep the default value just type Q followed by <CR>.\n");

	for ( i = 0; i < 2; i++ )
	{
		if ( i & 1 )
		{
			printf("gHints->yWeight[0] = %d , new value = ? :",  (int)gHints->yWeight[0] );
		} else {
			printf("gHints->xWeight[0] = %d , new value = ? :",  (int)gHints->xWeight[0] );
		}

		buffer[0] = 0;
		scanf("%s", buffer );
		CLIENT_ASSERT( CLIENT_STRLEN(buffer) < 100 );
		if ( CLIENT_STRLEN( buffer ) > 0 && buffer[0] >= '0' && buffer[0] <= '9' )
		{
			sscanf( buffer, "%d", &value );
			if ( i & 1 )
			{
				gHints->yWeight[0] = (int16)value;
			} else
			{
				gHints->xWeight[0] = (int16)value;
			}
		}
	}

	printf("Using,\n");
	printf("gHints->xWeight[0] = %d\n",  (int)gHints->xWeight[0] );
	printf("gHints->yWeight[0] = %d\n",  (int)gHints->yWeight[0] );
	printf("**************\n");

}
#endif 

void t2k_ComputeGlobalHints( sfntClass *font, ag_HintHandleType hintHandle, ag_GlobalDataType *gHints, int kanji  )
{
	int i, j;

	int16 arr[7], median, average, tmp, diffA, diffB;

	{
		gHints->heights[ag_ASCENDER_HEIGHT].flat  	= MedianHeight( font, (const uint8*)"bdhkl", 1 );
		gHints->heights[ag_ASCENDER_HEIGHT].round 	= MedianHeight( font, (const uint8*)"f", 1 );

		gHints->heights[ag_CAP_HEIGHT].flat  		= MedianHeight( font, (const uint8*)"EFHIL", 1 );
		gHints->heights[ag_CAP_HEIGHT].round 		= MedianHeight( font, (const uint8*)"CGOQ", 1 );

		gHints->heights[ag_FIGURE_HEIGHT].flat  	= MedianHeight( font, (const uint8*)"7", 1 );
		gHints->heights[ag_FIGURE_HEIGHT].round 	= MedianHeight( font, (const uint8*)"089", 1 );

		gHints->heights[ag_X_HEIGHT].flat  			= MedianHeight( font, (const uint8*)"z", 1 );
		gHints->heights[ag_X_HEIGHT].round 			= MedianHeight( font, (const uint8*)"eco", 1 );

		gHints->heights[ag_UC_BASE_HEIGHT].flat  	= MedianHeight( font, (const uint8*)"AFHILTZ", 0 );
		gHints->heights[ag_UC_BASE_HEIGHT].round 	= MedianHeight( font, (const uint8*)"CJOSU", 0 );

		gHints->heights[ag_LC_BASE_HEIGHT].flat  	= MedianHeight( font, (const uint8*)"r", 0 );
		gHints->heights[ag_LC_BASE_HEIGHT].round 	= MedianHeight( font, (const uint8*)"ceos", 0 );

		gHints->heights[ag_FIGURE_BASE_HEIGHT].flat  = MedianHeight( font, (const uint8*)"1247", 0 );
		gHints->heights[ag_FIGURE_BASE_HEIGHT].round = MedianHeight( font, (const uint8*)"035689", 0 );

		gHints->heights[ag_DESCENDER_HEIGHT].flat	= MedianHeight( font, (const uint8*)"pq", 0 );
		gHints->heights[ag_DESCENDER_HEIGHT].round 	= MedianHeight( font, (const uint8*)"g", 0 );

		gHints->heights[ag_PARENTHESES_TOP].flat  	= MedianHeight( font, (const uint8*)"[]", 1 );
		gHints->heights[ag_PARENTHESES_TOP].round 	= MedianHeight( font, (const uint8*)"{}()", 1 );

		gHints->heights[ag_PARENTHESES_BOTTOM].flat  = MedianHeight( font, (const uint8*)"[]", 0 );
		gHints->heights[ag_PARENTHESES_BOTTOM].round = MedianHeight( font, (const uint8*)"{}()", 0 );

		for ( i = 0; i < ag_MAX_HEIGHTS_IN; i++ )
		{
			gHints->heights[i].overLap = (int16)(gHints->heights[i].round - gHints->heights[i].flat);
		}

		
		if ( gHints->heights[ ag_ASCENDER_HEIGHT ].overLap < 0 )	gHints->heights[ ag_ASCENDER_HEIGHT ].overLap = 0;
		if ( gHints->heights[ ag_CAP_HEIGHT ].overLap < 0 )			gHints->heights[ ag_CAP_HEIGHT ].overLap = 0;
		if ( gHints->heights[ ag_FIGURE_HEIGHT ].overLap < 0 )		gHints->heights[ ag_FIGURE_HEIGHT ].overLap = 0;
		if ( gHints->heights[ ag_X_HEIGHT ].overLap < 0 )			gHints->heights[ ag_X_HEIGHT ].overLap = 0;
		if ( gHints->heights[ ag_PARENTHESES_TOP ].overLap < 0 )	gHints->heights[ ag_PARENTHESES_TOP ].overLap = 0;
		
		if ( gHints->heights[ ag_UC_BASE_HEIGHT ].overLap > 0 )		gHints->heights[ ag_UC_BASE_HEIGHT ].overLap = 0;
		if ( gHints->heights[ ag_LC_BASE_HEIGHT ].overLap > 0 )		gHints->heights[ ag_LC_BASE_HEIGHT ].overLap = 0;
		if ( gHints->heights[ ag_FIGURE_BASE_HEIGHT ].overLap > 0 )	gHints->heights[ ag_FIGURE_BASE_HEIGHT ].overLap = 0;
		if ( gHints->heights[ ag_DESCENDER_HEIGHT ].overLap > 0 )	gHints->heights[ ag_DESCENDER_HEIGHT ].overLap = 0;
		if ( gHints->heights[ ag_PARENTHESES_BOTTOM ].overLap > 0 )	gHints->heights[ ag_PARENTHESES_BOTTOM ].overLap = 0;

		
		arr[0] = gHints->heights[ ag_CAP_HEIGHT ].overLap;
		arr[1] = gHints->heights[ ag_X_HEIGHT ].overLap;
		arr[2] = gHints->heights[ ag_FIGURE_HEIGHT ].overLap;
		arr[3] = (int16)-gHints->heights[ ag_UC_BASE_HEIGHT ].overLap;
		arr[4] = (int16)-gHints->heights[ ag_LC_BASE_HEIGHT ].overLap;
		arr[5] = (int16)-gHints->heights[ ag_FIGURE_BASE_HEIGHT ].overLap;
		arr[6] = (int16)-gHints->heights[ ag_DESCENDER_HEIGHT ].overLap;
		util_SortShortArray( arr, 7 );
		median = arr[3];

		for ( j = 0; j < 4; j++ )
		{
			int16 top, bottom;

			if ( j == 0 ) {
				top = ag_CAP_HEIGHT; 	bottom = ag_UC_BASE_HEIGHT;
			} else if ( j == 1 ) {
				top = ag_X_HEIGHT; 		bottom = ag_LC_BASE_HEIGHT;
			} else if ( j == 2 ) {
				top = ag_FIGURE_HEIGHT;	bottom = ag_FIGURE_BASE_HEIGHT;
			} else {
				top = ag_PARENTHESES_TOP;	bottom = ag_PARENTHESES_BOTTOM;
			}
			average = (int16)((gHints->heights[ top ].overLap + -gHints->heights[ bottom ].overLap + 1 ) >> 1);
			for ( i = 0; i < 2; i++ )
			{
				tmp = (int16)(i == 0 ? median : average);

				diffA = (int16)(tmp - gHints->heights[ top ].overLap);

				if ( diffA < 0 )
					diffA = (int16)-diffA;

				diffB = (int16)(tmp - -gHints->heights[ bottom ].overLap);

				if ( diffB < 0 )
					diffB = (int16)-diffB;

				if ( diffA < 3 && diffB < 3 ) {
					gHints->heights[ top ].overLap = tmp;
					gHints->heights[ bottom ].overLap = (int16)-tmp;
					break; 
				}
			}
		}
		diffB = (int16)(median - gHints->heights[ ag_ASCENDER_HEIGHT ].overLap);
		if ( diffB < 0 )
			diffB = (int16)-diffB;
		if ( diffB < 3 ) {
			gHints->heights[ ag_ASCENDER_HEIGHT ].overLap = median;
		}
		diffB = (int16)(median - -gHints->heights[ ag_DESCENDER_HEIGHT ].overLap);
		if ( diffB < 0 )
			diffB = (int16)-diffB;
		if ( diffB < 3 ) {
			gHints->heights[ ag_DESCENDER_HEIGHT ].overLap = (int16)-median;
		}
	}

	for ( i = 0; i < ag_MAX_HEIGHTS_IN; i++ )
	{
		gHints->heights[i].round = (int16)(gHints->heights[i].flat + gHints->heights[i].overLap);
	}

	for ( i = 0; i < ag_MAXWEIGHTS; i++ )
	{
		gHints->xWeight[i] = 0;
		gHints->yWeight[i] = 0;
	}

#ifdef ENABLE_ALL_AUTO_HANDG_CODE
	{
	ag_DataType* tempHints;

		int err, fail, k;
		GlyphClass *glyph;
		ag_ElementType elem;
		int16 *xDist, *yDist;
		int32 xDistCount, yDistCount;
		int16 curveType = 2;
		int16 isFigure = false;
		uint16 aw, ah;

		
		tempHints = (ag_DataType*)hintHandle;
		CLIENT_MEMCPY( (char *)&tempHints->gData, (char *)gHints, sizeof(ag_GlobalDataType) );

		fail = true;
		if ( !kanji )
		{
			glyph = GetGlyphByCharCode( font, (uint16)'o', false, &aw, &ah  );
			if ( glyph->contourCount > 0 )
			{
				elem.contourCount	= glyph->contourCount;
				elem.pointCount		= glyph->pointCount;
				elem.sp				= glyph->sp;
				elem.ep				= glyph->ep;
				elem.oox			= glyph->oox;
				elem.ooy			= glyph->ooy;
				elem.onCurve 		= glyph->onCurve;
				elem.x = NULL;
				elem.y = NULL;

				err = ag_AutoFindStems( hintHandle, &elem, isFigure, curveType, &xDist, &xDistCount, &yDist, &yDistCount );
				CLIENT_ASSERT( err == 0 );
				CLIENT_ASSERT( xDist != NULL && yDist != NULL );
				util_SortShortArray( xDist, xDistCount );
				util_SortShortArray( yDist, yDistCount );
				gHints->xWeight[0] = xDist[ xDistCount>>1 ];
				gHints->yWeight[0] = yDist[ yDistCount>>1 ];

				tempHints->gData.xWeight[0] = gHints->xWeight[0];
				tempHints->gData.yWeight[0] = gHints->yWeight[0];

				tsi_DeAllocMem( font->mem, xDist ); xDist = NULL;
				tsi_DeAllocMem( font->mem, yDist ); yDist = NULL;
				fail = false;
			}
			Delete_GlyphClass( glyph );
		}
		if ( kanji || fail )
		{
			int16 x[32], y[32], delta;
			k = GetNumGlyphs_sfntClass( font );
			j = 0;
			delta = (int16)(k/32);
			if ( delta < 1 )
				delta = 1;
			for ( i = k/64; i < k && j < 32; i += delta )
			{
				int attempt = 0;
				do {
					glyph = GetGlyphByIndex( font, (uint32)(i+attempt), false, &aw, &ah );
					if ( glyph->contourCount > 0 )
					{
						elem.contourCount	= glyph->contourCount;
						elem.pointCount		= glyph->pointCount;
						elem.sp				= glyph->sp;
						elem.ep				= glyph->ep;
						elem.oox			= glyph->oox;
						elem.ooy			= glyph->ooy;
						elem.onCurve 		= glyph->onCurve;
						elem.x = NULL;
						elem.y = NULL;

						err = ag_AutoFindStems( hintHandle, &elem, isFigure, curveType, &xDist, &xDistCount, &yDist, &yDistCount );
						CLIENT_ASSERT( err == 0 );
						CLIENT_ASSERT( xDist != NULL && yDist != NULL );
						util_SortShortArray( xDist, xDistCount );
						util_SortShortArray( yDist, yDistCount );
						x[j] = xDist[ xDistCount>>1 ];
						y[j] = yDist[ yDistCount>>1 ];
						CLIENT_ASSERT( j < 32 );
						j++;
						tsi_DeAllocMem( font->mem, xDist ); xDist = NULL;
						tsi_DeAllocMem( font->mem, yDist ); yDist = NULL;
						attempt = 999; 
					}
					Delete_GlyphClass( glyph );
				} while ( attempt++ < 4 );
			}
			util_SortShortArray( x, j );
			util_SortShortArray( y, j );
			j >>= 1;
			gHints->xWeight[0] = x[ j ];
			gHints->yWeight[0] = y[ j ];

			tempHints->gData.xWeight[0] = x[j];
			tempHints->gData.yWeight[0] = y[j];

			{
				int16 min, max;
				if ( x[ j ] < y[j] ) {
					min = x[j]; max = y[j];
				} else {
					min = y[j]; max = x[j];
				}
				if ( (max - min) <= 1 ) {
					gHints->xWeight[0] = min;
					gHints->yWeight[0] = min;
					tempHints->gData.xWeight[0] = min;
					tempHints->gData.yWeight[0] = min;
				}
			}
		}
	}


#ifdef HARDWIRE_WEIGHTS


gHints->xWeight[0] = 110;
gHints->yWeight[0] = 55;
#endif

#ifdef ENABLE_AUTO_HINTING
	ManuallyEditHints( gHints);
#endif

#else 
	UNUSED( hintHandle );
	UNUSED( kanji );
#endif 

#ifdef ENABLE_WOFF
	
	if(font->wOFF == NULL)
#endif 
	{
		Purge_cmapMemory( font ); 
	}
}


#endif 




