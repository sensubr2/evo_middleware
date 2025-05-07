/* PANORAMAFONT_USED */
/*
 * T2KSBIT.c
 * Font Fusion Copyright (c) 1989-1999 all rights reserved by Bitstream Inc.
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

#ifdef ENABLE_LP64_SUPPORT
#include<stdint.h>
#endif
#include "syshead.h"

/* KBR - panorama engine configuration */
#include "pano_cfg.h"

#include "config.h"
#include "dtypes.h"
#include "tsimem.h"
#include "t2kstrm.h"
#include "glyph.h"
#include "truetype.h"
#include "util.h"
#include "t2ksbit.h"
#ifdef ENABLE_EXTENDED_LCD_OPTION
#include "t2k.h"
#endif

#ifdef ENABLE_SBIT
#ifdef ENABLE_CACHING_EBLC
#define ALIGN(x) ((x+3) & ~0x3)

static void ReadBigMetrics( bigGlyphMetrics *m, InputStream *in );

static uint32 New_bitmapSizeTable( tsiMemObject *mem, InputStream *in, uint32 blocOffset, bitmapSizeTable *t, indexSubTableArray *subIndexTablePtr, uint8 *memPtr, uint32 *sizeUsed )
#else
static uint32 New_bitmapSizeTable( tsiMemObject *mem, InputStream *in, uint32 blocOffset, bitmapSizeTable *t, indexSubTableArray *subIndexTablePtr )
#endif
{
register int i;
uint32 savepos;

#ifdef ENABLE_CACHING_EBLC
uint32 additionalOffsetToIndexSubTable;
uint32 dataOffset;
uint32 currentPos = 0;
uint32 sizeOfsubIndexTables = 0;
#endif

	t->mem				            = mem;

	t->indexSubTableArrayOffset		= (uint32)ReadInt32(in);
	t->indexTableSize				= (uint32)ReadInt32(in);
	t->numberOfIndexSubTables		= (uint32)ReadInt32(in);
	t->colorRef						= (uint32)ReadInt32(in);

	for ( i = 0; i < NUM_SBIT_METRICS_BYTES; i++ ) {
		t->hori[i] = ReadUnsignedByteMacro( in );
	}
	for ( i = 0; i < NUM_SBIT_METRICS_BYTES; i++ ) {
		t->vert[i] = ReadUnsignedByteMacro( in );
	}
	t->startGlyphIndex				= (uint16)ReadInt16( in );
	t->endGlyphIndex				= (uint16)ReadInt16( in );

	t->ppemX						= ReadUnsignedByteMacro( in );
	t->ppemY						= ReadUnsignedByteMacro( in );
	t->bitDepth						= ReadUnsignedByteMacro( in );
	t->flags						= ReadUnsignedByteMacro( in );

	t->table = subIndexTablePtr;

	savepos = Tell_InputStream( in );
	Seek_InputStream( in, blocOffset + t->indexSubTableArrayOffset );
	for ( i = 0; i < (int)t->numberOfIndexSubTables; i++ ) {
		t->table[i].firstGlyphIndex		= (uint16)ReadInt16( in );
		t->table[i].lastGlyphIndex		= (uint16)ReadInt16( in );

#ifdef ENABLE_CACHING_EBLC
		additionalOffsetToIndexSubTable	= (uint32)ReadInt32(in);


		currentPos = Tell_InputStream(in);

		Seek_InputStream( in, blocOffset + t->indexSubTableArrayOffset + additionalOffsetToIndexSubTable );

		t->table[i].indexSubTable = (indexSubHeader*)((uint8*)memPtr + sizeOfsubIndexTables);


		t->table[i].indexSubTable->indexFormat		= (uint16)ReadInt16( in );
		t->table[i].indexSubTable->imageFormat		= (uint16)ReadInt16( in );
		t->table[i].indexSubTable->imageDataOffset	= (uint32)ReadInt32( in );

		switch ( t->table[i].indexSubTable->indexFormat )
		{
		case 1:
			{
				int register j, x;

				indexSubTable1 *tempPtr = (indexSubTable1*)t->table[i].indexSubTable;
				tempPtr->offsetArray = (uint32*)((uint8*)tempPtr + ALIGN(sizeof(indexSubTable1)));

				dataOffset = Tell_InputStream( in );


				for( j = t->table[i].firstGlyphIndex ; j <= t->table[i].lastGlyphIndex; j++)
				{
					x = j - t->table[i].firstGlyphIndex;


					Seek_InputStream( in, dataOffset + (x) * sizeof(uint32) );
					tempPtr->offsetArray[x] = t->table[i].indexSubTable->imageDataOffset + ReadInt32( in );
				}

				sizeOfsubIndexTables +=  ALIGN(sizeof(indexSubTable1)) + (sizeof(uint32)*(t->table[i].lastGlyphIndex - t->table[i].firstGlyphIndex + 1));
				break;
			}
		case 2:
			{
				indexSubTable2 *tempPtr = (indexSubTable2*)t->table[i].indexSubTable;

				tempPtr->imageSize = ReadInt32( in );
				ReadBigMetrics( &(tempPtr->bigMetrics), in );

				sizeOfsubIndexTables += ALIGN(sizeof(indexSubTable2));
				break;
			}
		case 3:
			{
				int register j, x;
				indexSubTable3 *tempPtr = (indexSubTable3*)t->table[i].indexSubTable;
				tempPtr->offsetArray = (uint32*)((uint8*)tempPtr + ALIGN(sizeof(indexSubTable3)));

				dataOffset = Tell_InputStream( in );


				for( j = t->table[i].firstGlyphIndex ; j <= t->table[i].lastGlyphIndex; j++)
				{
					x = j - t->table[i].firstGlyphIndex;



					Seek_InputStream( in, dataOffset + (x) * sizeof(uint16) );
					tempPtr->offsetArray[x] = t->table[i].indexSubTable->imageDataOffset + (uint16)ReadInt16( in );
				}

				sizeOfsubIndexTables += ALIGN(sizeof(indexSubTable3)) + (sizeof(uint32)*(t->table[i].lastGlyphIndex - t->table[i].firstGlyphIndex + 1));
				break;
			}
		case 4:
			{
				uint32 register index;
				indexSubTable4 *tempPtr = (indexSubTable4*)t->table[i].indexSubTable;
				tempPtr->glyphArray = (codeOffsetPair*)((uint8*)tempPtr + ALIGN(sizeof(indexSubTable4)));

				tempPtr->numGlyphs = (uint32)ReadInt32( in );

				for ( index = 0; index < tempPtr->numGlyphs; index++ ) {
					tempPtr->glyphArray[index].glyphCode = (uint16)ReadInt16( in );
					tempPtr->glyphArray[index].offset = (uint16)ReadInt16( in );
				}

				sizeOfsubIndexTables += ALIGN(sizeof(indexSubTable4)) + ALIGN(ReadInt32(in)*sizeof(codeOffsetPair));
				break;
			}
		case 5:
			{
				uint32 register index;
				indexSubTable5 *tempPtr = (indexSubTable5*)t->table[i].indexSubTable;
				tempPtr->glyphArray = (uint16*)((uint8*)tempPtr + ALIGN(sizeof(indexSubTable5)) );

				tempPtr->imageSize = (uint32)ReadInt32( in ); ;
				ReadBigMetrics( &(tempPtr->bigMetrics), in);
				tempPtr->numGlyphs = (uint32)ReadInt32( in );


				for ( index = 0; index < tempPtr->numGlyphs; index++ ) {

					tempPtr->glyphArray[index] = (uint16)ReadInt16( in );
				}

				sizeOfsubIndexTables += ALIGN(sizeof(indexSubTable5)) + ALIGN(tempPtr->numGlyphs*sizeof(uint16));
				break;
			}
		}

		*sizeUsed = sizeOfsubIndexTables;
		Seek_InputStream(in, currentPos);
#else
		t->table[i].additionalOffsetToIndexSubTable	= (uint32)ReadInt32(in);
#endif
	}
	Seek_InputStream( in, savepos );
	return t->numberOfIndexSubTables;
}

#ifdef ENABLE_CACHING_EBLC
static uint32 memForSubIndexTable( InputStream *in, uint32 blocOffset)
{
	register int i;
	uint32 savepos, additionalOffsetToIndexSubTable, indexSubTableArrayOffset,
		numberOfIndexSubTables, currentPos, totalMem = 0;

	uint16 indexFormat, firstGlyphIndex, lastGlyphIndex;

	savepos = Tell_InputStream( in );

	indexSubTableArrayOffset			= ReadInt32(in);
	ReadInt32(in);
	numberOfIndexSubTables				= ReadInt32(in);
	ReadInt32(in);

	savepos = savepos + (24 + (NUM_SBIT_METRICS_BYTES << 1));

	Seek_InputStream( in, blocOffset + indexSubTableArrayOffset );

	for ( i = 0; i < (int)numberOfIndexSubTables; i++ ) {
		firstGlyphIndex = (uint16)ReadInt16( in );
		lastGlyphIndex		= (uint16)ReadInt16( in );

		additionalOffsetToIndexSubTable	= (uint32)ReadInt32(in);

		currentPos = blocOffset + indexSubTableArrayOffset + 8;


		Seek_InputStream( in, blocOffset + indexSubTableArrayOffset + additionalOffsetToIndexSubTable );


		indexFormat = (uint16)ReadInt16( in );

		switch(indexFormat)
		{
		case 1:
			totalMem +=  ALIGN(sizeof(indexSubTable1)) + (sizeof(uint32)*(lastGlyphIndex - firstGlyphIndex + 1));
			break;
		case 2:
			totalMem += ALIGN((sizeof(indexSubTable2)));
			break;
		case 3:
			totalMem += ALIGN(sizeof(indexSubTable3)) + (sizeof(uint32)*(lastGlyphIndex - firstGlyphIndex + 1));
			break;
		case 4:
			totalMem +=  ALIGN(sizeof(indexSubTable4)) + ALIGN(ReadInt32(in)*sizeof(codeOffsetPair));
			break;
		case 5:
			totalMem +=  ALIGN(sizeof(indexSubTable5)) + ALIGN(ReadInt32(in)*sizeof(uint16));
			break;
		}

		Seek_InputStream(in, currentPos);
	}

	Seek_InputStream( in, savepos );

	return totalMem;
}

#endif


blocClass *New_blocClass( tsiMemObject *mem, int fontIsSbitOnly, InputStream *in )
{
F16Dot16 version;
uint32	startOffset, currentPos;
register int i;
blocClass *t = NULL;
uint32 register j = 0, numSubIndexTable = 0;
indexSubTableArray *tmpPtr;
uint32 nTables;
#ifdef ENABLE_CACHING_EBLC
uint32 totalMem = 0;
uint32 posBeforeBst = 0;
uint32 sizeUsed;
#endif

	startOffset			= Tell_InputStream( in );
	version				= ReadInt32(in);


	if ( version >= 0x00020000 && version < 0x00030000 ) {


		nTables				= (uint32)ReadInt32(in);


		currentPos = startOffset + 8;
		Seek_InputStream( in, startOffset + 16);

		for ( i = 0; i < (int)nTables; i++ ) {
			numSubIndexTable += (uint32)ReadInt32(in);
			Seek_InputStream( in, (currentPos + 12) + 12 + (NUM_SBIT_METRICS_BYTES <<1) + 8 );
			currentPos = (currentPos + 12) + 12 + (NUM_SBIT_METRICS_BYTES <<1);
		}

		Seek_InputStream( in, startOffset + 8);


		t						= (blocClass*) tsi_AllocMem( mem, ( sizeof( blocClass ) + (nTables * sizeof( bitmapSizeTable )) + (numSubIndexTable * sizeof(indexSubTableArray) ) ) );
		t->mem					= mem;
		t->startOffset			= startOffset;
		t->fontIsSbitOnly		= fontIsSbitOnly;
		t->requestedBitDepth	= 0;


		t->version			= version;
		t->nTables			= nTables;

		t->table	=  (bitmapSizeTable *)((uint8*)t + sizeof( blocClass ));
		tmpPtr		=  (indexSubTableArray*)(t->table + nTables);

#ifdef ENABLE_CACHING_EBLC
		posBeforeBst = Tell_InputStream(in);
		for( i = 0; i < (int)t->nTables; i++ ) {
			totalMem += memForSubIndexTable( in, startOffset );
		}
		Seek_InputStream(in, posBeforeBst);
		posBeforeBst = 0;

		t->cacheTables = tsi_AllocMem(mem, totalMem);
#endif


		for ( i = 0; i < (int)t->nTables; i++ ) {
#ifdef ENABLE_CACHING_EBLC
			j += New_bitmapSizeTable( mem, in, startOffset, t->table + i, tmpPtr + j, t->cacheTables + posBeforeBst, &sizeUsed  );
			posBeforeBst += sizeUsed;
#else
			j += New_bitmapSizeTable( mem, in, startOffset, t->table + i, tmpPtr + j );
#endif
		}


		t->gInfo.offset			= 0;
		t->gInfo.imageFormat		= 0;
		t->gInfo.glyphIndex			= 0;
		t->gInfo.ppemX				= 0;
		t->gInfo.ppemY				= 0;
		t->gInfo.substitutePpemX	= 0;
		t->gInfo.substitutePpemY	= 0;
		t->gInfo.bitDepth			= 0;
		t->gInfo.substituteBitDepth	= 0;
		t->gInfo.baseAddr			= NULL;
		t->gInfo.rowBytes			= 0;
	}

	return t;
}


void Delete_blocClass( blocClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, (void*)t->gInfo.baseAddr );

#ifdef ENABLE_CACHING_EBLC
		tsi_DeAllocMem(t->mem, (void*)(t->cacheTables));
#endif
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}



ebscClass *New_ebscClass( tsiMemObject *mem, InputStream *in )
{
F16Dot16 version;
register int i, j;
ebscClass *t = NULL;

	version			= ReadInt32(in);


	if ( version >= 0x00020000 && version < 0x00030000 ) {
		t 				= (ebscClass *) tsi_AllocMem( mem, sizeof( ebscClass ) );
		t->mem			= mem;

		t->version		= version;
		t->numSizes		= (uint32)ReadInt32(in);

		t->table		= (bitmapScaleEntry *) tsi_AllocMem( mem, t->numSizes * sizeof( bitmapScaleEntry ) );

		for ( i = 0; i < (int)t->numSizes; i++ ) {
			for ( j = 0; j < NUM_SBIT_METRICS_BYTES; j++ ) {
				t->table[i].hori[j] = ReadUnsignedByteMacro( in );
			}
			for ( j = 0; j < NUM_SBIT_METRICS_BYTES; j++ ) {
				t->table[i].vert[j] = ReadUnsignedByteMacro( in );
			}
			t->table[i].ppemX			= ReadUnsignedByteMacro( in );
			t->table[i].ppemY			= ReadUnsignedByteMacro( in );
			t->table[i].substitutePpemX	= ReadUnsignedByteMacro( in );
			t->table[i].substitutePpemY	= ReadUnsignedByteMacro( in );
		}
	}
	return t;
}


void Delete_ebscClass( ebscClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, (void*)t->table );
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}



static void ReadBigMetrics( bigGlyphMetrics *m, InputStream *in )
{
	m->height		= ReadUnsignedByteMacro( in );
	m->width		= ReadUnsignedByteMacro( in );
	m->horiBearingX	= (int8)ReadUnsignedByteMacro( in );
	m->horiBearingY	= (int8)ReadUnsignedByteMacro( in );
	m->horiAdvance	= ReadUnsignedByteMacro( in );
	m->vertBearingX	= (int8)ReadUnsignedByteMacro( in );
	m->vertBearingY	= (int8)ReadUnsignedByteMacro( in );
	m->vertAdvance	= ReadUnsignedByteMacro( in );
}


static void ReadSmallMetrics( bigGlyphMetrics *m, InputStream *in )
{



	m->height		= ReadUnsignedByteMacro( in );
	m->width		= ReadUnsignedByteMacro( in );
	m->horiBearingX	= (int8)ReadUnsignedByteMacro( in );
	m->horiBearingY	= (int8)ReadUnsignedByteMacro( in );
	m->horiAdvance	= ReadUnsignedByteMacro( in );

	m->vertBearingX	= m->horiBearingX;
	m->vertBearingY	= m->horiBearingY;
	m->vertAdvance	= m->horiAdvance;

#ifdef OLD

	m->height	= ReadUnsignedByteMacro( in );
	m->width	= ReadUnsignedByteMacro( in );
	m->BearingX	= (int8)ReadUnsignedByteMacro( in );
	m->BearingY	= (int8)ReadUnsignedByteMacro( in );
	m->Advance	= ReadUnsignedByteMacro( in );
#endif
}


static int FintBestSubstitute( blocClass * t, uint16 ppemX, uint16 ppemY )
{
register int i, limit = (int)t->nTables;
int errorX, errorY, error, bestI, smallestError;


	bestI = -1;
	smallestError = 0x7fffffff;

	for ( i = 0; i < limit; i++ ) {
		errorX = t->table[i].ppemX; errorX -= ppemX;
		if ( errorX < 0 ) errorX *= -4;
		errorY = t->table[i].ppemY; errorY -= ppemY;
		if ( errorY < 0 ) errorY *= -4;
		error = errorX + errorY;
		if ( error < smallestError ) {
			smallestError  = error;
			bestI = i;
		}
	}
	return bestI;
}



static bitmapSizeTable *FindBitmapSizeTable( blocClass *t, ebscClass *ebsc, uint16 ppemX, uint16 ppemY, sbitGlypInfoData *result )
{
int i, limit = (int)t->nTables;
bitmapSizeTable *bst = NULL;

	result->ppemX			= ppemX;
	result->ppemY			= ppemY;
	result->substitutePpemX	= ppemX;
	result->substitutePpemY	= ppemY;


	for (;;) {
		for ( i = 0; i < limit; i++ ) {

			if (t->requestedBitDepth != 0) {
				if ( (uint16)t->table[i].ppemX == ppemX &&
					 (uint16)t->table[i].ppemY == ppemY &&
					 (uint32)t->table[i].bitDepth == t->requestedBitDepth ) {
					bst = &(t->table[i]);
					break;
				}
			} else {
				if ( (uint16)t->table[i].ppemX == ppemX &&
					(uint16)t->table[i].ppemY == ppemY ) {
					bst = &(t->table[i]);
					break;
				}
			}
		}


		if ( bst == NULL &&
			 t->requestedBitDepth == 0) {
			if ( ebsc != NULL ) {

				for ( i = 0; i < (int)ebsc->numSizes; i++ ) {
					if ( ebsc->table[i].ppemX == ppemX && ebsc->table[i].ppemY == ppemY ) {
						ppemX	= result->substitutePpemX = ebsc->table[i].substitutePpemX;
						ppemY	= result->substitutePpemY = ebsc->table[i].substitutePpemY;
						ebsc	= NULL;
						break;
					}
				}

				if ( ebsc == NULL )
					continue;
			}


			if ( t->fontIsSbitOnly ) {
				if ((i = FintBestSubstitute(t, ppemX, ppemY)) >= 0 ) {
					result->substitutePpemX = (uint16)t->table[i].ppemX;
					result->substitutePpemY = (uint16)t->table[i].ppemY;
					bst = &(t->table[i]);
				}
			}

		}
		break;
	}

	return bst;
}

/*For fixing the Coverity Warning - Unintended sign extension (SIGN_EXTENSION)*/
#ifdef ENABLE_LP64_SUPPORT
static intptr_t RescalePixelValue( int16 value, uint16 ppem, uint16 substitutePpem )
#else
static int32 RescalePixelValue( int16 value, uint16 ppem, uint16 substitutePpem )
#endif
{
	if ( substitutePpem != ppem ) {
#ifdef ENABLE_LP64_SUPPORT
		intptr_t result = (intptr_t)(value  * ppem + (substitutePpem>>1)) / substitutePpem;
#else
		int32 result = (value  * ppem + (substitutePpem>>1)) / substitutePpem;
#endif
		return result;
	} else {
		return value;
	}
}



void GetFontWideSbitMetrics(blocClass *bloc, ebscClass *ebsc, uint16 ppemX, uint16 ppemY,
							T2K_FontWideMetrics *hori, T2K_FontWideMetrics *vert )
{
sbitGlypInfoData giData;
bitmapSizeTable *bst;
uint16 substitutePpemX, substitutePpemY;
int i;

	bst = FindBitmapSizeTable( bloc, ebsc, ppemX, ppemY, &giData );

	if ( bst != NULL ) {

		substitutePpemX = giData.substitutePpemX;
		substitutePpemY = giData.substitutePpemY;

		hori->isValid	= true;
		hori->Ascender	= (int16)RescalePixelValue( (int8)bst->hori[0], ppemY, substitutePpemY );
		hori->Descender	= (int16)RescalePixelValue( (int8)bst->hori[1], ppemY, substitutePpemY );
		hori->LineGap	= 0;
		hori->maxAW		= (uint16)RescalePixelValue( bst->hori[2], ppemX, substitutePpemX );
		hori->caretDy	= (int16)RescalePixelValue( (int8)bst->hori[3], ppemX, substitutePpemX );
		hori->caretDx	= (int16)RescalePixelValue( (int8)bst->hori[4], ppemY, substitutePpemY );


		for ( i = 0; i < 16; i++ ) {
			if ( hori->caretDx >= ONE16Dot16 || hori->caretDx <= -ONE16Dot16 ) break;
			if ( hori->caretDy >= ONE16Dot16 || hori->caretDy <= -ONE16Dot16 ) break;
			hori->caretDx <<= 1;
			hori->caretDy <<= 1;
		}

		vert->isValid	= true;
		vert->Ascender	= (int16)RescalePixelValue( (int8)bst->vert[0], ppemX, substitutePpemX );
		vert->Descender	= (int16)RescalePixelValue( (int8)bst->vert[1], ppemX, substitutePpemX );
		vert->LineGap	= 0;
		vert->maxAW		= (uint16)RescalePixelValue( bst->vert[2], ppemY, substitutePpemY );
		vert->caretDx	= (int16)RescalePixelValue( (int8)bst->vert[4], ppemX, substitutePpemX );
		vert->caretDy	= (int16)RescalePixelValue( (int8)bst->vert[3], ppemY, substitutePpemY );


		for ( i = 0; i < 16; i++ ) {
			if ( vert->caretDx >= ONE16Dot16 || vert->caretDx <= -ONE16Dot16 ) break;
			if ( vert->caretDy >= ONE16Dot16 || vert->caretDy <= -ONE16Dot16 ) break;
			vert->caretDx <<= 1;
			vert->caretDy <<= 1;
		}
	} else {
		hori->isValid	= false;
		vert->isValid	= false;
	}
}


int FindGlyph_blocClass( blocClass *t, ebscClass *ebsc, InputStream *in, uint16 glyphIndex, uint16 ppemX, uint16 ppemY, sbitGlypInfoData *result )
{
int i;
uint32 offset;
uint16 imageFormat, firstGlyphIndex;
bitmapSizeTable *bst;
UNUSED(in);

	assert( t != NULL );
	assert( result != NULL );

	bst = FindBitmapSizeTable( t, ebsc, ppemX, ppemY, result );

	offset = 0;
	imageFormat = 0;


	if ( bst != NULL && glyphIndex >= bst->startGlyphIndex && glyphIndex <= bst->endGlyphIndex ) {

		for ( i = 0; i < (int)bst->numberOfIndexSubTables; i++ ) {
			firstGlyphIndex = bst->table[i].firstGlyphIndex;
			if ( glyphIndex >= firstGlyphIndex && glyphIndex <= bst->table[i].lastGlyphIndex ) {

				uint16 indexFormat;
#ifndef ENABLE_CACHING_EBLC
				uint32 imageDataOffset, dataOffset;
#endif

				result->bitDepth			= bst->bitDepth;
				result->substituteBitDepth	= bst->bitDepth;
				result->flags				= bst->flags;

#ifndef ENABLE_CACHING_EBLC
				Seek_InputStream( in, t->startOffset + bst->indexSubTableArrayOffset + bst->table[i].additionalOffsetToIndexSubTable );



				indexFormat			= (uint16)ReadInt16( in );
				imageFormat			= (uint16)ReadInt16( in );
				imageDataOffset		= (uint32)ReadInt32( in );
				dataOffset			= Tell_InputStream( in );


#else
				indexFormat = bst->table[i].indexSubTable->indexFormat;
				imageFormat = bst->table[i].indexSubTable->imageFormat;
#endif

				switch ( indexFormat ) {
				case 1:
					{

#ifdef ENABLE_CACHING_EBLC
						indexSubTable3 *tempPtr = (indexSubTable3*)(bst->table[i].indexSubTable);

						offset =  (tempPtr->offsetArray)[glyphIndex - firstGlyphIndex];
#else
						Seek_InputStream( in, dataOffset + (glyphIndex-firstGlyphIndex) * sizeof(uint32) );
						offset = imageDataOffset + (uint32)ReadInt32( in );
#endif
						break;
					}
				case 2:
					{

#ifdef ENABLE_CACHING_EBLC
						indexSubTable2 *tempPtr = (indexSubTable2*)(bst->table[i].indexSubTable);

						offset = tempPtr->header.imageDataOffset + (glyphIndex-firstGlyphIndex) * tempPtr->imageSize;
						result->bigM = tempPtr->bigMetrics;
#else
						offset = imageDataOffset + (glyphIndex-firstGlyphIndex) * ReadInt32( in );
						ReadBigMetrics( &(result->bigM), in );
#endif

						break;
					}
				case 3:
					{

#ifdef ENABLE_CACHING_EBLC
					indexSubTable3 *tempPtr = (indexSubTable3*)(bst->table[i].indexSubTable);

					offset =  (tempPtr->offsetArray)[glyphIndex - firstGlyphIndex];
#else
					Seek_InputStream( in, dataOffset + (glyphIndex-firstGlyphIndex) * sizeof(uint16) );
					offset = imageDataOffset + (uint16)ReadInt16( in );
#endif
					}
					break;
				case 4:

					{
#ifdef ENABLE_CACHING_EBLC
						uint32 index;

						indexSubTable4 *tempPtr = (indexSubTable4*)(bst->table[i].indexSubTable);

						for ( index = 0; index < tempPtr->numGlyphs; index++ ) {
							if( glyphIndex == tempPtr->glyphArray[index].glyphCode )
							{
								offset = tempPtr->header.imageDataOffset + tempPtr->glyphArray[index].offset;
								break;
							}
						}

#else
						uint32 numGlyphs, index;
						uint16 glyphCode, tempOffset;

						numGlyphs = (uint32)ReadInt32( in );
						for ( index = 0; index < numGlyphs; index++ ) {
							glyphCode	= (uint16)ReadInt16( in );
							tempOffset		= (uint16)ReadInt16( in );
							if ( glyphCode == glyphIndex ) {
								offset = imageDataOffset + tempOffset;
								break;
							}
						}
#endif
					}
					break;
				case 5:

#ifdef ENABLE_CACHING_EBLC
					{
						uint32 index;
						indexSubTable5 *tempPtr = (indexSubTable5*)(bst->table[i].indexSubTable);
						for ( index = 0; index < tempPtr->numGlyphs; index++ ) {
							if ( tempPtr->glyphArray[index] == glyphIndex ) {
								offset = tempPtr->header.imageDataOffset + index * tempPtr->imageSize;
								break;
							}
						}
					}
#else
					{
						uint32 imageSize, numGlyphs, index;
						uint16 glyphCode;

						imageSize = (uint32)ReadInt32( in );
						ReadBigMetrics( &(result->bigM), in);
						numGlyphs = (uint32)ReadInt32( in );
						for ( index = 0; index < numGlyphs; index++ ) {
							glyphCode	= (uint16)ReadInt16( in );
							if ( glyphCode == glyphIndex ) {
								offset = imageDataOffset + index * imageSize;
								break;
							}
						}
					}
#endif
					break;
				}
				break;
			}
		}
	}

	result->offset		= offset;
	result->imageFormat	= imageFormat;
	result->glyphIndex	= glyphIndex;

	return offset != 0;
}



static uint8 *CreateBitMap( tsiMemObject *mem, InputStream *in, sbitGlypInfoData *gInfo, int width, int height, int bitDepth, uint8 greyScaleLevel, int byteAligned, int32 *rowBytesPtr, int myBlackValue )
{
register uint32 N, rowBytes;
register uint8 *baseAddr, *row;
int x,y, bitCount, bitBuffer, bitMask;


	if ( greyScaleLevel == 0 ) {
#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
		rowBytes = (uint32)((width + 31) / 32);
		rowBytes <<= 2;
#else
		rowBytes = (uint32)((width + 7) / 8);
#endif
	} else {
#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
		rowBytes = (uint32)((width + 3)/4);
		rowBytes <<= 2;
#else
		rowBytes = (uint32)width;
#endif
	}


	N = rowBytes * height;
	gInfo->N = N;


	if (N == 0) {
		*rowBytesPtr = (int32)NULL;
		return NULL;
	}


	baseAddr = row = (uint8*)tsi_AllocMem( mem, N * sizeof( uint8 ) );
	memset(baseAddr, 0, N);

	bitCount	= 0;
	bitBuffer	= 0;



	if ( greyScaleLevel > 0 ) {


		gInfo->bitDepth = 8;

		if (greyScaleLevel == 0xFF) {


			bitCount = bitDepth;
			bitMask = (1 << bitDepth) - 1;

			for ( y = 0; y < height; y++ ) {
				for ( x = 0; x < width; x++ ) {
					if ( (bitCount-=bitDepth) == 0 ) {
						bitBuffer = ReadUnsignedByteMacro( in );
						bitCount = 8;
					}
					row[x] = (uint8)( (bitBuffer >> (bitCount-bitDepth)) & bitMask );
				}

				row += width;

				if ( byteAligned )
					bitCount = bitDepth;
			}
		} else {




			gInfo->bitDepth = 8;

			switch (bitDepth) {

			case 1:

				for ( y = 0; y < height; y++ ) {
					for ( x = 0; x < width; x++ ) {
						if ( bitCount-- == 0 ) {
							bitBuffer = ReadUnsignedByteMacro( in );
							bitCount = 7;
						}
						bitBuffer += bitBuffer;
						row[x] = (uint8)(bitBuffer & 0x100 ? myBlackValue : 0);
					}

					row += rowBytes;

					if ( byteAligned )
						bitCount = 0;
				}
				break;

			case 2:

				{
				int lt_gray = myBlackValue / 3;
				int dk_gray = myBlackValue * 2/3;
					bitCount = 2;

					for ( y = 0; y < height; y++ ) {
						for ( x = 0; x < width; x++ ) {
							if ( (bitCount-=2) == 0 ) {
								bitBuffer = ReadUnsignedByteMacro( in );
								bitCount = 8;
							}
							switch ( (bitBuffer >> (bitCount-2)) & 0x03 )
							{
							case 0:
								row[x] = (uint8)0;
								break;
							case 1:
								row[x] = (uint8)lt_gray;
								break;
							case 2:
								row[x] = (uint8)dk_gray;
								break;
							case 3:
								row[x] = (uint8)myBlackValue;
								break;
							}
						}

						row += rowBytes;

						if ( byteAligned )
							bitCount = 2;
					}
				}
				break;

			case 4:

				{
				uint8 tmp_val;

					if (myBlackValue == 0x7E) {

						for ( y = 0; y < height; y++ ) {
							for ( x = 0; x < width; x = x+2 ) {
								bitBuffer = ReadUnsignedByteMacro( in );
								tmp_val = (uint8)((bitBuffer & 0xF0) >> 4);
								row[x] = (uint8)((tmp_val << 3) + ((tmp_val >> 1) & 0x06));
								if ((x+1) < width) {
									tmp_val = (uint8)(bitBuffer & 0x0F);
									row[x+1] = (uint8)((tmp_val << 3) + ((tmp_val >> 1) & 0x06));
								}
							}

							row += rowBytes;
						}
					} else {

						for ( y = 0; y < height; y++ ) {
							for ( x = 0; x < width; x = x+2 ) {
								bitBuffer = ReadUnsignedByteMacro( in );
								tmp_val = (uint8)((bitBuffer & 0xF0) >> 4);
								row[x] = (uint8)((tmp_val << 4) + tmp_val);
								if ((x+1) < width) {
									tmp_val = (uint8)(bitBuffer & 0x0F);
									row[x+1] = (uint8)((tmp_val << 4) + tmp_val);
								}
							}

							row += rowBytes;
						}
					}
				}
				break;

			case 8:

				if (myBlackValue == 0x7E) {

					for ( y = 0; y < height; y++ ) {
						for ( x = 0; x < width; x++ ) {

							row[x] = (uint8)((ReadUnsignedByteMacro( in ) * 0x7E + 0x3F) / 0x7E);
						}
					}
				} else {

					for ( y = 0; y < height; y++ ) {
						for ( x = 0; x < width; x++ ) {
							row[x] = ReadUnsignedByteMacro( in );
						}
					}
				}
				break;

			}
		}

	} else {


		gInfo->bitDepth = 1;



		switch ( bitDepth ) {

		case 2:

			bitCount = 2;
			for ( y = 0; y < height; y++ ) {
				for ( x = 0; x < width; x++ ) {
					if ( (bitCount -= 2) == 0 ) {
						bitBuffer = ReadUnsignedByteMacro( in );
						bitCount  = 8;
					}
					if ( (bitBuffer >> (bitCount-2)) & 0x02 )
						row[x>>4] |= (uint8)(1 << (7 - x%8));
				}

				row += rowBytes;

				if ( byteAligned )
					bitCount = 2;
			}
			break;

		case 4:

			bitCount = 4;
			for ( y = 0; y < height; y++ ) {
				for ( x = 0; x < width; x++ ) {
					if ( (bitCount -= 4) == 0 ) {
						bitBuffer = ReadUnsignedByteMacro( in );
						bitCount  = 8;
					}
					if ( (bitBuffer >> (bitCount-4)) & 0x08 )
						row[x>>3] |= (uint8)(1 << (7 - x%8));
				}

				row += rowBytes;

				if ( byteAligned )
					bitCount = 4;
			}
			break;

		case 8:

			for ( y = 0; y < height; y++ ) {
				for ( x = 0; x < width; x++ ) {
					bitBuffer = ReadUnsignedByteMacro( in );
					if ( (bitBuffer & 0x80 ) )
						row[x>>3] |= (uint8)(1 << (7 - x%8));
				}

				row += rowBytes;
			}
			break;

		default:


			if (byteAligned) {

				for ( y = 0; y < height; y++ ) {
					for ( x = 0; x < (int)rowBytes; x++ ) {
						row[x] = ReadUnsignedByteMacro( in );
					}
					row += rowBytes;
				}
			} else {
				uint8 outByte;

				for ( y = 0; y < height; y++ ) {
					outByte = 0;
					for ( x = 0; x < width; x++ ) {
						if ( bitCount-- == 0 ) {
							bitBuffer = ReadUnsignedByteMacro( in );
							bitCount = 7;
						}
						bitBuffer += bitBuffer;
						if ( bitBuffer & 0x100 ) {
							outByte = (uint8)(outByte | (0x80 >> ((uint8)x&07)));
						}
						if ( (x & 0x07) == 0x07 ) {

							row[x>>3] = outByte;
							outByte = 0;
						}
					}
					if ( (x & 0x07) != 0 ) {

						row[x>>3] = outByte;
					}

					row += rowBytes;

					if ( byteAligned )
						bitCount = 0;
				}
			}
			break;

		}
	}


	*rowBytesPtr = (int32)rowBytes;
	return baseAddr;
}


extern void  tsi_ValidateMemory( register tsiMemObject *t );


static void MergeBits( sbitGlypInfoData *bit1, sbitGlypInfoData *bit2, uint8 xOffset2, uint8 yOffset2, uint8 greyScaleLevel  )
{
register int x2, x1;
register uint8 *row1	= bit1->baseAddr;
register uint8 *end1;
register uint8 *row2	= bit2->baseAddr;
register int width1		= bit1->bigM.width;
register int width2		= bit2->bigM.width;
int32 rowBytes1 		= bit1->rowBytes;
int32 rowBytes2 		= bit2->rowBytes;
int	y;

	if ( row1 == NULL || row2 == NULL )
		return;
	end1 = row1 + bit1->bigM.height * rowBytes1;
	row1 += rowBytes1 * yOffset2;
	if ( greyScaleLevel > 0 ) {

		for ( y = bit2->bigM.height; y > 0; y-- ) {
			for ( x2 = 0, x1 = xOffset2; x2 < width2 && x1 < width1; x2++, x1++ ) {

				register uint8 v2 = row2[x2];
				if ( v2 != 0 && v2 > row1[x1] ) {
					row1[x1] = v2;
				}
			}
			row1 += rowBytes1;
			row2 += rowBytes2;
			if ( row1 >= end1 )
				break;
		}
	} else {
		register int bitBuffer = 0;

		for ( y = bit2->bigM.height; y > 0; y-- ) {
			for ( x2 = 0, x1 = xOffset2; x2 < width2 && x1 < width1; x2++, x1++ ) {
				if ( (x2 & 7) == 0 ) {
					bitBuffer = row2[x2>>3];
				}
				bitBuffer += bitBuffer;
				if ( bitBuffer & 0x100 ) {
					row1[x1>>3] = (uint8)(row1[x1>>3] | (0x80 >> (x1&7)));
				}
			}
			row1 += rowBytes1;
			row2 += rowBytes2;
			if ( row1 >= end1 )
				break;
		}
	}
}

#ifndef ENABLE_SBITS_TRANSFORM


static void ScaleYBits( uint8 *baseAddr1, uint8* baseAddr2, int32 height1, int32 height2, int32 rowBytes )
{
register uint8 *row1 = baseAddr1;
register uint8 *row2 = baseAddr2;
register int32 i, pos1, pos2, totalDistance;


	totalDistance = height2 * height1;

	pos2 = height1>>1;

	pos1 = height2;

	if ( height2 > height1 ) {

		while ( pos2 < totalDistance ) {
			if ( pos1 < pos2 ) {
				pos1 += height2;
				row1 += rowBytes;
			}

			for ( i = 0; i < rowBytes; i++ ) row2[i] = row1[i];
			pos2 += height1;
			row2 += rowBytes;
		}
	} else {

		while ( pos2 < totalDistance ) {
			while ( pos1 < pos2 ) {
				pos1 += height2;
				row1 += rowBytes;
			}

			for ( i = 0; i < rowBytes; i++ ) row2[i] = row1[i];
			pos2 += height1;
			row2 += rowBytes;
		}
	}
}



static void ScaleXBits( uint8 *baseAddr1, uint8* baseAddr2, int32 height, int32 width1, int32 width2,
						int32 rowBytes1, int32 rowBytes2, uint8 greyScaleLevel )
{
register uint8 *row1 = baseAddr1;
register uint8 *row2 = baseAddr2;
register int32 pos1, pos2;
int32 x1, x2, y;


	for ( y = 0; y < height; y++ ) {

		pos2 = width1>>1;

		pos1 = width2;


		if ( greyScaleLevel > 0 ) {

			for ( x1 = x2 = 0; x2 < width2; ) {
				while ( pos1 < pos2 ) {
					x1++;
					pos1 += width2;
				}

				row2[x2] = row1[x1];
				x2++;
				pos2 += width1;
			}
		} else {

			register uint8 outByte = 0;
			register uint8 inByte = row1[0];

			for ( x1 = x2 = 0; x2 < width2; ) {
				while ( pos1 < pos2 ) {
					x1++;
					pos1 += width2;
					inByte = (uint8)(inByte + inByte);
					if ( (x1 & 0x07) == 0 ) {
						inByte = row1[x1>>3];
					}
				}

				if ( inByte & 0x80 ) {
					outByte = (uint8)(outByte | (0x80 >> (x2&7)));
				}
				if ( (x2 & 0x07) == 0x07 ) {
					row2[x2>>3] = outByte;
					outByte = 0;
				}
				x2++;
				pos2 += width1;
			}
			if ( (x2 & 0x07) != 0 ) {
				row2[(x2-1)>>3] = outByte;
			}
		}
		row1 += rowBytes1;
		row2 += rowBytes2;
	}
}



void ScaleBits( tsiMemObject *mem, sbitGlypInfoData *bits, uint8 greyScaleLevel, uint16 cmd )
{
int32 width2, height2;
uint8 *baseAddr2;
uint16 substitutePpemX = bits->substitutePpemX;
uint16 substitutePpemY = bits->substitutePpemY;
uint16 ppemX	= bits->ppemX;
uint16 ppemY	= bits->ppemY;
int32 width1	= bits->bigM.width;
int32 height1	= bits->bigM.height;
int yOrder, xOrder, n;

	width2	= (width1  * ppemX + (substitutePpemX>>1)) / substitutePpemX;
	height2	= (height1 * ppemY + (substitutePpemY>>1)) / substitutePpemY;

#ifdef ENABLE_EXTENDED_LCD_OPTION
	if ( (cmd & EXT_HOR_RGB) == EXT_HOR_RGB ||
		 (cmd & EXT_HOR_BGR) == EXT_HOR_BGR ) {

		int16 a;

		width2 = width2 + width2 + width2;
		a = bits->bigM.horiBearingX;
		bits->bigM.horiBearingX = (int16) (a+a+a);
		a = bits->bigM.vertBearingX;
		bits->bigM.vertBearingX = (int16) (a+a+a);
	}
	else if ( (cmd & EXT_VER_RGB) == EXT_VER_RGB ||
			  (cmd & EXT_VER_BGR) == EXT_VER_BGR ) {

			int16 a;

			height2 = height2 + height2 + height2;
			a = bits->bigM.horiBearingY;
			bits->bigM.horiBearingY = (int16) (a+a+a);
			a = bits->bigM.vertBearingY;
			bits->bigM.vertBearingY = (int16) (a+a+a);
		}
#else
	UNUSED( cmd );
#endif

	yOrder = -1;
	xOrder = 0;
	if ( height2 > height1 ) {
		yOrder = 1;

	} else if ( height2 < height1 ) {
		yOrder = 0;
		xOrder = 1;
	}
	if ( width1 == width2 )
		xOrder = -1;

	for ( n = 0; n < 2; n++ ) {
		if ( yOrder == n ) {

			baseAddr2 = (uint8 *)tsi_AllocMem( mem, (size_t)(height2 * bits->rowBytes) );
			ScaleYBits( bits->baseAddr, baseAddr2, height1, height2, bits->rowBytes );
			tsi_DeAllocMem( mem, (void*)bits->baseAddr );
			bits->baseAddr			= baseAddr2;
			bits->bigM.height		= (uint16)height2;
			bits->bigM.horiBearingY	= ( int16)(( bits->bigM.horiBearingY * ppemY + (substitutePpemY>>1)) / substitutePpemY);
			bits->bigM.vertBearingY	= ( int16)(( bits->bigM.vertBearingY * ppemY + (substitutePpemY>>1)) / substitutePpemY);
			bits->bigM.vertAdvance	= (uint16)(( bits->bigM.vertAdvance  * ppemY + (substitutePpemY>>1)) / substitutePpemY);
		} else if ( xOrder == n ) {

			int32 rowBytes2;
			if ( greyScaleLevel == 0 ) {
#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
				rowBytes2 = (width2+31) / 32;
				rowBytes2 <<= 2;
#else
				rowBytes2 = (width2+7) / 8;
#endif
			} else {
#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
				rowBytes2 = (width2+3)/4;
				rowBytes2 <<= 2;
#else
				rowBytes2 = width2;
#endif
			}
			baseAddr2 = (uint8 *)tsi_AllocMem( mem, (size_t)(rowBytes2 * height2) );
			ScaleXBits( bits->baseAddr, baseAddr2, height2, width1, width2, bits->rowBytes, rowBytes2, greyScaleLevel );
			tsi_DeAllocMem( mem, (void*)bits->baseAddr );
			bits->baseAddr			= baseAddr2;
			bits->rowBytes			= rowBytes2;
			bits->bigM.width		= (uint16)width2;
			bits->bigM.horiBearingX	= ( int16)(( bits->bigM.horiBearingX * ppemX + (substitutePpemX>>1)) / substitutePpemX);
			bits->bigM.vertBearingX	= ( int16)(( bits->bigM.vertBearingX * ppemX + (substitutePpemX>>1)) / substitutePpemX);
			bits->bigM.horiAdvance	= (uint16)(( bits->bigM.horiAdvance  * ppemX + (substitutePpemX>>1)) / substitutePpemX);
		}
	}

	bits->N = bits->rowBytes * bits->bigM.height;
}

#endif


typedef struct
{
	uint16		glyphIndex;
	uint8		xOffset, yOffset;
	sbitGlypInfoData	gInfo;
} compositeGlyphDescriptor;


void ExtractBitMap_blocClass( blocClass *t, ebscClass *ebsc, sbitGlypInfoData *gInfo, InputStream *in, uint32 bdatOffset, uint8 greyScaleLevel, int recursionLevel, int myBlackValue, uint16 cmd )
{
int i, numComponents;
int32 rowBytes;
uint32 N;
compositeGlyphDescriptor *comp;
uint8 *baseAddr	= NULL;

#ifndef ENABLE_EXTENDED_LCD_OPTION
	UNUSED(cmd);
#endif
	rowBytes	= 0;
	Seek_InputStream( in, bdatOffset +  gInfo->offset );
	gInfo->smallMetricsUsed = false;

	switch( gInfo->imageFormat ) {
	case 1:

		ReadSmallMetrics( &(gInfo->bigM), in );
		gInfo->smallMetricsUsed = true;

		if ( myBlackValue ) {
			baseAddr = CreateBitMap( t->mem, in, gInfo, gInfo->bigM.width, gInfo->bigM.height, gInfo->bitDepth, greyScaleLevel, true, &rowBytes, myBlackValue );
		}
		break;
	case 2:

		ReadSmallMetrics( &(gInfo->bigM), in );
		gInfo->smallMetricsUsed = true;

		if ( myBlackValue ) {
			baseAddr = CreateBitMap( t->mem, in, gInfo, gInfo->bigM.width, gInfo->bigM.height, gInfo->bitDepth, greyScaleLevel, false, &rowBytes, myBlackValue );
		}
		break;


	case 5:


		if ( myBlackValue ) {
			baseAddr = CreateBitMap( t->mem, in, gInfo, gInfo->bigM.width, gInfo->bigM.height, gInfo->bitDepth, greyScaleLevel, false, &rowBytes, myBlackValue );
		}
		break;
	case 6:

		ReadBigMetrics( &(gInfo->bigM), in );

		if ( myBlackValue ) {
			baseAddr = CreateBitMap( t->mem, in, gInfo, gInfo->bigM.width, gInfo->bigM.height, gInfo->bitDepth, greyScaleLevel, true, &rowBytes, myBlackValue );
		}
		break;
	case 7:

		ReadBigMetrics( &(gInfo->bigM), in );

		if ( myBlackValue ) {
			baseAddr = CreateBitMap( t->mem, in, gInfo, gInfo->bigM.width, gInfo->bigM.height, gInfo->bitDepth, greyScaleLevel, false, &rowBytes, myBlackValue );
		}
		break;
	case 8:

		ReadSmallMetrics( &(gInfo->bigM), in );
		gInfo->smallMetricsUsed = true;
		Seek_InputStream(in, in->pos + 1L);
		goto readNumComponents;
	case 9:

		ReadBigMetrics( &(gInfo->bigM), in );


readNumComponents:


		numComponents = (uint16)ReadInt16( in );
		comp = (compositeGlyphDescriptor *) tsi_AllocMem( t->mem, numComponents * sizeof( compositeGlyphDescriptor ) );
		for ( i = 0; i < numComponents; i++ ) {
			comp[i].glyphIndex 	= (uint16)ReadInt16( in );
			comp[i].xOffset		= ReadUnsignedByteMacro( in );
			comp[i].yOffset		= ReadUnsignedByteMacro( in );
		}

		for ( i = 0; i < numComponents; i++ ) {
			FindGlyph_blocClass( t, ebsc, in, comp[i].glyphIndex, gInfo->substitutePpemX, gInfo->substitutePpemY, &(comp[i].gInfo) );
		}

		if ( myBlackValue ) {
			if ( greyScaleLevel == 0 ) {
	#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
				rowBytes = (gInfo->bigM.width+31) / 32;
				rowBytes <<= 2;
	#else
				rowBytes = (gInfo->bigM.width+7) / 8;
	#endif
			} else {
	#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
				rowBytes = (gInfo->bigM.width+3)/4;
				rowBytes <<= 2;
	#else
				rowBytes = gInfo->bigM.width;
	#endif
			}

			N			= (uint32)(rowBytes * gInfo->bigM.height);

			baseAddr = (uint8*) tsi_AllocMem( t->mem, N * sizeof( uint8 ) );
			gInfo->N = N;

			for ( i = 0; i < (int)N; i++ )
				baseAddr[i] = 0;

			gInfo->baseAddr = baseAddr;
			gInfo->rowBytes = rowBytes;
			if ( ++recursionLevel <= MAX_SBIT_RECURSION_DEPTH ) {
				for ( i = 0; i < numComponents; i++ ) {
					ExtractBitMap_blocClass( t, ebsc, &(comp[i].gInfo), in, bdatOffset, greyScaleLevel, recursionLevel, myBlackValue, cmd );

					MergeBits( gInfo, &(comp[i].gInfo), comp[i].xOffset, comp[i].yOffset, greyScaleLevel );

					tsi_DeAllocMem( t->mem, comp[i].gInfo.baseAddr ); comp[i].gInfo.baseAddr = NULL;
				}
			}
			tsi_DeAllocMem( t->mem, (void*)comp );
		}
		break;
	}


	gInfo->baseAddr = baseAddr;
	gInfo->rowBytes = rowBytes;

#ifndef ENABLE_SBITS_TRANSFORM

	if (greyScaleLevel != 0xFF) {
		if (
#ifdef ENABLE_EXTENDED_LCD_OPTION

		      (cmd & (EXT_HOR_RGB | EXT_HOR_BGR | EXT_VER_RGB | EXT_VER_BGR)) != 0 ||
#endif
			  gInfo->substitutePpemX != gInfo->ppemX || gInfo->substitutePpemY != gInfo->ppemY )
		{
			ScaleBits( t->mem, gInfo, greyScaleLevel, cmd );
		}
	}
#endif
}


#endif








