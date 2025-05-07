/*
	$Header: /home/archive/FontFusion/FontFusion/core/bdf.c,v 1.25 2012/01/19 21:11:59 sflynn Exp $

 * bdf.c
 * Font Fusion Copyright (c) 2005-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Shawn Flynn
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
#include FF_T1_HEADER


#ifdef ENABLE_BDF



typedef struct {
uint32 length;					
uint32 currentLineLength;		
int8 *lineDataPtr;				
uint32 tokenLen;				
} lineStats ;


static void getLine ( bdfClass *bdfPtr , lineStats *linePtr );
static void bdfTokens ( bdfClass *bdfPtr, lineStats *linePtr );
static void getNum ( lineStats *linePtr, uint32 *tempLen, uint32 *tempLen1 );
static int32 aToi ( lineStats *linePtr, uint32 initialOffset );
static int getHexIndex(char charValue);
static int32 isHex (uint8 *adobeName, int32 i);


#ifdef ENABLE_SBITS
#ifdef ENABLE_SBITS_TRANSFORM
extern void transformSbits( tsiMemObject *mem, sbitGlypInfoData *gInfo, int8 xFracPenDelta,
							int8 yFracPenDelta, T2K_TRANS_MATRIX *trans, uint8 greyScaleLevel, uint16 cmd );
#else
extern void ScaleBits( tsiMemObject *mem, sbitGlypInfoData *bits, uint8 greyScaleLevel, uint16 cmd );
#endif 
#endif 

#ifdef ENABLE_EXTENDED_BDF
#define BDFOTF_MEMORY()																	\
	if(bdfPtr->bdfOTFObj == NULL)														\
	{																					\
		bdfPtr->bdfOTFObj = (bdfOTF *)tsi_AllocMem(bdfPtr->mem, sizeof(bdfOTF));		\
		CLIENT_MEMSET(bdfPtr->bdfOTFObj, 0, sizeof(bdfOTF));							\
	}
#endif 

static void getLine ( bdfClass *bdfPtr , lineStats *linePtr )
{
	uint32 offsetStart;
	uint32 pos, currentTempPos;
	uint8 ch = 0xff;
	uint8 *lineData;
	uint8 count;
	InputStream *in = bdfPtr->in;

	currentTempPos = Tell_InputStream( in );


	if ( (currentTempPos < in->maxPos) ) {
		ch = ReadUnsignedByteMacro ( in );

		if ( ch == '\r' || ch == '\n' ) {
			
			linePtr->tokenLen = 0;
			linePtr->currentLineLength = 0;
			return;
		}
		currentTempPos ++;
		count = ch;

		while ( ch == ' ' ) {
			count = ch;
			ch = ReadUnsignedByteMacro ( in );
			currentTempPos ++;
		}
	}

	pos = 1;
	offsetStart = currentTempPos - pos ;
	count = 0;

	while ( (currentTempPos < in->maxPos) ) {
		ch = ReadUnsignedByteMacro ( in );
		if ( !(ch == '\r' || ch == '\n') ) {
			if( (ch == ' ') &&
				!count ) {
				linePtr->tokenLen = pos;
				count++;
			}
			pos++;
			currentTempPos++;
		} else {
			break;
		}
	}

	
	if ( count == 0 ) {
		linePtr->tokenLen = pos;
	}

	
	if( pos > linePtr->length ) {
		linePtr->lineDataPtr = (int8*)tsi_ReAllocMem( bdfPtr->mem, (void*)linePtr->lineDataPtr, pos );
		linePtr->length = pos;
	}

	lineData = (uint8*)linePtr->lineDataPtr;

	Seek_InputStream ( in, offsetStart);
	ReadSegment ( in, lineData, pos );

	if ( (currentTempPos < in->maxPos) ) {
		if ( ch == '\r' ) { 
			ch = ReadUnsignedByteMacro ( in );
			ch = ReadUnsignedByteMacro ( in );

			if ( ch == '\n' ) {
				Seek_InputStream ( in, currentTempPos + 2);
			} else {
				Seek_InputStream ( in, currentTempPos + 1);
			}
		} else {
			Seek_InputStream ( in, currentTempPos + 1);
		}
	}
	linePtr->currentLineLength = pos;
}


static void bdfTokens ( bdfClass *bdfPtr, lineStats *linePtr)
{
	uint32 tempLen, tempLen1;
	int32 number;
	int32 count;
	int32 temp = 0;int32 tempV = 0;
	bdfMetricsWidths *sdwidthPtr;
	uint32 currentTempPos;
	uint8 ch;

	

	bdfPtr->metricsSet = 0;
	sdwidthPtr = (bdfMetricsWidths *)tsi_AllocMem (bdfPtr->mem, sizeof(bdfMetricsWidths) + sizeof(	bdfGlobalVector ) );
	sdwidthPtr->vVector = NULL;

	while( ( currentTempPos = Tell_InputStream( bdfPtr->in )) < bdfPtr->in->maxPos ) {
		tempLen = 0;
		getLine ( bdfPtr, linePtr );
		tempLen = linePtr->tokenLen;

		if( (tempLen == 9) &&
			(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"STARTCHAR", 9) == 0 )) {
		
			currentTempPos = Tell_InputStream( bdfPtr->in );
			Seek_InputStream ( bdfPtr->in, currentTempPos - 2 );

			ch = ReadUnsignedByteMacro ( bdfPtr->in );
			if ( (ch != '\r') &&
				 (ch != '\n') ){
				ch = ReadUnsignedByteMacro ( bdfPtr->in );
			}

			if ( ch == '\r' ) {
				ch = ReadUnsignedByteMacro ( bdfPtr->in );
				if ( ch == '\n' ) {
					Seek_InputStream ( bdfPtr->in, currentTempPos - linePtr->currentLineLength - 2);
				} else {
					Seek_InputStream ( bdfPtr->in, currentTempPos - linePtr->currentLineLength - 1);
				}
			} else {
				Seek_InputStream ( bdfPtr->in, currentTempPos - linePtr->currentLineLength - 1);
			}
			break;
		}

		if ( (tempLen == 4) &&
			 (CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"SIZE", 4) == 0 )) {
		
			bdfPtr->bits = 0;
			count = 0;
			
			while ( tempLen < linePtr->currentLineLength ) {
				getNum ( linePtr, &tempLen1, &tempLen);

				
				number = aToi( linePtr, tempLen1 );

				switch (count) {
				case 0 : bdfPtr->pointSize = number;
					break;
				case 1 : bdfPtr->xres = number;
					break;
				case 2 : bdfPtr->yres = number;
					break;
				case 3 : bdfPtr->bits = number;
					break;
				}
				count++;
			}

		} else if ( (tempLen == 11) &&
					(CLIENT_STRNCMP( (const char *)linePtr->lineDataPtr, "FONT_ASCENT", 11) == 0 ) ) {
			
			getNum ( linePtr, &tempLen1, &tempLen );
			
			bdfPtr->ascent = aToi( linePtr, tempLen1);

		} else if ( (tempLen == 10) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr, "METRICSSET", 10 ) == 0 ) ) {
			
			getNum ( linePtr, &tempLen1, &tempLen );
			
			bdfPtr->metricsSet = aToi( linePtr, tempLen1);
		} else if ( (tempLen == 12) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"FONT_DESCENT", 12) == 0 )) {
			
			getNum ( linePtr, &tempLen1, &tempLen );
			
			bdfPtr->descent = aToi( linePtr, tempLen1);

		} else if ( (bdfPtr->metricsSet != 1) &&
					(tempLen == 6) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"SWIDTH", 6) == 0 ) ) {
			count = 0;
			
			while ( tempLen < linePtr->currentLineLength ) {
				getNum ( linePtr, &tempLen1, &tempLen);

				
				number = aToi( linePtr, tempLen1 );

				switch (count) { 
				case 0 : bdfPtr->sdwidths->sWidth0_1 = number;
					break;
				case 1 : bdfPtr->sdwidths->sWidth0_2 = number;
					break;
				}
				count++;
			}
			temp++;

		} else if ( (bdfPtr->metricsSet != 0) &&
					(tempLen == 7) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"SWIDTH1", 7) == 0 ) ) {
			count = 0;
			
			while ( tempLen < linePtr->currentLineLength ) {
				getNum ( linePtr, &tempLen1, &tempLen);

				
				number = aToi( linePtr, tempLen1 );

				switch (count) { 
				case 0 : bdfPtr->sdwidths->sWidth1_1 = number;
					break;
				case 1 : bdfPtr->sdwidths->sWidth1_2 = number;
					break;
				}
				count++;
			}
			temp++;

		} else if ( (bdfPtr->metricsSet != 1) &&
					(tempLen == 6) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"DWIDTH", 6) == 0 ) ) {
			count = 0;
			
			while ( tempLen < linePtr->currentLineLength ) {
				getNum ( linePtr, &tempLen1, &tempLen);

				
				number = aToi( linePtr, tempLen1 );

				switch (count) { 
				case 0 : bdfPtr->sdwidths->dWidth0_1 = number;
					break;
				case 1 : bdfPtr->sdwidths->dWidth0_2 = number;
					break;
				}
				count++;
			}
			temp++;

		} else if ( (bdfPtr->metricsSet != 0) &&
					(tempLen == 7) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"DWIDTH1", 7) == 0 )) {
			count = 0;
			
			while ( tempLen < linePtr->currentLineLength ) {
				getNum ( linePtr, &tempLen1, &tempLen);

				
				number = aToi( linePtr, tempLen1 );

				switch (count) { 
				case 0 : bdfPtr->sdwidths->dWidth1_1 = number;
					break;
				case 1 : bdfPtr->sdwidths->dWidth1_2 = number;
					break;
				}
				count++;
			}
			temp++;

		} else if ( (tempLen == 7) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"VVECTOR", 7) == 0 )) {
			count = 0;
			sdwidthPtr->vVector = (bdfGlobalVector*)((uint8*)sdwidthPtr + sizeof(bdfMetricsWidths));
			
			while ( tempLen < linePtr->currentLineLength ) {
				getNum ( linePtr, &tempLen1, &tempLen);

				
				number = aToi( linePtr, tempLen1 );

				switch (count) { 
				case 0 : sdwidthPtr->vVector->vVectorx = number;
					break;
				case 1 : sdwidthPtr->vVector->vVectory = number;
					break;
				}
				count++;
			}
			temp++;
			tempV++;
		} else if ( (tempLen == 16) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"CHARSET_REGISTRY", 16) == 0 )) {
			
		} else if ( (tempLen == 16) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr,"CHARSET_ENCODING", 16) == 0 )) {
			
		} else if ( (tempLen == 15) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr, "FONTBOUNDINGBOX", 15) == 0)) {
			count = 0;
			
			while ( tempLen < linePtr->currentLineLength ) {
				getNum ( linePtr, &tempLen1, &tempLen );

				
				number = aToi( linePtr, tempLen1);

				switch (count) { 
				case 0 : bdfPtr->xmax = number; 
					break;
				case 1 : bdfPtr->ymax = number; 
					break;
				case 2: bdfPtr->xmin = number;  
					break;
				case 3 : bdfPtr->ymin = number ; 
					break;
				}
				count++;
			}
		} else if ( (tempLen == 18) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr, "UNDERLINE_POSITION", 18) == 0)) {
			getNum ( linePtr, &tempLen1, &tempLen );
			
			bdfPtr->underLinePos = aToi( linePtr, tempLen1);

		} else if ( (tempLen == 19) &&
					(CLIENT_STRNCMP ( (const char *)linePtr->lineDataPtr, "UNDERLINE_THICKNESS", 19) == 0)) {
			getNum ( linePtr, &tempLen1, &tempLen );
			
			bdfPtr->underLineThickness = aToi( linePtr, tempLen1);

		} else if ( (tempLen == 5) &&
					(CLIENT_STRNCMP( "CHARS", (const char *)linePtr->lineDataPtr, 5) == 0)) {
			
			getNum ( linePtr, &tempLen1, &tempLen );
			
			bdfPtr->numGlyf = aToi( linePtr, tempLen1);

		} 
#ifdef ENABLE_FONT_STRING
        else if ( (tempLen == 10) &&
					(CLIENT_STRNCMP ("PIXEL_SIZE", (const char *)linePtr->lineDataPtr, 10) == 0)) {
			getNum ( linePtr, &tempLen1, &tempLen );
			bdfPtr->pixelSize = (uint16)aToi( linePtr, tempLen1);

		} else if ( (tempLen == 11) &&
					(CLIENT_STRNCMP ("FAMILY_NAME", (const char *)linePtr->lineDataPtr, 11) == 0)) {
			number = Tell_InputStream ( bdfPtr->in );
			bdfPtr->fontFamilyName = number - linePtr->currentLineLength ;

		} else if ( (tempLen == 9) &&
					(CLIENT_STRNCMP ("COPYRIGHT", (const char *)linePtr->lineDataPtr, 9) == 0)) {
			number = Tell_InputStream ( bdfPtr->in );
			bdfPtr->copyrightNotice = number - linePtr->currentLineLength ;

		} else if ( (tempLen == 7) &&
					(CLIENT_STRNCMP ("VERSION", (const char *)linePtr->lineDataPtr, 7) == 0)) {
			number = Tell_InputStream ( bdfPtr->in );
			bdfPtr->fontVersionString = number - linePtr->currentLineLength ;

		} else if ( (tempLen == 6) &&
					(CLIENT_STRNCMP ("VENDOR", (const char *)linePtr->lineDataPtr, 6) == 0)) {
			number = Tell_InputStream ( bdfPtr->in );
			bdfPtr->fontTradeMark = number - linePtr->currentLineLength ;

		} else if ( (tempLen == 11) &&
					(CLIENT_STRNCMP ("WEIGHT_NAME", (const char *)linePtr->lineDataPtr, 11) == 0)) {
			number = Tell_InputStream ( bdfPtr->in );
			bdfPtr->fontSubfamilyName = number - linePtr->currentLineLength ;

		} else if ( (tempLen == 9) &&
					(CLIENT_STRNCMP ("FACE_NAME", (const char *)linePtr->lineDataPtr, 9) == 0)) {
			number = Tell_InputStream ( bdfPtr->in );
			bdfPtr->fullFontName = number - linePtr->currentLineLength ;

		} else if ( (tempLen == 9) &&
					(CLIENT_STRNCMP ("FONT_POST_SCRIPT_NAME", (const char *)linePtr->lineDataPtr, 9) == 0)) {
			number = Tell_InputStream ( bdfPtr->in );
			bdfPtr->fontPostscriptName = number - linePtr->currentLineLength ;

		} else if ( (tempLen == 14) &&
					(CLIENT_STRNCMP ("UNIQUE_FONT_ID", (const char *)linePtr->lineDataPtr, 14) == 0)) {
			number = Tell_InputStream ( bdfPtr->in );
			bdfPtr->uniqueFontIdentifier = number - linePtr->currentLineLength ;
		}
#endif 
#ifdef ENABLE_EXTENDED_BDF
		else if ( (tempLen == 10) &&
			(CLIENT_STRNCMP( (const char *)linePtr->lineDataPtr, "GSUB_START", 10) == 0 ) ) {

				BDFOTF_MEMORY();
				getNum ( linePtr, &tempLen1, &tempLen );
				bdfPtr->bdfOTFObj->gsubLength = (uint16)aToi( linePtr, tempLen1);

				bdfPtr->bdfOTFObj->gsubOffset = Tell_InputStream( bdfPtr->in );
				getLine ( bdfPtr, linePtr );

		} else if ( (tempLen == 10) &&
			(CLIENT_STRNCMP( (const char *)linePtr->lineDataPtr, "GPOS_START", 10) == 0 ) ) {

				BDFOTF_MEMORY();
				getNum ( linePtr, &tempLen1, &tempLen );
				bdfPtr->bdfOTFObj->gposLength = (uint16)aToi( linePtr, tempLen1);

				bdfPtr->bdfOTFObj->gposOffset = Tell_InputStream( bdfPtr->in );
				getLine ( bdfPtr, linePtr );
		}else if ( (tempLen == 10) &&
			(CLIENT_STRNCMP( (const char *)linePtr->lineDataPtr, "GDEF_START", 10) == 0 ) ) {

				BDFOTF_MEMORY();
				getNum ( linePtr, &tempLen1, &tempLen );
				bdfPtr->bdfOTFObj->gdefLength = (uint16)aToi( linePtr, tempLen1);

				bdfPtr->bdfOTFObj->gdefOffset = Tell_InputStream( bdfPtr->in );
				getLine ( bdfPtr, linePtr );

		} 
#endif 
	}

#ifdef ENABLE_FONT_STRING
	if (bdfPtr->fontPostscriptName == 0 ) {
		
		bdfPtr->fontPostscriptName = bdfPtr->fullFontName;
	}
#endif 

	if ( temp == 0 ) {
		
		tsi_DeAllocMem ( bdfPtr->mem, sdwidthPtr);
		bdfPtr->sdwidths = NULL;
	} else {
		bdfPtr->sdwidths = sdwidthPtr;
	}
}


static void getNum ( lineStats *linePtr, uint32 *tempLen1, uint32 *tempLen )
{
	uint32 offset, offset1;
	offset = *tempLen;
	offset1 = *tempLen1;

	
	while ( (offset < linePtr->currentLineLength) &&
			(linePtr->lineDataPtr [offset] == ' ')) {
		offset += 1;
	}
	*tempLen1 = offset;

	
	while ( (offset < linePtr->currentLineLength) &&
			(linePtr->lineDataPtr [offset] != ' ')) {
		offset += 1;
	}
	*tempLen = offset;
}



static int32 aToi ( lineStats *linePtr, uint32 initialOffset )
{
	register int32 num = 0;
	register uint8 c;

	uint8 *aData = (uint8*)&(linePtr->lineDataPtr [ initialOffset ]);
	c = *aData;

	if ( c == '-' ) {
		aData++;
		initialOffset++;
	}
	while ( (*aData >= '0') &&
			(*aData <= '9') &&
			(initialOffset < linePtr->currentLineLength)) {
		num *= 10;
		num = (num + *aData - '0');
		aData++;
		initialOffset++;
	}
	return (c == '-' ? -num: num);
}



static int getHexIndex (char charValue)
{
	int i = 0;

	if ( (charValue >= '0') &&
		 (charValue <= '9') ) {
		i = charValue - '0';
	} else if ( (charValue >= 'A') &&
				(charValue <= 'Z') ) {
		i = 10 + charValue - 'A';
	} else if ( (charValue >= 'a') &&
				(charValue <= 'z') ) {
		i = 10 + charValue - 'a';
	} else {
		i = -1;
	}

	return i;
}


static int32 isHex (uint8 *adobeName, int32 i)
{
	int32 jS,jE,j;

	if( i > 6)	
		return 0;

	if(((adobeName [0] == '0') && (adobeName [1] == 'x')) ||
		(((adobeName [0] == 'U') || (adobeName [0] == 'u')) && (adobeName [1] == '+'))) {
		if ( adobeName [6] != '\0' ) {
			return 0;
		}
		jS = 2; jE = 6;

	} else if((adobeName [0] == 'U') ||
			  (adobeName [0] == 'u')) {
		if ( adobeName [5] != '\0' ) {
			return 0;
		}
		jS = 1; jE = 5;

	} else {
		if ( adobeName [4] != '\0' ) {
			return 0;
		}
		jS = 0,jE = 4;
	}

	for ( j = jS;j < jE;j++ ) {
		if ((adobeName [j] < '0')   ||
			((adobeName [j] > '9') && (adobeName [j] < 'A')) ||
			((adobeName [j] > 'F') && (adobeName [j] < 'a')) ||
			(adobeName [j] > 'f')) {
			return 0;
		}
	}

	return jS;

}


bdfClass *tsi_NewBDFClass( tsiMemObject *mem, InputStream *in, int32 fontNum )
{
	bdfClass *bdfPtr;
	lineStats linePtr;
	uint32 offset, offset1, startOffset, startLineLength, encodingEndOffset, count, stringLen = 8;
	int32 number ;
	uint8 *adobeName;
	bdfUnicodeOffset *tempbdfPtr;
	uint8 ch = '\0' ;

	bdfPtr = ( bdfClass* )tsi_AllocMem ( mem, sizeof( bdfClass ));

	bdfPtr->mem = mem;
	bdfPtr->in = in;
	bdfPtr->fontNum = fontNum;	

#ifdef ENABLE_FONT_STRING
	bdfPtr->copyrightNotice = 0;
	bdfPtr->fontFamilyName = 0;
	bdfPtr->fontSubfamilyName = 0;
	bdfPtr->uniqueFontIdentifier = 0;
	bdfPtr->fullFontName = 0;
	bdfPtr->fontVersionString = 0;
	bdfPtr->fontPostscriptName = 0;
	bdfPtr->fontTradeMark = 0;
#endif 
    
	bdfPtr->underLinePos = 0;
	bdfPtr->underLineThickness = 0;

	bdfPtr->requestedBitDepth = 0;

	linePtr.lineDataPtr = ( int8* )tsi_AllocMem( mem , 9);
	bdfPtr->linePtr = (int8*)linePtr.lineDataPtr;
	linePtr.length = 9;
	linePtr.currentLineLength = 0;

#ifdef ENABLE_EXTENDED_BDF
	bdfPtr->bdfOTFObj = NULL;
#endif 

	
	Seek_InputStream ( bdfPtr->in, 0 );
	bdfTokens ( bdfPtr, &linePtr);

	
	
	CLIENT_ASSERT(bdfPtr->numGlyf != 0);
	
	bdfPtr->numGlyf++;
	bdfPtr->ptr = tempbdfPtr = (bdfUnicodeOffset *)tsi_AllocMem ( mem, bdfPtr->numGlyf*sizeof(bdfUnicodeOffset));
	adobeName = (uint8*)tsi_AllocMem ( mem, stringLen);

	for ( count = 0; count < bdfPtr->numGlyf  ;count++ ) {

		do {
			startOffset = Tell_InputStream( in );
			getLine ( bdfPtr, &linePtr );
		} while ( (linePtr.tokenLen != 9) || (( CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "STARTCHAR", 9) != 0) )) ;

		startOffset  = startOffset + linePtr.tokenLen;
		startLineLength = startOffset + (linePtr.currentLineLength - linePtr.tokenLen);

		getLine ( bdfPtr, &linePtr );
		offset = linePtr.tokenLen;
		getNum( &linePtr, &offset1, &offset);
		number = aToi ( &linePtr, offset1 );

		encodingEndOffset = Tell_InputStream( in );

		if( number >= 0 ) {
		
			if ((number >= 32) &&
				(number <= 251) ) {
				
			}
			tempbdfPtr->uniCode = (uint16)number;
		} else {
		

			if ( offset < linePtr.currentLineLength ) {
				
				getNum( &linePtr, &offset1, &offset);
				number = aToi ( &linePtr, offset1 );
				tempbdfPtr->uniCode = (uint16)number;
			} else {
			
				uint16 adobeCode, ISOCode, tableIdx;
				Seek_InputStream ( in, startOffset);

				do {
					ch = ReadUnsignedByteMacro( in );
					startOffset ++;
				} while ( ch == ' ' );

				startOffset --;

				if ( stringLen <= (startLineLength - startOffset) ) {
					adobeName = (uint8*)tsi_ReAllocMem ( mem, adobeName, (startLineLength - startOffset)+1);
					stringLen = (startLineLength - startOffset)+1;
				}

				adobeName [0] = ch;
				ReadSegment ( in, &adobeName[1],((startLineLength - startOffset) - 1));
				adobeName [(startLineLength - startOffset)] = '\0';

				number = isHex (adobeName, (startLineLength - startOffset)); 

				if (number == 0) {
					tsi_PSNameToAppleCode( adobeName, &adobeCode, &ISOCode, &tableIdx );
					

					tempbdfPtr->uniCode = adobeCode;
				} else {
					
					uint32 j = number;
					number = 0;

					for (; j < (startLineLength - startOffset); j++)
					{
						
						number = (uint16)((number << 4) | getHexIndex(adobeName[j]));

					}
					tempbdfPtr->uniCode = (uint16)number;
				}
			}
		}
		tempbdfPtr->offset = encodingEndOffset;

		
		if (count == 0)
		{
		uint16 tmp_uni;
		uint32 tmp_offset;

			tmp_uni = tempbdfPtr->uniCode;
			tmp_offset = tempbdfPtr->offset;
			tempbdfPtr++;
			count++;
			tempbdfPtr->uniCode = tmp_uni;
			tempbdfPtr->offset = tmp_offset;
		}

		tempbdfPtr++;
	}

	bdfPtr->firstCharCode = bdfPtr->ptr->uniCode;
	tempbdfPtr--;
	bdfPtr->lastCharCode = tempbdfPtr->uniCode;

	tsi_DeAllocMem(mem, adobeName);

	bdfPtr->linePtr = (int8*)linePtr.lineDataPtr;
	bdfPtr->length = linePtr.length;

	return bdfPtr;
}


int tsi_BDFGetSbits ( void *p, int32 aCode, uint8 greyScaleLevel, uint16 cmd
#ifdef ENABLE_SBITS_TRANSFORM
					 , int8 xFracPenDelta, int8 yFracPenDelta
#endif 
					 )
{
	T2K* scaler = (T2K*)p;
	int32 number;
	uint32 tempLen, tempLen1, count;
	bdfClass *bdfPtr = scaler->font->bdf;
	lineStats linePtr ;
	int32 i = 0;
	register uint8 *baseAddr;
	int scaleTheBit = false;
	register uint32 N = 0;
#ifdef ENABLE_SBIT
	sbitGlypInfoData gInfo ;
#endif 
	int32 sWidth0_1 = 0, sWidth0_2 = 0;
	int32 dWidth0_1 = 0, dWidth0_2 = 0;
	int32 sWidth1_1 = 0, sWidth1_2 = 0;
	int32 dWidth1_1 = 0, dWidth1_2 = 0;
	int32 leftCornerX = 0, leftCornerY = 0 ;
	int32 vectorX = 0, vectorY = 0 ;

#ifdef ENABLE_SBITS_TRANSFORM
	T2K_TRANS_MATRIX sBitstrans;
	sBitstrans.t00 = scaler->t00;
	sBitstrans.t01 = scaler->t01;
	sBitstrans.t10 = scaler->t10;
	sBitstrans.t11 = scaler->t11;
#endif 

	
	scaler->baseARGB = NULL;
	scaler->baseAddr = NULL;
	scaler->rowBytes = 0;
	scaler->width = 0;
	scaler->height = 0;

	if ( bdfPtr->metricsSet != 1 ) {
		
		
		scaler->horizontalMetricsAreValid	= true;
		scaler->fLeft26Dot6					= 0;
		scaler->fTop26Dot6					= 0;
		scaler->xAdvanceWidth16Dot16		= 0;
		scaler->xLinearAdvanceWidth16Dot16	= 0;
		scaler->yAdvanceWidth16Dot16		= 0;
		scaler->yLinearAdvanceWidth16Dot16	= 0;
	}

	if ( bdfPtr->metricsSet != 0) {
		
		
		scaler->verticalMetricsAreValid			= true;
		scaler->vert_fLeft26Dot6				= 0;
		scaler->vert_fTop26Dot6					= 0;
		scaler->vert_xAdvanceWidth16Dot16 		= 0;
		scaler->vert_yAdvanceWidth16Dot16		= 0;
		scaler->vert_yLinearAdvanceWidth16Dot16	= 0;
	}


	if ( bdfPtr->bits < 8 )
	{
		if (greyScaleLevel == 0)
			scaler->bitDepth = 1;
		else
			if (scaler->bitRange255)
				scaler->bitDepth = 8;
			else
				scaler->bitDepth = 7;
	} else {
		scaler->bitDepth = (uint8)bdfPtr->bits;
	}

	if ( (bdfPtr->requestedBitDepth != bdfPtr->bits)
#ifdef ENABLE_SBITS_TRANSFORM

#ifdef ENABLE_EXTENDED_LCD_OPTION
		
		|| ((bdfPtr->bits > 8) && ((cmd & (EXT_HOR_RGB | EXT_HOR_BGR | EXT_VER_RGB | EXT_VER_BGR)) != 0))
#endif 

#else
		
		|| (!scaler->is_Identity)
		
		|| ((bdfPtr->bits > 8) && ((scaler->xPixelsPerEm != bdfPtr->newPpemX) || (scaler->yPixelsPerEm != bdfPtr->newPpemY)))
#endif 
		  ) {
		
#ifdef ENABLE_COMMON_DEFGLYPH
			if( scaler->theCache != NULL ) {
				scaler->glyphIndex = 0;
				scaler->defGlyfFoundInCache = (void*)scaler->searchDefGlyf((void*)scaler->theCache, cmd);
			}
#endif
		return 1;
	}

	if ( bdfPtr->sdwidths != NULL ) {
		
		if ( bdfPtr->metricsSet != 1 ) {
			sWidth0_1 = bdfPtr->sdwidths->sWidth0_1;
			sWidth0_2 = bdfPtr->sdwidths->sWidth0_2;
			dWidth0_1 = bdfPtr->sdwidths->dWidth0_1;
			dWidth0_2 = bdfPtr->sdwidths->dWidth0_2;
		}
		if ( bdfPtr->metricsSet != 0 ) {
			sWidth1_1 = bdfPtr->sdwidths->sWidth1_1;
			sWidth1_2 = bdfPtr->sdwidths->sWidth1_2;
			dWidth1_1 = bdfPtr->sdwidths->dWidth1_1;
			dWidth1_2 = bdfPtr->sdwidths->dWidth1_2;
		}
		if (bdfPtr->sdwidths->vVector != NULL ) {
			vectorX = bdfPtr->sdwidths->vVector->vVectorx;
			vectorY = bdfPtr->sdwidths->vVector->vVectory;
		}
	}

	linePtr.lineDataPtr = bdfPtr->linePtr;
	linePtr.length = bdfPtr->length;

	if (cmd & T2K_CODE_IS_GINDEX) {
		CLIENT_ASSERT(aCode < scaler->font->numGlyphs);
		i = (int32)aCode;
	} else {
		i = (int32)tsi_BDFGetGlyphIndex (bdfPtr, (uint16)aCode );
#ifdef ENABLE_COMMON_DEFGLYPH
			if(!(i) && (scaler->theCache != NULL)) {
				scaler->defGlyfFoundInCache = (void*)scaler->searchDefGlyf((void*)scaler->theCache, cmd);
				if(scaler->defGlyfFoundInCache != NULL) {
					
					scaler->glyphIndex = (uint16)i;
					return 1;
				}
			}
#endif
	}
	
	scaler->glyphIndex = (uint16)i;

	Seek_InputStream ( bdfPtr->in, (bdfPtr->ptr + i)->offset );

	do {
		getLine ( bdfPtr, &linePtr );
		tempLen = linePtr.tokenLen;

		if ((bdfPtr->metricsSet != 1) &&
			(tempLen == 6) &&
			(CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "SWIDTH", 6) == 0) ) {
			count = 0;
			
			while ( tempLen < linePtr.currentLineLength ) {
				getNum ( &linePtr, &tempLen1, &tempLen);

				
				number = aToi( &linePtr, tempLen1 );

				switch (count) {
				case 0 : sWidth0_1 = number;
					break;
				case 1 : sWidth0_2 = number;
					break;
				}
				count++;
			}

		} else if ( (bdfPtr->metricsSet != 0) &&
					(tempLen == 7) &&
					(CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "SWIDTH1", 7) == 0 ) ) {
			count = 0;
			
			while ( tempLen < linePtr.currentLineLength ) {
				getNum ( &linePtr, &tempLen1, &tempLen);

				
				number = aToi( &linePtr, tempLen1 );

				switch (count) {
				case 0 : sWidth1_1 = number;
					break;
				case 1 : sWidth1_2 = number;
					break;
				}
				count++;
			}

		} else if ( (bdfPtr->metricsSet != 1) &&
					(tempLen == 6) &&
					(CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "DWIDTH", 6) == 0 ) ) {
			count = 0;
			
			while ( tempLen < linePtr.currentLineLength ) {
				getNum ( &linePtr, &tempLen1, &tempLen);

				
				number = aToi( &linePtr, tempLen1 );

				switch (count) {
				case 0 : dWidth0_1 = number;
					break;
				case 1 : dWidth0_2 = number;
					break;
				}
				count++;
			}

		} else if ( (bdfPtr->metricsSet != 0) &&
					(tempLen == 7) &&
					(CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "DWIDTH1", 7) == 0 )) {
			count = 0;
			
			while ( tempLen < linePtr.currentLineLength ) {
				getNum ( &linePtr, &tempLen1, &tempLen);

				
				number = aToi( &linePtr, tempLen1 );

				switch (count) {
				case 0 : dWidth1_1 = number;
					break;
				case 1 : dWidth1_2 = number;
					break;
				}
				count++;
			}

		} else if ( (tempLen == 3) &&
					(CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "BBX", 3) == 0 ) ) {
			count = 0;
			
			while ( tempLen < linePtr.currentLineLength ) {
				getNum ( &linePtr, &tempLen1, &tempLen);

				
				number = aToi( &linePtr, tempLen1 );

				switch (count) {
				case 0 : scaler->width = number;
					break;
				case 1 : scaler->height = number;
					break;
				case 2: leftCornerX = number;
					break;
				case 3: leftCornerY = number;
					break;
				}
				count++;
			}

		} else if ( (tempLen == 4) &&
					(CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "VVECTOR", 4) == 0 ) ) {
			count = 0;
			
			while ( tempLen < linePtr.currentLineLength ) {
				getNum ( &linePtr, &tempLen1, &tempLen);

				
				number = aToi( &linePtr, tempLen1 );

				switch (count) { 
				case 0 :  vectorX = number;
					break;
				case 1 : vectorY = number;
					break;
				}
				count++;
			}
		}
		} while ( (tempLen != 6) ||
				  ((CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "BITMAP", tempLen) != 0) ));


		if ((scaler->width != 0) &&
			(scaler->height != 0)) {
			

			if (
#ifdef ENABLE_EXTENDED_LCD_OPTION
				((cmd & (EXT_HOR_RGB | EXT_HOR_BGR | EXT_VER_RGB | EXT_VER_BGR)) != 0) ||
#endif
				(((scaler->xPixelsPerEm != bdfPtr->newPpemX) ||
				 (scaler->yPixelsPerEm != bdfPtr->newPpemY))
#if defined(ENABLE_SBITS_TRANSFORM)
				|| !scaler->is_Identity
#else
				&& scaler->is_Identity
				&& (bdfPtr->bits <= 8)
#endif
				)) {
				
				scaleTheBit = true;
			}

			if ( ( bdfPtr->bits <= 8 ) && (greyScaleLevel == BLACK_AND_WHITE_BITMAP)  ) {
#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
				scaler->rowBytes = (uint32)(((scaler->width + 31) >> 5) << 2 );
#else
				scaler->rowBytes = ((scaler->width + 7) >> 3);
#endif 
				N =  scaler->rowBytes * scaler->height * sizeof( uint8 );
			} else if ( ( bdfPtr->bits <= 8 ) && (greyScaleLevel != BLACK_AND_WHITE_BITMAP) ) {

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
				scaler->rowBytes = (uint32)((scaler->width + 3) & ~0x03);
#else
				scaler->rowBytes = (uint32)scaler->width;
#endif 
				N = scaler->rowBytes * scaler->height * sizeof( uint8 );
			} else {

#ifdef MAKE_SC_ROWBYTES_A_4BYTE_MULTIPLE
				scaler->rowBytes = (uint32)((scaler->width + 3) & ~0x03);
#else
				scaler->rowBytes = (uint32)scaler->width;
#endif 
				N = scaler->rowBytes * scaler->height * sizeof (uint32);
			}

			
			baseAddr = NULL;
			scaler->internal_baseAddr = false;
			if ( !(cmd & T2K_SKIP_SCAN_BM) ) {

				if ((scaler->GetCacheMemory != NULL) &&
					 scaler->okForBitCreationToTalkToCache &&
					!scaleTheBit) {
					baseAddr = (uint8*) scaler->GetCacheMemory ( scaler->theCache, N  );

					if ( bdfPtr->bits <= 8 ) {
						scaler->baseAddr = baseAddr;
					} else {
						scaler->baseARGB = (uint32*)baseAddr ;
					}
				}

				if ( baseAddr == NULL ) {
					baseAddr = (uint8*) tsi_AllocMem( scaler->mem, N );

					if ( bdfPtr->bits <= 8 ) {
						scaler->internal_baseAddr = true;
						scaler->baseAddr = baseAddr;
					} else {
						scaler->internal_baseARGB = true;
						scaler->baseARGB = (uint32*)baseAddr ;
					}
				}

				CLIENT_MEMSET(baseAddr, 0, N);

				if ((bdfPtr->bits <= 8) &&
					(greyScaleLevel == BLACK_AND_WHITE_BITMAP) ) {
					tempLen  = 0;

					if (bdfPtr->bits == 0) {
						for( i = 0; i < scaler->height; i++  ) {
							getLine ( bdfPtr, &linePtr );
							count = 0 ;
							tempLen1 = 0;

							while ( (count < linePtr.currentLineLength) &&
									(tempLen1 < (uint32)scaler->width) ){
								number = (uint16)getHexIndex (linePtr.lineDataPtr[count]);
								baseAddr[tempLen] = (uint8) number;
								baseAddr[tempLen] <<= 4;

								count++;
								tempLen1 += 4;

								if ((count < linePtr.currentLineLength) &&
									(tempLen1 < (uint32)scaler->width )){
								

									number = (uint16)getHexIndex (linePtr.lineDataPtr[count]);
									baseAddr[tempLen] |= (uint8)number;
									count++;
								}

								tempLen ++;
								tempLen1 += 4;
							}

							

							if ( scaler->width > (int32)tempLen1 ) {
								tempLen += ((scaler->width - tempLen1 + 7) >> 3) ;
							}
						}
					} else if ( bdfPtr->bits == 2 ) {
						
						uint32 bitPos, wid ;

						for( i = 0; i < scaler->height; i++  ) {
							getLine ( bdfPtr, &linePtr );
							count = 0 ;	bitPos = 0; wid = 0;

							while ( (wid < (uint32)scaler->width) &&
									(count < linePtr.currentLineLength) ) {
							
								number = (uint16)getHexIndex (linePtr.lineDataPtr[count]);

								if ( ((number >> 2) & 0x3) > 1 ) {
									baseAddr[(bitPos >> 3) ] |= (0x80 >> (bitPos&7) );
								}

								bitPos++;wid++;
								if( wid == (uint32)scaler->width ) {
									break;
								}

								if ( (number & 0x3) > 1) {
									baseAddr[(bitPos >> 3)] |= (0x80 >> (bitPos&7) );
								}
								bitPos++;wid++;
								count++;
							}

							baseAddr += scaler->rowBytes;
						}
					} else if ( bdfPtr->bits == 4 ) {
						
						for( i = 0; i < scaler->height; i++  ) {
							getLine ( bdfPtr, &linePtr );
							for( count = 0; (count < (uint32)scaler->width) &&
											( count < linePtr.currentLineLength ) ;count++ ) {
								number = (uint16)getHexIndex (linePtr.lineDataPtr[count]);

								if( number > 7 ) {
									baseAddr[(count >> 3) ] |= (0x80 >> (count&7) );
								}
							}
							baseAddr += scaler->rowBytes;
						}

					} else if ( bdfPtr->bits == 8 ) {
						
						uint8 data;

						for( i = 0; i < scaler->height; i++  ) {
							getLine ( bdfPtr, &linePtr );
							tempLen = 0;

							for ( count = 0; (count < (uint32)scaler->width) &&
											 (tempLen < linePtr.currentLineLength ); count++ ) {

								data = (uint8)getHexIndex (linePtr.lineDataPtr[tempLen]);
								data <<= 4;
								tempLen++;

								if ( tempLen < linePtr.currentLineLength ) {
									data |= (uint8)getHexIndex (linePtr.lineDataPtr[tempLen]);
									tempLen++;
								}

								if ( data > 127 ) {
									baseAddr [count >> 3] |= (0x80 >> (count&7) );
								}
							}
							baseAddr += scaler->rowBytes;
						}
					}
			} else if ( (bdfPtr->bits <= 8) &&
						(greyScaleLevel != BLACK_AND_WHITE_BITMAP)) {
				
				int32 x;
				uint8 myBlackValue;
				tempLen = 0;

				if ( bdfPtr->bits == 0 ) {
					
					int32 numCount = 0,loop = 0;

					myBlackValue = (uint8)(( scaler->bitRange255 == 1) ? 255 : 126);

					
					if ( scaler->width & 3 ) {
						number = (scaler->width >> 2) + 1;
					} else {
						number = scaler->width >> 2;
					}
					x = 0;
					for (i = 0;i < scaler->height;i++) {
						getLine ( bdfPtr, &linePtr );
						numCount = 0;x = 0;
						while ( (numCount < number) &&
								(numCount < (int32)linePtr.currentLineLength) ) {
							loop = 0;
							tempLen = (int16)getHexIndex(linePtr.lineDataPtr[numCount]);
							while ((loop < 4) && (x < scaler->width)) {
								if(tempLen & (8>>(loop&7))) {
									baseAddr[x] = myBlackValue;
								}
								x++;
								loop++;
							}
							numCount++;
						}
						baseAddr += scaler->rowBytes;
					}
				} else if ( bdfPtr->bits == 2 ) {
					
					int32 tempVar ;

					myBlackValue = 42;
					if ( scaler->bitRange255 == 1)
						myBlackValue = 85;

					if( scaler->width & 1) {
						
						number = (int32)(scaler->width - 1);
					} else { 
						number = (int32)scaler->width;
					}

					for ( i = 0; i < scaler->height; i++ ) {
						getLine ( bdfPtr, &linePtr );

						for ( x = 0,tempVar = 0; (x < number) &&
												 (tempVar < (int32)linePtr.currentLineLength);
												 x++,tempVar++ ) {

							tempLen  = (int16)getHexIndex(linePtr.lineDataPtr[tempVar]);
							baseAddr[ x ] = (uint8)(myBlackValue * ((tempLen >> 2) & 0x3 ));
							baseAddr[ ++x ] = (uint8)(myBlackValue * ((tempLen ) & 0x3 ));
						}

						if ((number < scaler->width) &&
							(tempVar < (int32)linePtr.currentLineLength) ) {
							tempLen  = (int16)getHexIndex(linePtr.lineDataPtr[tempVar]);
							baseAddr[ x ] = (uint8)(myBlackValue * ((tempLen >> 2) & 0x3 ));
						}

						baseAddr += scaler->rowBytes;	
					}
				} else if ( bdfPtr->bits == 4 ) {
					

					myBlackValue = 8;

					if ( scaler->bitRange255 == 1) {
						myBlackValue = 17;

						for( i = 0; i < scaler->height; i++  ) {
							getLine ( bdfPtr, &linePtr );
							for( count = 0; (count < (uint32)scaler->width) &&
											(count < linePtr.currentLineLength);count++ ) {

								number = (uint16)getHexIndex (linePtr.lineDataPtr[count]);
								baseAddr[count] = (uint8)(myBlackValue * number);
							}

							baseAddr += scaler->rowBytes;	
						}
					} else {
					

						for( i = 0; i < scaler->height; i++  ) {
							getLine ( bdfPtr, &linePtr );
							for( count = 0; (count < (uint32)scaler->width) &&
											(count < linePtr.currentLineLength);count++ ) {

								number = (uint16)getHexIndex (linePtr.lineDataPtr[count]);

								if (number == 0 )
									baseAddr[count] = 0;
								else
									baseAddr[count] = (uint8)(	  ((number + 1) * (127 >> 4)) +
																((((number + 1) * (127 - ((127 >> 4) << 4))) >> 4) - 1));
							}
							baseAddr += scaler->rowBytes;	
						}
					}

				} else if ( bdfPtr->bits == 8 ) {
					
					

					CLIENT_ASSERT ( scaler->bitRange255 == 1);

					for( i = 0; i < scaler->height; i++  ) {
						getLine ( bdfPtr, &linePtr );
						tempLen = 0;

						for ( count = 0; (count < (uint32)(scaler->width)) &&
										 (tempLen < linePtr.currentLineLength);count++ ) {

							number = (uint16)getHexIndex (linePtr.lineDataPtr[tempLen]);
							baseAddr [count] = (uint8)number;
							baseAddr [count] <<= 4;
							tempLen++;

							if ( tempLen < linePtr.currentLineLength) {
								number = (uint16)getHexIndex (linePtr.lineDataPtr[tempLen]);
								baseAddr [count] |= (uint8)number;
								tempLen++;
							}
						}
						baseAddr += scaler->rowBytes;
					}
				}

	} else if ( bdfPtr->bits > 8 ) {
		uint32 ch,j;
		uint8 ch1;
		uint32 *bptr;
		tempLen = 0;

		
		scaler->rowBytes = scaler->width * 4;

		bptr = scaler->baseARGB;
		for( i = 0; i < scaler->height; i++  ) {
			ch1 = 0;
			for ( j = 0; j < (uint32)scaler->width ; j++) {
				if ((ch1 != 0xd) &&
					(ch1 != 0xa)) {
					for ( tempLen = 0; tempLen < 8 ; tempLen++ ) {
						
						ch1 = ReadUnsignedByteMacro ( bdfPtr->in );
						if ((ch1 != 0xd) &&
							(ch1 != 0xa)) {
							
							ch = (uint16)getHexIndex ((uint8)ch1 );
							*bptr |= (ch << (((7 - tempLen ) << 2)));
						} else {
							ch1 = 0xd; 
							break;
						}
					}
				}

				if ( ch1 == 0xd  ) {
					
					bptr += (scaler->width - j);
					break;
				} else {
					bptr++;
				}
			}

			if ( ch1 != 0xd  ) {
				
				ch = (uint32)ReadUnsignedByteMacro ( bdfPtr->in );
				while ( (ch != 0xd) &&
						(ch != 0xa)) {
					ch = (uint32)ReadUnsignedByteMacro ( bdfPtr->in );
				}
			}

			
			number = Tell_InputStream( bdfPtr->in );

			for (;;) {
				ch = (uint32)ReadUnsignedByteMacro ( bdfPtr->in );
				if ((ch != 0xd) &&
					(ch != 0xa)) {
					Seek_InputStream ( bdfPtr->in, number);
					break;
				}
				number++;
			}
		}
	}
	}

}
	
	

	if ( bdfPtr->metricsSet != 1 ) {
		
		scaler->horizontalMetricsAreValid	= true;
		
		scaler->fLeft26Dot6 = leftCornerX << 6;
		
		scaler->fTop26Dot6 = ( leftCornerY + scaler->height ) << 6;
		
		scaler->xAdvanceWidth16Dot16 = dWidth0_1 << 16;
		scaler->xLinearAdvanceWidth16Dot16 = dWidth0_1 << 16;
		scaler->yAdvanceWidth16Dot16 = scaler->yLinearAdvanceWidth16Dot16 = dWidth0_2 << 16;
	}

	if ( bdfPtr->metricsSet != 0) {
		
		
		scaler->verticalMetricsAreValid			= true;
		scaler->vert_fLeft26Dot6				= (leftCornerY + scaler->height -  vectorY) << 6;
		scaler->vert_fTop26Dot6					= (leftCornerX - vectorX) << 6 ;
		scaler->vert_xAdvanceWidth16Dot16		= (dWidth1_1 << 16);
		scaler->vert_yAdvanceWidth16Dot16		= (dWidth1_2 << 16);
		scaler->vert_yLinearAdvanceWidth16Dot16	= (dWidth1_2 << 16);
	}

#ifdef ENABLE_SBIT
	if ( scaleTheBit ) {
#ifdef ENABLE_SBITS_TRANSFORM
		F16Dot16 tmp;
#endif 

		gInfo.ppemX = (uint16)scaler->xPixelsPerEm;
		gInfo.ppemY = (uint16)scaler->yPixelsPerEm;
		gInfo.substitutePpemX = (int16)bdfPtr->newPpemX;
		gInfo.substitutePpemY = (int16)bdfPtr->newPpemY;
		if ( bdfPtr->bits > 8 )
		{
			gInfo.bitDepth = (uint8) bdfPtr->bits;
		}
		else
		{
			gInfo.bitDepth = scaler->bitDepth;
		}

		if( gInfo.bitDepth > 8 )
			gInfo.baseAddr = (uint8*) scaler->baseARGB;
		else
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

		
		if ( bdfPtr->metricsSet != 1 ) {
			gInfo.bigM.horiBearingY = (int16)(scaler->fTop26Dot6 >> 6);
			gInfo.bigM.horiBearingX = (int16)(scaler->fLeft26Dot6 >> 6); 
			gInfo.bigM.horiAdvance = (uint16)(scaler->xAdvanceWidth16Dot16 >> 16);
		}

		
		if ( bdfPtr->metricsSet != 0 ) {
			gInfo.bigM.vertBearingY = (int16)(scaler->vert_fTop26Dot6);
			gInfo.bigM.vertBearingX = (int16)(scaler->vert_fLeft26Dot6);
			gInfo.bigM.vertAdvance = (uint16)(scaler->yAdvanceWidth16Dot16 >> 16);
		}

#ifdef ENABLE_SBITS_TRANSFORM
		tmp = util_FixDiv( gInfo.ppemX << 16, gInfo.substitutePpemX <<16 );
		sBitstrans.t00 = util_FixMul(scaler->t00,tmp);
		sBitstrans.t10 = util_FixMul(scaler->t10,tmp);

		tmp = util_FixDiv( gInfo.ppemY << 16, gInfo.substitutePpemY <<16 );
		sBitstrans.t01 = util_FixMul(scaler->t01,tmp);
		sBitstrans.t11 = util_FixMul(scaler->t11,tmp);
#endif 

		if (  gInfo.baseAddr )
#ifdef ENABLE_SBITS_TRANSFORM
			transformSbits( scaler->mem, &gInfo, xFracPenDelta, yFracPenDelta, &sBitstrans, greyScaleLevel, cmd );
#else
			ScaleBits( scaler->mem, &gInfo, greyScaleLevel, cmd );
#endif 

		{ 
			uint8 **pBase; 
			int *internal_base; 

			if( gInfo.bitDepth <= 8 )
			{
				pBase = &(scaler->baseAddr);
				internal_base = &(scaler->internal_baseAddr);
			}
			else
			{
				pBase = (uint8**)((void *) &(scaler->baseARGB));
				internal_base = &(scaler->internal_baseARGB);
			} 

			*pBase = gInfo.baseAddr; 
		if (gInfo.baseAddr) {
				gInfo.baseAddr = NULL;
				*internal_base = true;
		} else {
				*internal_base = false;
			} 

		
		if (((cmd & T2K_SKIP_SCAN_BM) == 0) &&			
			*internal_base &&							
			scaler->okForBitCreationToTalkToCache)		
		{
				uint8 *sBase; 
				uint8 *tBase; 

				sBase = *pBase;
				tBase = (uint8 *)scaler->GetCacheMemory(scaler->theCache, gInfo.N);

				if (tBase != NULL)
			{
				N = gInfo.N;
				for (i = 0; i < (int32)N; i++)
				{
						tBase[i] = sBase[i];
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

		
		if ( bdfPtr->metricsSet != 1 ) {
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
		}

		
		if ( bdfPtr->metricsSet != 0 ) {
			scaler->verticalMetricsAreValid = true;
			scaler->vert_fLeft26Dot6				= gInfo.bigM.vertBearingX;
			scaler->vert_fLeft26Dot6 <<= 6;
			scaler->vert_fTop26Dot6					= gInfo.bigM.vertBearingY;
			scaler->vert_fTop26Dot6 <<= 6;
			scaler->vert_yAdvanceWidth16Dot16		= gInfo.bigM.vertAdvance;
			scaler->vert_yAdvanceWidth16Dot16 <<= 16;
			scaler->vert_yLinearAdvanceWidth16Dot16	= scaler->vert_yAdvanceWidth16Dot16;
			scaler->vert_xAdvanceWidth16Dot16 		= scaler->vert_xLinearAdvanceWidth16Dot16 = 0;
		}
	}
#endif 

	bdfPtr->linePtr =linePtr.lineDataPtr;
	return 1;

}

#ifdef ENABLE_FONT_STRING
uint8 *GetBdfNameProperty( bdfClass *bdfPtr, uint16 languageID, uint16 nameID )
{

	uint32 tempPos, currentPos, oldPos = Tell_InputStream( bdfPtr->in );
	uint8 *nameString = NULL;
	int8 ch;
	UNUSED( languageID );

	currentPos = 0;

	if ( nameID == 0 ) {
		currentPos = bdfPtr->copyrightNotice;
	} else if ( nameID == 1 ) {
		currentPos = bdfPtr->fontFamilyName;
	} else if ( nameID == 2 ) {
		currentPos = bdfPtr->fontSubfamilyName;
	} else if ( nameID == 3 ) {
		currentPos = bdfPtr->uniqueFontIdentifier;
	} else if ( nameID == 4 ) {
		currentPos = bdfPtr->fullFontName;
	} else if ( nameID == 5 ) {
		currentPos = bdfPtr->fontVersionString;
	} else if ( nameID == 6 ) {
		currentPos = bdfPtr->fontPostscriptName;
	} else if ( nameID == 7 ) {
		currentPos = bdfPtr->fontTradeMark;
	}

	if ( currentPos != 0 ) {

		Seek_InputStream ( bdfPtr->in, currentPos );

		
		while ( currentPos < bdfPtr->in->maxPos ) {
			ch = ReadUnsignedByteMacro ( bdfPtr->in );
			currentPos ++;

			if ( ch == '"') {
				break;
			}
		}

		tempPos = currentPos;

		
		while ( tempPos < bdfPtr->in->maxPos ) {
			ch = ReadUnsignedByteMacro ( bdfPtr->in );
			if ( ch == '"') {
				break;
			}
			tempPos ++;
		}

		
		Seek_InputStream ( bdfPtr->in, currentPos );

		
		nameString = (uint8*)tsi_AllocMem ( bdfPtr->mem, (tempPos - currentPos + 1) );

		
		ReadSegment ( bdfPtr->in, nameString, (tempPos - currentPos ));
		nameString[(tempPos - currentPos)] = '\0';

		
		Seek_InputStream ( bdfPtr->in, oldPos );
	}

	return nameString;

}
#endif 

uint16 tsi_BDFGetGlyphIndex ( bdfClass *bdfPtr, uint32 charCode )
{
	register int32 i;
	bdfUnicodeOffset *temp = bdfPtr->ptr;
	temp++;
	for ( i = 1;i < (int32)bdfPtr->numGlyf;i++) {
		if(charCode == temp->uniCode ) {
			return (uint16)i;
		}
		temp++;
	}

	
	return 0;

}

void tsi_DeleteBDFClass ( bdfClass *bdfPtr )
{
	if( bdfPtr != NULL) {
		if ( bdfPtr->sdwidths != NULL ) {
			tsi_DeAllocMem( bdfPtr->mem, bdfPtr->sdwidths);
		}

#ifdef ENABLE_EXTENDED_BDF
		if(bdfPtr->bdfOTFObj != NULL)
		{
			tsi_DeAllocMem(bdfPtr->mem, bdfPtr->bdfOTFObj);
		}
#endif 
		tsi_DeAllocMem( bdfPtr->mem, bdfPtr->ptr);
		tsi_DeAllocMem( bdfPtr->mem, bdfPtr->linePtr );
		tsi_DeAllocMem ( bdfPtr->mem, bdfPtr);
	}
}

void Bdf_GetFontWideMetrics( void *scaler, T2K_FontWideMetrics *hori, T2K_FontWideMetrics *vert )
{
	T2K *t = (T2K*)scaler;
	bdfClass *bdf = t->font->bdf;
	int32 newPpemX ;
	int32 newPpemY ;
	int32 xPointSize, yPointSize;
	int32 xResRatio = ((bdf->xres) << 16) / 72;
	int32 yResRatio = ((bdf->yres) << 16) / 72;

	xPointSize = (bdf->pointSize << 16);
	if (xPointSize < 0)
		xPointSize = -xPointSize;

	yPointSize = (bdf->pointSize << 16);
	if (yPointSize < 0)
		yPointSize = -yPointSize;

	newPpemX   = util_FixMul( xPointSize, xResRatio );
	newPpemY   = util_FixMul( yPointSize, yResRatio );

	
	newPpemX += 0x00008000; newPpemX >>= 16;
	newPpemY += 0x00008000; newPpemY >>= 16;

	bdf->newPpemX = newPpemX;
	bdf->newPpemY = newPpemY;

	hori->underlinePosition		= (int16)bdf->underLinePos;
	hori->underlineThickness	= (int16)bdf->underLineThickness;
	vert->underlinePosition		= 0;
	vert->underlineThickness	= 0;

	
	if ( bdf->metricsSet != 1 ) {

		hori->isValid				= true;
		hori->Ascender				= (int16)bdf->ymax;
		hori->Descender				= (int16)bdf->ymin;
		hori->caretDx				= 0; 
		hori->caretDy				= 0; 
		hori->LineGap				= 0;
		hori->underlinePosition		= (int16)bdf->underLinePos;
		hori->underlineThickness	= (int16)bdf->underLineThickness;
		hori->maxAW					= (int16)bdf->xmax;

	}
	

	
	if ((bdf->sdwidths != NULL) &&
		(bdf->sdwidths->vVector != NULL) &&
		(bdf->metricsSet != 0 )) {
		
		vert->isValid = true;
		vert->Ascender  = (int16)( bdf->xmin - bdf->sdwidths->vVector->vVectorx );
		vert->Descender = (int16)( bdf->xmax - bdf->sdwidths->vVector->vVectorx );
		vert->caretDx = 0;
		vert->caretDy = 0;
		vert->LineGap = 0;
		vert->underlinePosition = (int16)( bdf->underLinePos - bdf->sdwidths->vVector->vVectory );
		vert->underlineThickness = (int16)( bdf->underLineThickness - bdf->sdwidths->vVector->vVectory );
		vert->maxAW	= (uint16)( bdf->ymin - bdf->sdwidths->vVector->vVectory );
	}
	


	if ( (newPpemX != t->font->xPPEm) || (newPpemY != t->font->yPPEm) ) {
		int32 userPpemX = t->font->xPPEm;
		int32 userPpemY = t->font->yPPEm;

		if ( bdf->metricsSet != 1 ) {

			hori->Ascender = (int16)( (hori->Ascender  * userPpemY + (newPpemY >> 1)) / newPpemY );
			hori->Descender = (int16)( (hori->Descender  * userPpemY + (newPpemY >> 1) ) / newPpemY );
			hori->maxAW = (int16)( (hori->maxAW  * userPpemX + ( newPpemX>>1 )) / newPpemX );
			hori->underlinePosition = (int16)( (hori->underlinePosition  * userPpemY + (newPpemY >> 1)) / newPpemY );
			hori->underlineThickness = (int16)( (hori->underlineThickness  * userPpemY + (newPpemY >> 1)) / newPpemY );
			
		}

		if ((bdf->sdwidths != NULL) &&
			(bdf->sdwidths->vVector != NULL) &&
			(bdf->metricsSet != 0 )) {

			vert->Ascender  = (int16)( (vert->Ascender  * userPpemX + (newPpemX >> 1)) / newPpemX );
			vert->Descender = (int16)( (vert->Descender  * userPpemX + (newPpemX >> 1)) / newPpemX );
			vert->caretDx = 0;
			vert->caretDy = 0;
			vert->LineGap = 0;
			vert->underlinePosition = (int16)( (vert->underlinePosition  * userPpemX + (newPpemX >> 1)) / newPpemX );
			vert->underlineThickness = (int16)( (vert->underlineThickness  * userPpemX + (newPpemX >> 1)) / newPpemX );
			vert->maxAW	= (int16)((vert->maxAW * userPpemY + (newPpemY >> 1)) / newPpemY);
			
		}
	}

	t->xUnderlinePosition = hori->underlinePosition;
	t->yUnderlinePosition = vert->underlinePosition;
	t->xUnderlineThickness = hori->underlineThickness;
	t->yUnderlineThickness = vert->underlineThickness;
}


uint16 FF_GetAW_BDFClass ( void *param1, register uint16 index )
{
	register bdfClass *t = (bdfClass *)param1;
	uint16 aw, ah;

	tsi_BDFGetGlyphByIndex( t, index, &aw, &ah );

	return ( (uint16)(aw * util_FixMul( 2048 << 16, util_FixDiv(72 << 16, (t->pointSize * t->xres) << 16) ) >> 16) );
}


void tsi_BDFGetGlyphByIndex ( bdfClass *bdfPtr, uint16 index, uint16 *aWidth, uint16 *aHeight )
{
	uint32 tempLen, tempLen1, count;
	int32 number;
	lineStats linePtr ;
	int32 dWidth0_1 = 0, dWidth0_2 = 0;

	if ((bdfPtr->sdwidths != NULL) &&
		(bdfPtr->metricsSet != 1 )) {
		
			dWidth0_1 = bdfPtr->sdwidths->dWidth0_1; 
			dWidth0_2 = bdfPtr->sdwidths->dWidth0_2; 
	}

	linePtr.lineDataPtr = bdfPtr->linePtr;
	linePtr.length = bdfPtr->length;

	Seek_InputStream ( bdfPtr->in, (bdfPtr->ptr + index)->offset );

	do {
		getLine ( bdfPtr, &linePtr );
		tempLen = linePtr.tokenLen;

		if ((bdfPtr->metricsSet != 1) &&
			(tempLen == 6) &&
			(CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "DWIDTH", 6) == 0 ) ) {
			count = 0;
			
			while ( tempLen < linePtr.currentLineLength ) {
				getNum ( &linePtr, &tempLen1, &tempLen);

				
				number = aToi( &linePtr, tempLen1 );

				switch (count) {
				case 0 : dWidth0_1 = number;
					break;
				case 1 : dWidth0_2 = number;
					break;
				}
				count++;
			}
		}
	} while ((linePtr.tokenLen != 6) ||
			 ((tempLen == 6) &&
			  (CLIENT_STRNCMP ( (const char *)linePtr.lineDataPtr, "DWIDTH", 6 ) != 0) )) ;

	*aWidth = (uint16)dWidth0_1;
	*aHeight = (uint16)dWidth0_2;

}
#endif 






