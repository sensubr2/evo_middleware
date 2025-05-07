/*
	$Header: /home/archive/FontFusion/FontFusion/core/spdread.c,v 1.14 2012/01/19 16:44:42 sflynn Exp $

 * spdread.c
 * Font Fusion Copyright (c) 1999-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Robert Eggers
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
#ifdef ENABLE_SPD
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_GLYPH_HEADER
#include FF_TRUETYPE_HEADER
#include FF_UTIL_HEADER
#include FF_T2K_HEADER
#include FF_AUXDATA_HEADER
#include FF_SPDREAD_HEADER



#define FF_DEBUG 0

#if FF_DEBUG
static const int debugOn = 1;
#endif

#define NEED_FLIP 1

#ifdef NEXT_BYTE
#undef NEXT_BYTE
#endif

#define NEXT_BYTE(A) (*(A)++)

#ifdef NEXT_WORD
#undef NEXT_WORD
#endif
#define NEXT_WORD(A) \
	((int16)(key32 ^ ((A) += 2, ((int16)((A)[-1]) << 8) | (int16)((A)[-2]))))


#define NEXT_BYTES(A, B) \
	(uint16)(((B = (uint16)((*(A)++) ^ key7)) >= 248)? \
	 ((uint16)(B & 0x07) << 8) + ((*(A)++) ^ key8) + 248: \
	 B)


static const uint16   key32 = (KEY3 << 8) | KEY2;   
static const uint8    key4  = KEY4;                 
static const uint8    key6  = KEY6;                 
static const uint8    key7  = KEY7;                 
static const uint8    key8  = KEY8;                 

static int16 read_2b_e(uint8 *pointer);
static int32 read_3b_e	(uint8 *pointer);
static void get_args(SPDClass *t,
					 uint8   **pp1,          
					 uint8     format,       
					 point_t  *pP           
					);

static void ShellSortCmap(spdCharDir_t *pairs, int num_pair);
static uint8 BSearchCTbl ( SPDClass *t, uint16 *indexPtr, uint16 theValue);

#if NEED_FLIP
static void FlipContourDirection(GlyphClass *glyph);
#endif

static void TransformPoint(SPDClass *t, point_t *P, point_t *TP );
static void SetupTrans( SPDClass *t,
						F16Dot16 xScale,
						F16Dot16 yScale,
						F16Dot16 xPosition,
						F16Dot16 yPosition);
static void SetupTCB(SPDClass *t);
static int16 GetGlyphYMin( GlyphClass *glyph );
static int16 GetGlyphYMax( GlyphClass *glyph );
static void BuildSPDMetricsEtc( SPDClass *t );

#ifdef ENABLE_KERNING
static kernClass *New_spdkernClass( SPDClass *t, tsiMemObject *mem);
static kernSubTable *New_spdkernSubTable(SPDClass *t, tsiMemObject *mem);
static kernSubTable0Data *New_spdkernSubTable0Data(SPDClass *t, tsiMemObject *mem);
#endif


SPDClass *tsi_NewSPDClass( tsiMemObject *mem, InputStream *in, int32 fontNum )
{
SPDClass	*t;
uint16		pub_hdr_size;         
uint16		pvt_hdr_size;         
int			isSPD;
uint32		tmpuint32;
uint8		tmpuint8, aBuffer[16];
int			ii;
uint8		format;
int32		offset, next_offset, size;

	UNUSED(fontNum);
	t = (SPDClass *)tsi_AllocMem( mem, sizeof( SPDClass ) );
	t->mem = mem;
	t->fontName[0] = 0;
	t->in = in;
	t->maxPointCount = 0;
	t->advanceWidthMax = 0;
	t->ascent = t->descent = t->lineGap = 0;

	t->fontMatrix.m00 = 0x00010000;
	t->fontMatrix.m01 = 0x00000000;
	t->fontMatrix.m10 = 0x00000000;
	t->fontMatrix.m11 = 0x00010000;

	t->verticalEscapement = false;
	t->kern = NULL;

#if 0
	
	key32 = (KEY3 << 8) | KEY2;
	key4 = KEY4;
	key6 = KEY6;
	key7 = KEY7;
	key8 = KEY8;
#endif

	
	Seek_InputStream( in, FH_FMVER );	

	Seek_InputStream( in, FH_HEDSZ );	
	pub_hdr_size = (uint16)ReadInt16(in);
	Seek_InputStream( in, FH_PVHSZ );
	pvt_hdr_size = (uint16)((pub_hdr_size >= (FH_PVHSZ + 2))? ReadInt16(in): (FH_NBYTE + 3));
	Seek_InputStream( in, FH_FMVER + 4 );
	tmpuint32 = (uint32)ReadInt32(in);
	isSPD = (int)(tmpuint32 == 0x0d0a0000);

	if (isSPD)
	{
		Seek_InputStream( in, FH_SFNTN);	
		ii = 0;
		do
		{
			t->fontName[ii] = ReadUnsignedByteMacro( in );
		} while (t->fontName[ii++]);

		Seek_InputStream( in, FH_NCHRF);	
		t->NumCharStrings = (int16)ReadInt16(in);
		Seek_InputStream( in, FH_NCHRL);	
		t->NumLayoutChars = (uint16)ReadInt16(in);
		Seek_InputStream( in, FH_FCHRF);	
		t->firstCharIndex = (uint16)ReadInt16(in);
		Seek_InputStream( in, FH_NKPRS);	
		t->nKernPairs = (uint16)ReadInt16(in);

#ifdef ENABLE_KERNING
		if (t->nKernPairs)
		{
			Seek_InputStream( in, (uint32)pub_hdr_size + FH_OFFPK ); 
			if (t->kern == NULL)
				t->kern = New_spdkernClass( t, t->mem);
		}
#else
		t->nKernPairs = 0;	
#endif

		Seek_InputStream( in, FH_CLFGS);	
		tmpuint8 = ReadUnsignedByteMacro( in );

#if FF_DEBUG
		if (tmpuint8 & BIT0)
			;	
#endif

		t->isFixedPitch = (uint32)(tmpuint8 & BIT1);
		Seek_InputStream( in, FH_FRMCL);
		tmpuint8 = ReadUnsignedByteMacro( in );
		t->weight = (uint8)(tmpuint8 >> 4);
		Seek_InputStream( in, FH_ITANG);	
		t->italicAngle = (F16Dot16)ReadInt16(in);
		t->italicAngle <<= 8;	
		t->outlineRes = (uint16)ReadInt16(in);
		t->wordSpace = (uint16)ReadInt16(in);
		t->emSpace = (uint16)ReadInt16(in);
		t->enSpace = (uint16)ReadInt16(in);
		t->thinSpace = (uint16)ReadInt16(in);
		t->figureSpace = (uint16)ReadInt16(in);
		t->minX = (int16)ReadInt16(in);
		t->minY = (int16)ReadInt16(in);
		t->maxX = (int16)ReadInt16(in);
		t->maxY = (int16)ReadInt16(in);
		t->uline_pos = (int16)ReadInt16(in);
		t->uline_thickness = (int16)ReadInt16(in);

		
		if (pub_hdr_size >= (FH_METRS + 2))
		{
			Seek_InputStream( in, FH_METRS);	
			t->metricsRes = (uint16)ReadInt16(in);
		}
		else
			t->metricsRes = t->outlineRes;

		t->xyScale = util_FixDiv( (F16Dot16)t->metricsRes << 16, (F16Dot16)t->outlineRes << 16 );
		t->outputMatrix.m00 = t->xyScale;
		t->outputMatrix.m01 = 0;
		t->outputMatrix.m10 = 0;
		t->outputMatrix.m11 = t->xyScale;
		t->outputMatrix.xOffset = 0;
		t->outputMatrix.yOffset = 0;

		
		SetupTCB(t);

		
		t->upem = t->metricsRes;

		Seek_InputStream( in, pub_hdr_size );	
		t->charDirOffset = 0;
		if (pvt_hdr_size >= (FH_OFFCD + 3))
		{
			Seek_InputStream( in, (uint32)pub_hdr_size + FH_OFFCD );
			ReadSegment(in, aBuffer, 3L);
			t->charDirOffset = (uint32)read_3b_e(aBuffer);	
		}
		t->pairKernOffset = 0;
		if (pvt_hdr_size >= (FH_OFFPK + 3))
		{
			Seek_InputStream( in, (uint32)pub_hdr_size + FH_OFFPK );
			ReadSegment(in, aBuffer, 3L);
			t->pairKernOffset = (uint32)read_3b_e(aBuffer);	
		}
		t->charDataOffset = 0;
		if (pvt_hdr_size >= (FH_OCHRD + 3))
		{
			Seek_InputStream( in, (uint32)pub_hdr_size + FH_OCHRD );
			ReadSegment(in, aBuffer, 3L);
			t->charDataOffset = (uint32)read_3b_e(aBuffer);	
		}
		
		Seek_InputStream( in, t->charDirOffset );
		format = ReadUnsignedByteMacro(in);		
		
		t->spdCodeToIndex = (spdCharDir_t *)tsi_AllocMem(t->mem, t->NumLayoutChars * sizeof(spdCharDir_t));
		if (!t->spdCodeToIndex)
		{
			tsi_DeAllocMem( t->mem, (void*)t );
			return t = NULL;
		}

		
		t->spdIndexToLoc = (spdLocDir_t *)tsi_AllocMem(t->mem, t->NumCharStrings * sizeof(spdLocDir_t));
		if (!t->spdIndexToLoc)
		{
			tsi_DeAllocMem( t->mem, (void*)t->spdCodeToIndex);
			t->spdCodeToIndex = NULL;
			tsi_DeAllocMem( t->mem, (void*)t );
			return t = NULL;
		}


		t->advanceWidthMax = 0;
		t->hmtx = New_hmtxEmptyClass( t->mem, t->NumCharStrings, t->NumCharStrings );
		for (ii = 0; ii <= t->NumCharStrings; ii++)
		{
		uint8 *p1;
		uint32 curPos;
		uint16 char_id, setWidth;

			
			if (format)
			{
				ReadSegment(in, aBuffer, 3L);
				offset = read_3b_e(aBuffer);
				curPos = Tell_InputStream(in);
				ReadSegment(in, aBuffer, 3L);
				next_offset = read_3b_e(aBuffer);
			}
			else
			{
				
				ReadSegment(in, aBuffer, 2L);
				offset = (uint16)read_2b_e(aBuffer);
				curPos = Tell_InputStream(in);
				ReadSegment(in, aBuffer, 2L);
				next_offset = (uint16)read_2b_e(aBuffer);
			}

			size = next_offset - offset;	
			if (ii < t->NumCharStrings)
			{
				if (size)
				{
					Seek_InputStream( in, (uint32)offset );
					ReadSegment(in, aBuffer, 5L);
					p1 = aBuffer;
					char_id = (uint16)NEXT_WORD(p1);
					
					setWidth = (uint16)NEXT_WORD(p1);
					t->hmtx->metrics[ii].aw = setWidth;
					t->hmtx->metrics[ii].lsb = 0;
					if (setWidth > t->advanceWidthMax)
						t->advanceWidthMax = setWidth;
					;
					if (ii < t->NumLayoutChars)
					{
						t->spdCodeToIndex[ii].charID = char_id;
						t->spdCodeToIndex[ii].charIndex = (uint16)(ii );
					}
					t->spdIndexToLoc[ii].gpsSize = (uint16)size;
					t->spdIndexToLoc[ii].gpsOffset = (uint32)offset;
					t->spdIndexToLoc[ii].charID = char_id;
				}
				else
				{
					char_id = 0xffff;	
					t->hmtx->metrics[ii].aw = 0;
					t->hmtx->metrics[ii].lsb = 0;
					if (ii < t->NumLayoutChars)
					{
						t->spdCodeToIndex[ii].charID = char_id;
						t->spdCodeToIndex[ii].charIndex = (uint16)(ii );
					}
					t->spdIndexToLoc[ii].gpsSize = (uint16)size;
					t->spdIndexToLoc[ii].gpsOffset = (uint32)offset;
					t->spdIndexToLoc[ii].charID = char_id;
				}
			}
			Seek_InputStream(in, curPos);	
		}


	}

	BuildSPDMetricsEtc( t );

	ShellSortCmap(t->spdCodeToIndex, (int)t->NumLayoutChars);

	return t;
}

void tsi_DeleteSPDClass( SPDClass *t )
{
	if ( t != NULL ) { 

		if (t->spdIndexToLoc)
			tsi_DeAllocMem( t->mem, (void*)t->spdIndexToLoc );

		if (t->spdCodeToIndex)
			tsi_DeAllocMem( t->mem, (void*)t->spdCodeToIndex );

		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

static void SPDBuildChar( SPDClass *t, uint16 index, int16 xpos, int16 ypos, F16Dot16 xscale, F16Dot16 yscale , int16 nesting);

GlyphClass *tsi_SPDGetGlyphByIndex( SPDClass *t, uint16 index, uint16 *aWidth, uint16 *aHeight )
{
GlyphClass *glyph;

	t->glyph = New_EmptyGlyph( t->mem, 0, 0, 0, 0 );
	t->glyph->curveType = 3;

	t->x_orus = 0;
	t->y_orus = 0;

	SPDBuildChar( t, index, 0, 0, 1L << 16, 1L << 16, 0);

	glyph = t->glyph;
	glyph->ooy[glyph->pointCount + 0] = 0;
	glyph->oox[glyph->pointCount + 0] = 0;

	glyph->ooy[glyph->pointCount + 1] = (int16)t->awy;
	glyph->oox[glyph->pointCount + 1] = (int16)t->awx;
	*aWidth = (uint16)t->awx;
	*aHeight = (uint16)t->awy;
	t->glyph = NULL;

#if NEED_FLIP
	FlipContourDirection( glyph );
#endif

	return glyph;
}

static void SPDBuildChar( SPDClass *t, uint16 index, int16 xpos, int16 ypos, F16Dot16 xscale, F16Dot16 yscale , int16 nesting)
{
GlyphClass	*glyph;
InputStream	*in = t->in;

uint8		*char_buffer, *p1;
uint8		format, tmpuint8;
uint8		zero_not_in;
uint8		zero_added;
uint8		edge;
uint8		format1, format2, format3, format_copy;
uint16		tmpuint16;
uint16		adj_factor;
uint16		sub_char_index;
int16		tmpint16;
int16		count, oru, raw_oru;	
int16		adj_orus;
int16		lxPos = 0;
int16		lyPos = 0;
int			ii, jj, kk, ll, nn;
int			forever = 1;
size_t		size;
point_t		P0, P1, P2, P3;
point_t		TP1, TP2, TP3;

#if FF_DEBUG
uint16 char_id;
#endif

	Seek_InputStream(in, t->spdIndexToLoc[index].gpsOffset);
	size = (size_t)t->spdIndexToLoc[index].gpsSize;
	char_buffer = (uint8*)tsi_AllocMem(t->mem, size);
	if (char_buffer)
	{
		ReadSegment(in, char_buffer, (int32)size);
		
		p1 = char_buffer;

#if FF_DEBUG
		
		char_id = (uint16)NEXT_WORD(p1);
#else
		
		p1 = p1 + 2;
#endif

		
		tmpint16 = NEXT_WORD(p1);               

		if (!nesting)
		{
			if (t->verticalEscapement)
			{
				t->awx = 0;
				t->awy = t->upem;
			}
			else
			{
				t->awx = tmpint16;
				t->awy = 0;
			}
		}

		format = NEXT_BYTE(p1);

#if FF_DEBUG
		if (debugOn && !nesting)
		{
			printf("\n\nCHARACTER DEFINITION\n");
			printf("--------------------\n\n");
			
			printf("CHAR_INDEX = %d\n", index);
			
			printf("CHAR_ID = %d\n", char_id);
			
			printf("CHAR_SET_WIDTH = %d\n", tmpint16);
			printf("CHAR_TYPE = %s\n", (format & BIT0)? "COMPOUND": "SIMPLE");
		}
#endif

		
		if (format & BIT1)                      
		{
			nn =(int)( (uint8)NEXT_BYTE(p1)); 
			if (nn >= 2)                        
			{
				tmpint16 = NEXT_WORD(p1);
			}

			for (ii = 2; ii < nn; ii++)
			{

#if FF_DEBUG
				tmpuint8 = (uint8)NEXT_BYTE(p1);
#else
				p1++;
#endif

			}
		}

#if FF_DEBUG
		if (debugOn && !nesting)
		{
			printf("\n; CONTROLLED COORDINATE TABLE\n");
		}
#endif

		
		t->no_X_orus = (uint16)((format & BIT2)? NEXT_BYTE(p1): 0);
		t->no_Y_orus = (uint16)((format & BIT3)? NEXT_BYTE(p1): 0);

		nn = t->no_X_orus;
		ii = 0;
		
		for (jj = 0; ; jj++)
		{
			zero_not_in = true;
			zero_added = false;
			for (kk = 0; kk < nn; kk++)         
			{
				raw_oru = NEXT_WORD(p1);        
				oru = raw_oru;
				if (zero_not_in && (raw_oru >= 0)) 
				{
					if (raw_oru != 0)           
					{
						t->orus[ii] = 0;           
						ii++;
						zero_added = true;      
					}
					zero_not_in = false;        
				}
				
				t->orus[ii] = oru;
				ii++;
			}

			if (zero_not_in)                    
			{
				
				t->orus[ii] = 0;
				ii++;
				zero_added = true;              
			}

			if (jj)                             
				break;

			if (zero_added)
				t->no_X_orus++;                    

			nn = t->no_Y_orus;                     
		}

		if (zero_added)                         
			t->no_Y_orus++;                        

		t->Y_edge_org = (int16)t->no_X_orus;

#if FF_DEBUG
		if (debugOn && !nesting)
		{
			printf("NO_X_ORUS = %d\n", t->no_X_orus);
			printf("NO_Y_ORUS = %d\n", t->no_Y_orus);
			for (ii = 0; ii < t->no_X_orus; ii++)
			{
				printf("%d ", t->orus[ii]);
			}
			printf("\n");
			for (ii = 0; ii < t->no_Y_orus; ii++)
			{
				printf("%d ", t->orus[t->no_X_orus + ii]);
			}
			printf("\n");
			
			printf("\n; CONTROL ZONE TABLE\n");
		}
#endif

		
		nn = t->no_X_orus - 1;
		count = 0;
		
		for (ii = 0; ; ii++)
		{
			
			for (jj = 0; jj < nn; jj++)
			{
				
				if (format & BIT4)
				{
					edge = NEXT_BYTE(p1);       
					t->controlZoneTbl[count].start_edge = (uint8)(edge & 0x0f);   
					t->controlZoneTbl[count].end_edge = (uint8)(edge >> 4);       
				}
				else
				{
					
					t->controlZoneTbl[count].start_edge = NEXT_BYTE(p1); 
					t->controlZoneTbl[count].end_edge = NEXT_BYTE(p1);   
				}
				t->controlZoneTbl[count++].constr_nr = (int16)NEXT_BYTES(p1, tmpuint16); 

#if FF_DEBUG
				if (debugOn && !nesting)
				{
					printf("%4d%4d%4d\n", t->controlZoneTbl[count-1].start_edge, t->controlZoneTbl[count-1].end_edge,
										  t->controlZoneTbl[count-1].constr_nr);
				}
#endif

			}

			
			if (ii)
				break;

#if FF_DEBUG
			if (debugOn && !nesting)
			{
				printf("\n");
			}
#endif

			nn = t->no_Y_orus - 1;
			t->Y_zone_org = count;
		}

		
		t->no_X_int_zones = (int16)((format & BIT6)? NEXT_BYTE(p1): 0);
		t->no_Y_int_zones = (int16)((format & BIT7)? NEXT_BYTE(p1): 0);

#if FF_DEBUG
		if (debugOn && !nesting)
		{
			printf("\n; INTERPOLATION ZONE TABLE\n");
			printf("NO_X_INT_ZONES = %d\n", t->no_X_int_zones);
			printf("NO_Y_INT_ZONES = %d\n", t->no_Y_int_zones);
		}
#endif

		t->edge_org = 0;
		nn = t->no_X_int_zones;
		count = 0;
		
		for (jj = 0; ; jj++)
		{
			for (kk = 0; kk < nn; kk++)         
			{
				format1 = NEXT_BYTE(p1);
				if (format1 & BIT7)             
				{
					tmpuint8 = (uint8)NEXT_BYTE(p1);
					t->interpolationTable[count].start_edge = (uint8)(tmpuint8 & 0xf);
					t->interpolationTable[count].start_adj = 0;
					t->interpolationTable[count].end_edge = (uint8)(tmpuint8 >> 4);
					t->interpolationTable[count].end_adj = 0;

#if FF_DEBUG
					if (debugOn && !nesting)
					{
						printf("%4d    0 %4d    0\n", t->interpolationTable[count].start_edge,
													  t->interpolationTable[count].end_edge);
					}
#endif

					count++;
				}
				else
				{
					
					format_copy = format1;
					for (ll = 0; ; ll++)        
					{
						switch (format_copy & 0x7) 
						{
						case 0:                 
							edge = NEXT_BYTE(p1);
							if (ll == 0)
							{
								t->interpolationTable[count].start_edge = edge;
								t->interpolationTable[count].start_adj = 0;
							}
							else
							{
								t->interpolationTable[count].end_edge = edge;
								t->interpolationTable[count].end_adj = 0;
							}

#if FF_DEBUG
							if (debugOn && !nesting)
							{
								printf("%4d    0 ", edge);
							}
#endif

							break;

						case 1:                 
							adj_factor = (uint16)((uint16)NEXT_BYTE(p1) << 8);
							goto L1;

						case 2:                 
							adj_factor = (uint16)NEXT_WORD(p1);
L1:							edge = NEXT_BYTE(p1);
#if 1
							adj_orus =  (int16)((((int32)t->orus[t->edge_org + edge + 1] - (int32)t->orus[t->edge_org + edge]) *
										(uint32)adj_factor + (int32)32768) >> 16);
#else
							adj_orus = (int16)floor((double)(t->orus[t->edge_org + edge + 1] - t->orus[t->edge_org + edge]) *
										(double)adj_factor /
										65536.0 +
										0.5);
#endif
							goto L4;

						case 3:                 
							adj_orus = (int16)(-NEXT_BYTE(p1));
							edge = 0;
							goto L4;

						case 4:                 
							adj_orus = (int16)-NEXT_WORD(p1);
							edge = 0;
							goto L4;

						case 5:                 
							adj_orus = (int16)NEXT_BYTE(p1);
							edge = (uint8)(jj? t->no_Y_orus - 1: t->no_X_orus - 1);
							goto L4;

						case 6:                 
							adj_orus = NEXT_WORD(p1);
							edge = (uint8)(jj? t->no_Y_orus - 1: t->no_X_orus - 1);
L4:
							if (ll == 0)
							{
								t->interpolationTable[count].start_edge = edge;
								t->interpolationTable[count].start_adj = adj_orus;
							}
							else
							{
								t->interpolationTable[count].end_edge = edge;
								t->interpolationTable[count].end_adj = adj_orus;
							}

#if FF_DEBUG
							if (debugOn && !nesting)
							{
								printf("%4d %4d ", edge, adj_orus);
							}
#endif

							break;
						}

						if (ll)                 
						{
							count++;
							break;
						}

						format_copy >>= 3;      
					}

#if FF_DEBUG
					if (debugOn && !nesting)
					{
						printf("\n");
					}
#endif

				}
		
			}

			if (jj)                             
				break;

#if FF_DEBUG
			if (debugOn && !nesting)
			{
				printf("\n");
			}
#endif

			t->edge_org = (uint8)t->Y_edge_org;
			nn = t->no_Y_int_zones;
		}

		t->x_orus = 0;
		t->y_orus = 0;
		
		format1 = NEXT_BYTE(p1);                
		get_args(t, &p1, format1, &P0);
		format3 = (uint8)(((format1 >> 4) & 0x03) | 0x0c);
		get_args(t, &p1, format3, &P1);
		format2 = NEXT_BYTE(p1);                
		get_args(t, &p1, format2, &P2);
		get_args(t, &p1, (uint8)(format2 >> 4), &P3);

		if ((P1.y != P0.y) ||
			(P2.x != P1.x) ||
			(P3.y != P2.y) ||
			(P0.x != P3.x))
		{

#if FF_DEBUG
			if (debugOn && !nesting)
			{
				printf("*** Bounding box inconsistency:\n");
				printf("    (%d, %d), (%d, %d), (%d, %d), (%d, %d)\n",
						P0.x, P0.y,
						P1.x, P1.y,
						P2.x, P2.y,
						P3.x, P3.y);
				}
#endif

		}

#if FF_DEBUG
		if (debugOn && !nesting)
		{
			printf("\nBBOX %4d %4d %4d %4d\n",
					P0.x, P0.y, P2.x, P2.y);
		}
#endif

		if (format & BIT0)
		{

#if FF_DEBUG
			if (debugOn && !nesting)
			{
				printf("\nCOMPOUND CHARACTER DATA\n");
			}
#endif

			while(forever == 1)
			{
				format1 = NEXT_BYTE(p1);
				if (format1 == 0)               
					break;

				switch (format1 & 0x03)         
				{
				case 1:
					lxPos = NEXT_WORD(p1);
					break;

				case 2:
					lxPos = (int16)((int8)NEXT_BYTE(p1));
					break;

				case 3:
					lxPos = 0;
					break;

				default:

#if FF_DEBUG
					if (debugOn && !nesting)
					{
						printf("*** Undefined Xpos format %2x\n", format1);
					}
#endif

					break;
				}

				switch ((format1 >> 2) & 0x03)  
				{
				case 1:
					lyPos = NEXT_WORD(p1);
					break;

				case 2:
					lyPos = (int16)((int8)NEXT_BYTE(p1));
					break;

				case 3:
					lyPos = 0;
					break;

				default:

#if FF_DEBUG
					if (debugOn && !nesting)
					{
						printf("*** Undefined Ypos format %2x\n", format1);
					}
#endif

					break;
				}

				xscale = (format1 & BIT4)? NEXT_WORD(p1): 4096;
				yscale = (format1 & BIT5)? NEXT_WORD(p1): 4096;

				sub_char_index = (uint16)(((format1 & BIT6)? (uint16)NEXT_WORD(p1): (uint16)NEXT_BYTE(p1)));

#if FF_DEBUG
				if (debugOn)
					printf("DOCH %6d %6d %6d %4.2f %4.2f\n",
							sub_char_index,
							lxPos,
							lyPos,
							(double)xscale / 4096.0,
							(double)yscale / 4096.0);
#endif

				SPDBuildChar( t, sub_char_index, lxPos, lyPos,
								(int32)xscale << 4,
								(int32)yscale << 4, 1);
			}
		}
		else
		{

		spdtcb_t	tcbSave;
		uint8		edge;

#if FF_DEBUG
			if (debugOn && !nesting)
			{
				printf("\nCHARACTER CONTOURS\n");
			}
#endif

			t->x_orus = 0;
			t->y_orus = 0;
			glyph = t->glyph;
			tcbSave = t->tcb;					
			SetupTrans(t,
						xscale,
						yscale,
						(F16Dot16)xpos << 16,
						(F16Dot16)ypos << 16);				
			t->contourOpen = false;

			while(forever == 1)
			{
				format1 = NEXT_BYTE(p1);
				switch(format1 >> 4)
				{
				case 0:                         
					get_args(t, &p1, format1, &P1);
					TransformPoint(t, &P1, &TP1);

#if FF_DEBUG
					if (debugOn)
						printf("LINE %4d %4d\n", TP1.x, TP1.y);
#endif

					glyph_AddPoint( glyph, (long)TP1.x, (long)TP1.y, 1 );
					continue;

				case 1:                         

#if FF_DEBUG
					if (debugOn)
						printf("XINT %d\n", format1 & 0x0f);
#endif

					continue;

				case 2:                         

#if FF_DEBUG
					if (debugOn)
						printf("YINT %d\n", format1 & 0x0f);
#endif

					continue;

				case 3:							
					switch(format1 & 0x0f)
					{
					case 0:						

#if FF_DEBUG
						if (debugOn)
							printf("END\n\n");
#endif
						if (t->contourOpen)
						{
							glyph_CloseContour( glyph );
							t->contourOpen = false;
						}
						t->tcb = tcbSave;					
						tsi_DeAllocMem(t->mem, (void*)char_buffer);
						return;

					case 1:						

#if FF_DEBUG
						tmpuint8 = NEXT_BYTE(p1);
						if (debugOn)
							printf("XINT %d\n", (int)tmpuint8);
#else

						p1++;
#endif

						continue;

					case 2:						

#if FF_DEBUG
						tmpuint8 = NEXT_BYTE(p1);
						if (debugOn)
							printf("YINT %d\n", (int)tmpuint8);
#else
						p1++;
#endif

						continue;

					default:					
						continue;
					}

				case 4:							
				case 5:							
					if (t->contourOpen)
						glyph_CloseContour( glyph );
					get_args(t, &p1, format1, &P1);
					TransformPoint(t, &P1, &TP1);

#if FF_DEBUG
					if (debugOn)
						printf("\nMOVE %4d %4d\n", TP1.x, TP1.y);
#endif

					glyph_AddPoint( glyph, (int32)TP1.x, (int32)TP1.y, 1 );
					t->contourOpen = true;
					continue;

				case 6:							
					if (format1 & 0x08)
					{
						edge = (uint8)(t->Y_edge_org + (format1 & 0x07));
						P1.y = t->orus[edge];
					}
					else
					{
						edge = (uint8)(format1 & 0x07);
						P1.x = t->orus[edge];
					}
					TransformPoint(t, &P1, &TP1);

#if FF_DEBUG
					if (format1 & 0x08)
					{
						if (debugOn) printf("VLINE %4d %4d\n", TP1.x, TP1.y);
					}
					else
					{
						if (debugOn)
							printf("HLINE %4d %4d\n", TP1.x, TP1.y);
					}
#endif

					glyph_AddPoint( glyph, (int32)TP1.x, (int32)TP1.y, 1 );
					continue;

				case 7:							
					if (format1 & 0x08)
					{
						
						
						P1.y = (int16)(P1.y + NEXT_BYTE(p1));

						
						
						P2.x = (int16)(P2.x + NEXT_BYTE(p1));
						edge = (uint8)(t->Y_edge_org + NEXT_BYTE(p1));
						P2.y = t->orus[edge];

						
						
						P3.x = (int16)(P3.x + NEXT_BYTE(p1));
					}
					else
					{
						
						
						P1.x = (int16)(P1.x + NEXT_BYTE(p1));

						
						
						edge = NEXT_BYTE(p1);
						P2.x = (int16)t->orus[edge];
						P2.y = (int16)(P2.y + NEXT_BYTE(p1));

						
						
						P3.y = (int16)(P3.y + NEXT_BYTE(p1));
					}
					TransformPoint(t, &P1, &TP1);
					TransformPoint(t, &P2, &TP2);
					TransformPoint(t, &P3, &TP3);

#if FF_DEBUG
					if (debugOn)
						printf("QCRVE %4d %4d %4d %4d %4d %4d\n",
								TP1.x, TP1.y, TP2.x, TP2.y, TP3.x, TP3.y);
#endif

					glyph_AddPoint( glyph, (int32)TP1.x, (int32)TP1.y, 0 );
					glyph_AddPoint( glyph, (int32)TP2.x, (int32)TP2.y, 0 );
					glyph_AddPoint( glyph, (int32)TP3.x, (int32)TP3.y, 1 );
					continue;

				default:						
					format2 = NEXT_BYTE(p1);
					get_args(t, &p1, format1, &P1);
					TransformPoint(t, &P1, &TP1);
					get_args(t, &p1, format2, &P2);
					TransformPoint(t, &P2, &TP2);
					get_args(t, &p1, (uint8)(format2 >> 4), &P3);
					TransformPoint(t, &P3, &TP3);

#if FF_DEBUG
					if (debugOn)
						printf("CRVE %4d %4d %4d %4d %4d %4d\n",
								TP1.x, TP1.y, TP2.x, TP2.y, TP3.x, TP3.y);
#endif

					glyph_AddPoint( glyph, (int32)TP1.x, (int32)TP1.y, 0 );
					glyph_AddPoint( glyph, (int32)TP2.x, (int32)TP2.y, 0 );
					glyph_AddPoint( glyph, (int32)TP3.x, (int32)TP3.y, 1 );
					continue;
				}
			}
		}
		tsi_DeAllocMem(t->mem, (void*)char_buffer);
	}

	return;
}

uint16 tsi_SPDGetGlyphIndex( SPDClass *t, uint32 charCode )
{
uint16	glyphIndex = 0;
int		found;

	found = (int)BSearchCTbl ( t, &glyphIndex, (uint16)charCode);
	t->glyphExists = found;

	return glyphIndex;
}

uint8 *GetSPDNameProperty( SPDClass *t, uint16 languageID, uint16 nameID )
{
uint8	*result, *p;
uint32	length;

	UNUSED(languageID);
	UNUSED(nameID);

	length = (uint32)CLIENT_STRLEN((const char *)t->fontName);
	p = t->fontName;
	result = (uint8 *)tsi_AllocMem( t->mem, (uint32)(length + 1) );
	CLIENT_STRCPY((char *)result, (const char *)p);

	return result;
}

static int32 read_3b_e	(uint8 *pointer)

{
int32	tmpint32;

	tmpint32  = (int32)((*pointer++) ^ key4) << 8;	
	tmpint32 += (int32)(*pointer++) << 16;			
	tmpint32 += (int32)((*pointer) ^ key6);			

	return tmpint32;
}

static int16 read_2b_e(uint8 *pointer)

{
int32	temp;

	temp = *pointer++;
	temp += (*pointer) << 8;
	temp ^= key32;

	return (int16)temp;
}

static void get_args(SPDClass *t, uint8 **pp1, uint8     format, point_t  *pP)

{
uint8	edge;


	switch(format & 0x03)
	{
	case 0:									
		edge = NEXT_BYTE(*pp1);
		t->x_orus = t->orus[edge];
		break;

	case 1:									
		t->x_orus = NEXT_WORD(*pp1);
		break;

	case 2:									
		t->x_orus = (int16)(t->x_orus + (int16)((int8)NEXT_BYTE(*pp1)));
		break;

	default:								
		break;
	}

	pP->x = t->x_orus;

	
	switch((format >> 2) & 0x03)
	{
	case 0:									
		edge = NEXT_BYTE(*pp1);
		t->y_orus = t->orus[t->Y_edge_org + edge]; 
		break;

	case 1:									
		t->y_orus = NEXT_WORD(*pp1);
		break;

	case 2:									
		t->y_orus = (int16)(t->y_orus + (int16)((int8)NEXT_BYTE(*pp1)));

	default:								
		break;
	}

	pP->y = t->y_orus;
}


static void ShellSortCmap(spdCharDir_t *pairs, int num_pair)
{
int i, j, incr = num_pair/2;
uint32 tempindex;
uint16  tempvalue;

	while (incr > 0)
	{
		for (i = incr; i < num_pair; i++)
		{
			j = i - incr;
			while (j >= 0)
			{
				if (pairs[j].charID > pairs[j+incr].charID)
				{
					
					tempindex = pairs[j].charID;
					tempvalue = pairs[j].charIndex;

					pairs[j].charID = pairs[j+incr].charID;
					pairs[j].charIndex = pairs[j+incr].charIndex;

					pairs[j+incr].charID = (uint16)tempindex;
					pairs[j+incr].charIndex = tempvalue;
					j -= incr;
				}
				else
				{
					j = -1;
				}
			}
		}
		incr = incr/2;
	}
}


static uint8 BSearchCTbl ( SPDClass *t, uint16 *indexPtr, uint16 theValue)
{
int32	left, right, middle;
int16	result;
int32	nElements = t->NumLayoutChars;

	left = 0;
	right = nElements - 1;

	while ( right >= left )
	{
		middle = (left + right)/2;

		if (theValue == t->spdCodeToIndex[middle].charID)
			result = 0;
		else if (theValue < t->spdCodeToIndex[middle].charID)
			result = -1;
		else
			result = 1;

		if ( result == -1 )
			right = middle - 1;
		else
			left = middle + 1;

		if ( result == 0 )
		{
			*indexPtr = (uint16)t->spdCodeToIndex[middle].charIndex;
			return ( true );
		}
	}

	return ( false );
}


static void SetupTCB(SPDClass *t)
{
	t->tcb.m00 =
				util_FixMul(t->outputMatrix.m00, t->fontMatrix.m00) +
				util_FixMul(t->outputMatrix.m10, t->fontMatrix.m01);

	t->tcb.m01 =
				util_FixMul(t->outputMatrix.m01, t->fontMatrix.m00) +
				util_FixMul(t->outputMatrix.m11, t->fontMatrix.m01);

	t->tcb.m10 =
				util_FixMul(t->outputMatrix.m00, t->fontMatrix.m10) +
				util_FixMul(t->outputMatrix.m10, t->fontMatrix.m11);

	t->tcb.m11 =
				util_FixMul(t->outputMatrix.m01, t->fontMatrix.m10) +
				util_FixMul(t->outputMatrix.m11, t->fontMatrix.m11);

	t->tcb.xOffset = 0;
	t->tcb.yOffset = 0;

	return;
}

static void SetupTrans(SPDClass *t,
				F16Dot16 xScale,
				F16Dot16 yScale,
				F16Dot16 xPosition,
				F16Dot16 yPosition)
{
	t->tcb.xOffset +=
					util_FixMul(t->tcb.m00, xPosition) +
					util_FixMul(t->tcb.m10, yPosition);

	t->tcb.yOffset +=
					util_FixMul(t->tcb.m01, xPosition) +
					util_FixMul(t->tcb.m11, yPosition);

	t->tcb.m00 = util_FixMul(t->tcb.m00, xScale);

	t->tcb.m10 = util_FixMul(t->tcb.m10, yScale);

	t->tcb.m01 = util_FixMul(t->tcb.m01, xScale);

	t->tcb.m11 = util_FixMul(t->tcb.m11, yScale);

	return;
}

static void TransformPoint(SPDClass *t, point_t *P, point_t *TP )
{
F16Dot16	x,  y;
F16Dot16	xt, yt;

	x = (F16Dot16)P->x << 16;
	y = (F16Dot16)P->y << 16;

	xt =
		util_FixMul(x, t->tcb.m00) +
		util_FixMul(y, t->tcb.m10);

	yt =
		util_FixMul(x, t->tcb.m01) +
		util_FixMul(y, t->tcb.m11);

	TP->x = (int16)((xt + t->tcb.xOffset) >> 16);
	TP->y = (int16)((yt + t->tcb.yOffset) >> 16);

	return;
}

#if NEED_FLIP

static void FlipContourDirection(GlyphClass *glyph)
{
int		ctr, j;
int16	*oox = 	glyph->oox;
int16	*ooy = 	glyph->ooy;
uint8	*onCurve = glyph->onCurve;

	for ( ctr = 0; ctr < glyph->contourCount; ctr++ ) {
		int16 flips, start, end;

		start	= glyph->sp[ctr];
		end		= glyph->ep[ctr];

		flips = (int16)((end - start)/2);
		start++;
		for ( j = 0; j < flips; j++ ) {
			int16	tempX, tempY;
			uint8	pointType;
			int16	indexA = (int16)(start + j);
			int16	indexB = (int16)(end   - j);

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

static void BuildSPDMetricsEtc( SPDClass *t )
{
register uint16		gIndex;
GlyphClass			*glyph;
uint16				aw, ah;

	t->maxPointCount = 0;
	t->ascent = 0x7fff;
	t->descent = -0x7fff;
	t->lineGap = 0x7fff;

	gIndex = tsi_SPDGetGlyphIndex( t, (uint16) 'f' );
	if (gIndex)
	{
		glyph = tsi_SPDGetGlyphByIndex( t, gIndex, &aw, &ah);
		t->ascent = GetGlyphYMax( glyph );
		Delete_GlyphClass( glyph );
	}

	gIndex = tsi_SPDGetGlyphIndex( t, (uint16) 'g' );
	if (gIndex)
	{
		glyph = tsi_SPDGetGlyphByIndex( t, gIndex, &aw, &ah);
		t->descent = GetGlyphYMin( glyph );
		Delete_GlyphClass( glyph );
	}
	t->maxPointCount = 32;

	if ( t->ascent == 0x7fff )
		t->ascent  =  t->upem * 3 / 4;
	if ( t->descent == -0x7fff )
		t->descent = -(t->upem / 4);
	if ( t->lineGap == 0x7fff )
		t->lineGap = t->upem - (t->ascent - t->descent);
	if ( t->lineGap < 0 )
		t->lineGap = 0;

}


static int16 GetGlyphYMax( GlyphClass *glyph )
{
register int	i, limit = glyph->pointCount;
register int16	*ooy = glyph->ooy;
register int16	ymax = ooy[0];

	for ( i = 1; i < limit; i++ )
	{
		if ( ooy[i] > ymax )
		{
			ymax = ooy[i];
		}
	}

	return ymax; 
}

static int16 GetGlyphYMin( GlyphClass *glyph )
{
register int	i, limit = glyph->pointCount;
register int16	*ooy = glyph->ooy;
register int16	ymin = ooy[0];

	for ( i = 1; i < limit; i++ )
	{
		if ( ooy[i] < ymin )
		{
			ymin = ooy[i];
		}
	}
	return ymin; 
}


#ifdef ENABLE_KERNING

static kernSubTable0Data *New_spdkernSubTable0Data(SPDClass *t, tsiMemObject *mem)
{
int		ii;
uint16	pair_count = t->nKernPairs;
int16	max_adj;                
uint16	char1_index;
uint16	char2_index;
int16	adj;
uint8	*p1;
uint8	format;
int32	offset;
uint8	aBuffer[16];

InputStream *in = t->in;

	kernSubTable0Data *ksub0 = (kernSubTable0Data *) tsi_AllocMem( mem, sizeof( kernSubTable0Data ) );

	ksub0->mem				= mem;

	ksub0->pairs			= (kernPair0Struct*) tsi_AllocMem( mem, pair_count * sizeof(kernPair0Struct) );
	ksub0->nPairs = pair_count;

	ksub0->searchRange		= 0;
	ksub0->entrySelector	= 0;
	ksub0->rangeShift		= 0;

#if FF_DEBUG
	if (debugOn)
	{
		printf("\n\nPAIR KERNING DATA\n");
		printf("-----------------\n\n");
		printf ("NO_KERNING_PAIRS = %d\n", t->nKernPairs);

		printf ("\nCHAR 1   CHAR 2      ADJ\n");
	}
#endif

	ReadSegment(in, aBuffer, 3L);
	offset = read_3b_e(aBuffer);			
	Seek_InputStream( in, (uint32)offset );	
	format = ReadUnsignedByteMacro(in);		

	if (format & BIT0)
		max_adj = 0;
	else
	{
		ReadSegment(in, aBuffer, 2L);
		p1 = aBuffer;
		max_adj = NEXT_WORD(p1);
	}

	for ( ii = 0; ii < pair_count; ii++ )
	{
		if (format & BIT1)
		{
			ReadSegment(in, aBuffer, 4L);
			p1 = aBuffer;
			char1_index = (uint16)NEXT_WORD(p1);
			char2_index = (uint16)NEXT_WORD(p1);
		}
		else
		{
			ReadSegment(in, aBuffer, 2L);
			p1 = aBuffer;
			char1_index = NEXT_BYTE(p1);
			char2_index = NEXT_BYTE(p1);
		}
		ksub0->pairs[ii].leftRightIndex = (uint32)((((uint32)char1_index << 16) | (uint32)char2_index));

		if (format & BIT0)
		{
			ReadSegment(in, aBuffer, 2L);
			p1 = aBuffer;
			adj = NEXT_WORD(p1);
		}
		else
		{
			ReadSegment(in, aBuffer, 1L);
			p1 = aBuffer;
			adj = (int16)(max_adj + (int16)((int8)NEXT_BYTE(p1)));
		}
		ksub0->pairs[ii].value  =  adj;

#if FF_DEBUG
		if (debugOn)
			printf("%6d   %6d   %6d\n", char1_index, char2_index, adj);
#endif

	}

#if 0

	ff_KernShellSort(ksub0->pairs, ksub0->nPairs);
#endif

	return ksub0; 
}


static kernSubTable *New_spdkernSubTable(SPDClass *t, tsiMemObject *mem)
{
kernSubTable *ksub = (kernSubTable *) tsi_AllocMem( mem, sizeof( kernSubTable ) );

	ksub->mem			= mem;

	ksub->version		= (uint16)0;
	ksub->length		= (uint16)sizeof(kernSubTable);
	ksub->coverage		= (uint16)1;

	ksub->kernData			= NULL;
	if ( ksub->version == 0 && ksub->length > 0 ) {
		ksub->kernData			= New_spdkernSubTable0Data( t, mem);
	}

	return ksub; 
}

static kernClass *New_spdkernClass( SPDClass *t, tsiMemObject *mem)
{
kernClass *kClass = (kernClass *) tsi_AllocMem( mem, sizeof( kernClass ) );

	kClass->mem			= mem;
	kClass->version		= 0;
	kClass->nTables		= 1;

	kClass->table		= (kernSubTable **) tsi_AllocMem( mem, sizeof( kernSubTable * ) );

	kClass->table[0] = New_spdkernSubTable( t, mem);

	return kClass; 
}
#endif 


void tsi_SPDListChars(void *userArg, SPDClass *t, void *ctxPtr, int ListCharsFn(void *userArg, void *p, uint16 code))
{
int ii, checkStop = 0;

	for (ii = 0; !checkStop && (ii < t->NumLayoutChars); ii++)
	{
		if (t->spdCodeToIndex[ii].charID != 0xffff)
			checkStop = ListCharsFn(userArg, ctxPtr, t->spdCodeToIndex[ii].charID);
	}
}

#endif 




