/*
	$Header: /home/archive/FontFusion/FontFusion/core/pclread.c,v 1.8 2012/01/19 16:44:42 sflynn Exp $

 * pclread.c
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

#ifdef ENABLE_PCL
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER
#include FF_GLYPH_HEADER
#include FF_TRUETYPE_HEADER
#include FF_UTIL_HEADER
#include FF_T2K_HEADER

#define NEED_FLIP	1

#if DEBUG
static const int debugOn = 1;
#endif

#if DEBUG
#define LOG_CMD( s, d ) if (debugOn) printf("%s %d\n", s, d )
#else
#define LOG_CMD( s, d ) 
#endif

static int16 escape_seq(InputStream *in, F16Dot16 *arg);
static int8  load_header(InputStream *in, PC5HEAD *pcl5head);
static int8  PCLBuildChar(PCLClass *t, uint8 *p,
							int16 comp_xoff			,
							int16 comp_yoff			);

static int16 GetGlyphYMax( GlyphClass *glyph );
static int16 GetGlyphYMin( GlyphClass *glyph );

static int16 eo_inq_compchar(uint8 *pchar);
static int16 eo_get_swidth(uint8 *pchar);
static int8  eo_proc_outl_data(PCLClass *t,
								uint8 *pChar,
								int16 comp_xoff		,
								int16 comp_yoff		);

static int8 eo_get_component(uint8  *pchar, int16 nn, int16 *index, int16 *xoff, int16 *yoff);
static void mbyte(int8 *source, int8 *dest, int32 count);

#if NEED_FLIP
static void FlipContourDirection(GlyphClass *glyph);
#endif


PCLClass *tsi_NewPCLClass( tsiMemObject *mem, InputStream *in, int32 fontNum )
{
int isPCL, ok;
PCLClass *t = NULL;
F16Dot16 arg;

int32 curpos;

int16 chsize;
int16 code;
uint8 aBuffer[10];
int16 temp16;

	UNUSED(fontNum);
	
	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 3 );
	isPCL = (int)(((aBuffer[0] == 0x1b) && (aBuffer[1] == 0x29) && (aBuffer[2] == 0x73) ));
	if (isPCL)
	{
		do
		{
			aBuffer[0] = ReadUnsignedByteMacro(in);
		} while (aBuffer[0] != 'W');
		temp16 = ReadInt16(in);
		isPCL = (int)(temp16 != 72);	
	}
	Seek_InputStream( in, 0 );

	if (isPCL)
	{
		Seek_InputStream( in, 0 );
		t = (PCLClass *)tsi_AllocMem( mem, sizeof( PCLClass ) );
		if (t)
		{
			t->mem					= mem;
			t->in					= in;
			t->NumCharStrings		= 0;		
			t->maxPointCount		= 0;		
			t->verticalEscapement	= false;	
			ok						= true;
			while (ok)
			{
				code = escape_seq(in, &arg);
				switch (code)
				{
				case ESC_FNDESC:
					curpos = (int32)Tell_InputStream( in );
					load_header(in, &t->pcl5head);
					Seek_InputStream( in, (uint32)(curpos + (arg >> 16)));
					break;
				case ESC_CCHARID:
					
					break;
				case ESC_CHDESC:
					chsize = (int16)(arg >> 16);
					Seek_InputStream( in, (uint32)(in->pos + chsize) );
					break;
				case NO_ESCAPE:
					printf("Escape character not found\n");
					goto abort;
				
				case ESC_EOF:
					ok = false;
					break;
				case ESC_UNKN:
				default:
					printf("Unrecognized escape sequence\n");
					goto abort;
				
				}
			}
		}
	}

	t->firstCharCode = t->pcl5head.first_code;
	t->lastCharCode = t->pcl5head.last_code;
	t->NumCharStrings = (int16)(t->lastCharCode - t->firstCharCode + 1); 
	t->upem = t->outlineRes = t->metricsRes = t->pcl5head.scale_factor;
	t->italicAngle = t->pcl5head.italic_angle;
	t->eo_baseline = (int16)(((int32)BASELINE * (int32)t->upem) / (int32)MASTER_RESOLUTION);
	t->eo_left_reference = (int16)(((int32)LEFT_REFERENCE * (int32)t->upem) / (int32)MASTER_RESOLUTION);

	t->maxPointCount = 0;
	t->ascent = 0x7fff;
	t->descent = -0x7fff;
	t->lineGap = 0x7fff;
	t->advanceWidthMax = 0x7fff;
	return t;

abort:
	tsi_DeAllocMem( t->mem, (void*)t );
	return(NULL);
}

void tsi_DeletePCLClass( PCLClass *t )
{
	if ( t != NULL )
	{
		tsi_DeAllocMem( t->mem, (void*)t );
	}
}

static int16 eo_get_swidth(uint8 *pchar)
{
	int16  nn;

	if (eo_inq_compchar(pchar))
	{
		
		nn = (int16)(GET_WORD((pchar + 4)));
		return(nn);
	}
	else
	{
		
		nn = (int16)(GET_WORD((pchar + 6)));
		nn = (int16)(GET_WORD((pchar + nn + 16)) - GET_WORD((pchar + nn + 12)));
		return(nn);
	}
}

GlyphClass *tsi_PCLGetGlyphByIndex( PCLClass *t, uint16 index, uint16 *aWidth, uint16 *aHeight )
{
	uint16 byteCount, charCode, nothing, setWidth;
	int16 limit;
	uint8 *p;
	GlyphClass *glyph;

	limit = t->NumCharStrings;
	t->glyph = New_EmptyGlyph( t->mem, 0, 0, 0, 0 );
	t->glyph->curveType = 3;
	if ( index < limit )
	{
		eo_get_char_data((int32)index,
						 0x0008,
						 (uint8 **)&p,
						 (uint16 *)&byteCount,
						 (uint16 *)&charCode,
						 (uint16 *)&nothing);
		if ( p != NULL )
		{
			
			PCLBuildChar( t, p, 0, 0 );
			setWidth = (uint16)eo_get_swidth(p);
			if (t->verticalEscapement)
			{
				t->awx = 0;
				t->awy = setWidth;
			}
			else
			{
				t->awx = setWidth;
				t->awy = 0;
			}

			if ( t->glyph->contourCount == 0 || t->contourOpen)
			{
				glyph_CloseContour( t->glyph );
				t->contourOpen = false;
			}
		}
	}
	else
	{
	uint16 spaceWidth;

		if (t->pcl5head.pitch)
			spaceWidth = t->pcl5head.pitch;
		else
			spaceWidth = (uint16)(t->upem/4);
		if (t->verticalEscapement)
		{
			t->awx = 0;
			t->awy = spaceWidth;
		}
		else
		{
			t->awx = spaceWidth;
			t->awy = 0;
		}
	}
	glyph = t->glyph;

	glyph->ooy[glyph->pointCount + 0] = 0;
	glyph->oox[glyph->pointCount + 0] = 0;

	glyph->ooy[glyph->pointCount + 1] = (int16)t->awy;
	glyph->oox[glyph->pointCount + 1] = (int16)t->awx;

	*aWidth = (uint16)t->awx;

	{
		uint16 ah;

#		if SbPtCount >= 4
		{
			int32 xMid = (glyph->oox[glyph->pointCount + 0] + glyph->oox[glyph->pointCount + 1]) >> 1;
			int16 tsb, ymax, *ooy = glyph->ooy;
			int i, limit = glyph->pointCount;

			ymax = ooy[0];
			for ( i = 1; i < limit; i++ ) {
				if ( ooy[i] > ymax ) ymax = ooy[i];
			}
			
			ah  = (uint16)t->upem;
			tsb = (int16)(ah/10);

			ooy[glyph->pointCount + 2] 			= (int16)(ymax + tsb);
			glyph->oox[glyph->pointCount + 2]	= (int16)xMid;

			ooy[glyph->pointCount + 3]			= (int16)(ooy[glyph->pointCount + 2] - ah);
			glyph->oox[glyph->pointCount + 3]	= (int16)xMid;
		}
#		else
		ah = 0;
#		endif
		*aHeight = ah;
	}
	t->glyph = NULL;
#if NEED_FLIP
	FlipContourDirection( glyph );
#endif
	return glyph; 
}

static int16 GetGlyphYMax( GlyphClass *glyph )
{
	register int i, limit = glyph->pointCount;
	register int16 *ooy = glyph->ooy;
	register int16 ymax = ooy[0];

	for ( i = 1; i < limit; i++ ) {
		if ( ooy[i] > ymax ) {
			ymax = ooy[i];
		}
	}
	return ymax; 
}

static int16 GetGlyphYMin( GlyphClass *glyph )
{
	register int i, limit = glyph->pointCount;
	register int16 *ooy = glyph->ooy;
	register int16 ymin = ooy[0];

	for ( i = 1; i < limit; i++ ) {
		if ( ooy[i] < ymin ) {
			ymin = ooy[i];
		}
	}
	return ymin; 
}

uint16 tsi_PCLGetGlyphIndex( PCLClass *t, uint32 charCode )
{
uint16 nothing, gIndex;
uint16 byteCount;
uint8 *p;

	UNUSED (t);
	eo_get_char_data((int32)charCode,
					 0x0000,
					 (uint8 **)&p,
					 (uint16 *)&byteCount,
					 (uint16 *)&nothing,
					 (uint16 *)&gIndex);

	
	t->glyphExists = true;

	if ( (gIndex >= t->NumCharStrings) && (charCode != 0x20) )
	{
		t->glyphExists = false;
	}

	return gIndex;
}

#if 0
int8 *styleNames[] =
{
	{" Ultra-Thin"},		
	{" Extra-Thin"},		
	{" Thin"},				
	{" Extra-Light"},		
	{" Light"},				
	{" Demi-Light"},		
	{" Semi-Light"},		
	{""},					
	{" Semi-Bold"},			
	{" Demi-Bold"},			
	{" Bold"},				
	{" Extra-Bold"},		
	{" Black"},				
	{" Extra-Black"},		
	{" Ultra-Black"},		
};
#endif

uint8 *GetPCLNameProperty( PCLClass *t, uint16 languageID, uint16 nameID )
{
	uint8 *result, *p;
	uint32 length;

	UNUSED(languageID);
	UNUSED(nameID);

	length = (uint32)CLIENT_STRLEN((const char *)t->pcl5head.fontname);
	p = (uint8 *)&t->pcl5head.fontname[0];

#if 0
	length += (uint32)CLIENT_STRLEN((const char *)styleNames[t->pcl5head.stroke_weight + 7]);
#endif

	result = (uint8*)tsi_AllocMem( t->mem, (uint32)(length + 1) );
	CLIENT_STRCPY((char *)result, (const char *)p);

#if 0
	strcat((char *)result, (const char *)styleNames[t->pcl5head.stroke_weight + 7]);
#endif

	return result;
}

static int is_num(int8 c);

static int is_num(int8 c)
{
	if (c >= '0'  &&  c <= '9')
		return(true);
	else if (c == '-')
		return(true);
	else if (c == '.')
		return(true);

	return(false);
}

static void mbyte(int8 *source, int8 *dest, int32 count)



{
int  i;
int8 *sarr, *darr;

	if (count <= 0)
		return;

	if (source > dest)
	{
		for (i=0; i<count; i++)
			*dest++ = *source++;
	}
	else
	{
		sarr = (int8*) (source + count);
		darr = (int8*) (dest + count);
		for (i=0; i<count; i++)
			*(--darr) = *(--sarr);
	}

}

#define TEN16DOT16	0x000a0000

static int16 escape_seq(InputStream *in, F16Dot16 *arg)


{
int8	minus;
uint8	buf[4];
int16	code;
int16	dpt;
uint32	curpos;

F16Dot16 ftemp;


	
	curpos = Tell_InputStream( in );
	
	
	if (in->pos >= in->maxPos)
		return (ESC_EOF);

	ReadSegment( in, (uint8 *)buf, (int32)1 );
	if (*buf != 0x1B)
	{
		
		Seek_InputStream( in, curpos );
		return (NO_ESCAPE);
	}

	                   
	ReadSegment( in, (uint8 *)buf, (int32)2 );     
	if (CLIENT_STRNCMP( (const char *)"*c", (const char *)buf, 2 ) == 0)
		code = ESC_CCHARID;
	else if (CLIENT_STRNCMP( (const char *)")s", (const char *)buf, 2 ) == 0)
		code = ESC_FNDESC;
	else if (CLIENT_STRNCMP( (const char *)"(s", (const char *)buf, 2 ) == 0)
		code = ESC_CHDESC;
	else
	{
		Seek_InputStream( in, curpos );
		return (ESC_UNKN);
	}

	
	ReadSegment( in, (uint8 *)buf, (int32)1 );
	for (*arg=0x00000000, minus=(int8)false, dpt=0; is_num((int8)buf[0]); ReadSegment( in, (uint8 *)buf, (int32)1 ))
	{
		if (*buf == '-')
			minus = true;
		else if (*buf == '.')
			dpt = 1;
		else
		{
			if (!dpt)
			{
				*arg = util_FixMul(*arg, TEN16DOT16) + (((F16Dot16)*buf - '0') << 16);
			}
			else
			{
				ftemp = util_FixDiv(((F16Dot16)*buf << 16), TEN16DOT16 * dpt);
				*arg |= ftemp;
				dpt++;
			}
		}
	}

	if (minus)
		*arg = -*arg;
	if (code == ESC_CCHARID  &&  *buf == 'E')
		return (code);
	else if ((code == ESC_FNDESC  ||  code == ESC_CHDESC)  &&  *buf == 'W')
		return (code);
	else
	{
	
		Seek_InputStream( in, curpos );
		return (ESC_UNKN);
	}

}

static int8 load_header(InputStream *in, PC5HEAD *pcl5head)
{
uint16	temp16, temp16_1, temp16_2;
uint8	buffer[32];
int32	basePos = (int32)Tell_InputStream(in);

	pcl5head->size = (uint16)ReadInt16( in );
	Seek_InputStream(in, (uint32)(basePos + 2) );
	pcl5head->dformat = ReadUnsignedByteMacro(in);
	pcl5head->font_type = ReadUnsignedByteMacro(in);

	temp16_1 = ReadUnsignedByteMacro(in);
	Seek_InputStream(in, (uint32)(basePos + 23) );
	temp16_2 = ReadUnsignedByteMacro(in);

	temp16 = (uint16)((temp16_1 << 8) | temp16_2);

	pcl5head->style.structure = (uint8)((temp16 & 0x3E0) >> 5);
	pcl5head->style.width = (uint8)((temp16 & 0x1C) >> 2);
	pcl5head->style.posture = (uint8)(temp16 & 3);

	Seek_InputStream(in, (uint16)(basePos + 6) );
	pcl5head->baseline = (uint16)ReadInt16(in);
	Seek_InputStream(in, (uint32)(basePos + 8) );
	pcl5head->cell_width = (uint16)ReadInt16(in);
	Seek_InputStream(in, (uint32)(basePos + 10) );
	pcl5head->cell_height = (uint16)ReadInt16(in);

	Seek_InputStream(in, (uint32)(basePos + 12) );
	pcl5head->orientation = ReadUnsignedByteMacro(in);
	Seek_InputStream(in, (uint32)(basePos + 13) );
	pcl5head->spacing = ReadUnsignedByteMacro(in);

	Seek_InputStream(in, (uint32)(basePos + 14) );
	pcl5head->symbol_set = (uint16)ReadInt16(in);
	Seek_InputStream(in, (uint32)(basePos + 16) );
	pcl5head->pitch = (uint16)ReadInt16(in);
	Seek_InputStream(in, (uint32)(basePos + 18) );
	pcl5head->height = (uint16)ReadInt16(in);
	Seek_InputStream(in, (uint32)(basePos + 20) );
	pcl5head->x_height = (uint16)ReadInt16(in);

	Seek_InputStream(in, (uint32)(basePos + 22) );
	pcl5head->width_type = (int8)ReadUnsignedByteMacro(in);
	Seek_InputStream(in, (uint32)(basePos + 24) );
	pcl5head->stroke_weight = (int8)ReadUnsignedByteMacro(in);

	Seek_InputStream(in, (uint32)(basePos + 25) );
	temp16_1 = ReadUnsignedByteMacro(in);
	temp16_2 = ReadUnsignedByteMacro(in);
	temp16 = (uint16)((temp16_2 << 8) | temp16_1);
	pcl5head->typeface.vendor = (uint8)((temp16 & 0x7800) >> 11);
	pcl5head->typeface.version = (uint8)((temp16 & 0x0600) >> 9);
	pcl5head->typeface.value = (uint16)(temp16 & 0x01FF);

	Seek_InputStream(in, (uint32)(basePos + 27) );
	pcl5head->serif_style = ReadUnsignedByteMacro(in);

	
	pcl5head->quality = ReadUnsignedByteMacro(in);

	
	pcl5head->placement = (int8)ReadUnsignedByteMacro(in);

	
	pcl5head->uline_dist = (int8)ReadUnsignedByteMacro(in);

	
	pcl5head->uline_height = ReadUnsignedByteMacro(in);

	
	pcl5head->text_height = (uint16)ReadInt16(in);

	
	pcl5head->text_width = (uint16)ReadInt16(in);

	
	pcl5head->first_code = (uint16)ReadInt16(in);

	
	pcl5head->last_code = (uint16)ReadInt16(in);

	
	pcl5head->pitch_extend = ReadUnsignedByteMacro(in);

	
	pcl5head->height_extend = ReadUnsignedByteMacro(in);

	
	pcl5head->cap_height = (uint16)ReadInt16(in);

	
	pcl5head->font_vendor_code = ReadUnsignedByteMacro(in);

	
	temp16_1 = ReadUnsignedByteMacro(in);
	temp16_2 = (uint16)ReadInt16(in);
	pcl5head->font_number = (uint32)(temp16_2 + (temp16_1 << 16));

	
	ReadSegment( in, (uint8 *)&buffer[0], (int32)16 );
	mbyte((int8*)&buffer[0], (int8*)pcl5head->fontname, (int32)16);

	Seek_InputStream(in, (uint32)(basePos + 64) );
	pcl5head->scale_factor = (uint16)ReadInt16(in);

	
	pcl5head->x_resolution = (uint16)ReadInt16(in);

	
	pcl5head->y_resolution = (uint16)ReadInt16(in);

	
	pcl5head->mstr_uline_pos = (int16)ReadInt16(in);

	
	pcl5head->mstr_uline_hght = (uint16)ReadInt16(in);

	
	pcl5head->threshold = (uint16)ReadInt16(in);

	
	pcl5head->italic_angle = (int16)ReadInt16(in);

	
	pcl5head->scal_data_size = (uint16)ReadInt16(in);

	Seek_InputStream(in, (uint32)(basePos + 80 + pcl5head->scal_data_size) );
	pcl5head->nobtf = (uint16)ReadInt16(in);

	
	Seek_InputStream(in, (uint32)(basePos + 80 + pcl5head->scal_data_size + pcl5head->nobtf) );
	pcl5head->checksum = (uint8)ReadInt16(in);

	return(true);
}

void BuildPCLMetricsEtc( PCLClass *t, uint16 NumCharStrings )
{
register uint16 gIndex;
uint16 byteCount, charCode, nothing;
int32 maxAW;
int16 setWidth;
uint8 *p;

	t->NumCharStrings = (int16)NumCharStrings;

	maxAW = 0;
	for ( gIndex = 0; gIndex < t->NumCharStrings; gIndex++ )
	{
		eo_get_char_data((int32)gIndex,
						  0x0008,			
						 (uint8 **)&p,
						 (uint16 *)&byteCount,
						 (uint16 *)&charCode,
						 (uint16 *)&nothing);
		t->glyph = New_EmptyGlyph( t->mem, 0, 0, 0, 0 );
		t->glyph->curveType = 3;
		PCLBuildChar( t, p, 0, 0 );
		if ( t->glyph->contourCount == 0 || t->contourOpen)
		{
			glyph_CloseContour( t->glyph );
			t->contourOpen = false;
		}
		
		setWidth = eo_get_swidth(p);
		t->lsbx = 0;
		if (t->verticalEscapement)
		{
			t->awx = 0;
			t->awy = setWidth;
		}
		else
		{
			t->awx = setWidth;
			t->awy = 0;
		}
		if ( t->ascent == 0x7fff && charCode == 'f' )
		{
			t->ascent = GetGlyphYMax( t->glyph );
		}
		if ( t->descent == -0x7fff && charCode == 'g' )
		{
			t->descent = GetGlyphYMin( t->glyph );
		}
		if ( t->advanceWidthMax == 0x7fff && setWidth > maxAW )
		{
			maxAW = setWidth;
		}
		if ( t->glyph->pointCount > t->maxPointCount )
		{
			t->maxPointCount = t->glyph->pointCount;
		}
		Delete_GlyphClass( t->glyph );
	}

	if (t->advanceWidthMax == 0x7fff)
		t->advanceWidthMax = maxAW;

	if ( t->ascent == 0x7fff )
		t->ascent  =  t->upem * 3 / 4;
	if ( t->descent == -0x7fff )
		t->descent = -(t->upem / 4);
	if ( t->lineGap == 0x7fff )
		t->lineGap = t->upem - (t->ascent - t->descent);
	if ( t->lineGap < 0 )
		t->lineGap = 0;

}



static int8 eo_get_component(uint8  *pchar, int16 nn, int16 *index, int16 *xoff, int16 *yoff)



{
	if (pchar[0] != 10  ||  pchar[1] != 0  ||  pchar[2] != 2  ||  pchar[3] != 4)
		return(false);

	if (nn >= pchar[6])
		return(false);

	*index = (int16)GET_WORD((pchar + 6*nn + 8));
	*xoff = (int16)GET_WORD((pchar + 6*nn + 10));
	*yoff = (int16)GET_WORD((pchar + 6*nn + 12));

	return(true);

}

static int16 eo_inq_compchar(uint8 *pchar)
{
	if (pchar == NULL)
		return(-1);

	if (pchar[0] != 10  ||  pchar[1] != 0  ||  pchar[2] != 2)
		return(-1);

	if (pchar[3] == 3)
		return(0);
	else
	{
		if (pchar[3] == 4)
			return((int16) pchar[6]);
		else
			return(-1);
	}
}

static int8 PCLBuildChar(PCLClass *t, uint8 *p,
						 int16   comp_xoff			,
						 int16   comp_yoff			)



{
int		ii, nn;
int16	comp_index;    


	eo_char_t  *pchar;
	eo_char_t  *pchar_sub;
	uint16 byteCount;
	uint16 nada, nothing;
	
	pchar = (eo_char_t *)p;
	if (!pchar)
	{
		
		goto mcerror;
	}

	nn = eo_inq_compchar(pchar);

	if (nn == 0)
	{
		
		if (!eo_proc_outl_data(t, pchar, comp_xoff, comp_yoff)) 
			goto mcerror;
		return true;
	}
	else
	{
		if (nn > 0)
		{
			
			pchar_sub = NULL;
			for (ii = 0; ii < nn; ii++)		
			{
				
				if (eo_get_component(pchar, (int16)ii, &comp_index, &comp_xoff, &comp_yoff))
				{
					
					comp_index = (int16)tsi_PCLGetGlyphIndex( t, (uint16)comp_index );
					eo_get_char_data((int32)comp_index,
									  0x0008,			
									 (uint8 **)&pchar_sub,
									 (uint16 *)&byteCount,
									 (uint16 *)&nada,
									 (uint16 *)&nothing);
					if (pchar_sub != NULL)  
					{
						
						if (eo_inq_compchar(pchar_sub) == 0) 
						{
							PCLBuildChar( t, pchar_sub, comp_xoff, comp_yoff );
						}
						else
						{
							
							
							goto mcerror;
						}
					}
					else
					{
						
						
						goto mcerror;
					}
				}
				else
				{
					
					
					goto mcerror;
				}
			}
			return(true);
		}
		else
		{
			
			goto mcerror;
		}
	}

mcerror:

	

	return(false);

}


static int8 eo_proc_outl_data(PCLClass *t,
							  uint8 *pChar,
							  int16 comp_xoff		,
							  int16 comp_yoff		)

{
int		ii, jj;
uint8	*pointer;
uint16	ContourTreeOffset;     
uint8	*pCharOutlineData;      
uint16	ContourFlag;           
int16	nContour;              
uint8	*pContourTreeData;      
uint16	XYCoordDataOffset;     
int16	nPoint;                
int16	nAuxPt;                
uint8	*pXOrg;                 
uint8	*pYOrg;                 
uint8	*pAuxXOrg;              
uint8	*pAuxYOrg;              
uint8	*pX;                    
uint8	*pY;                    
uint8	*pAuxX;                 
uint8	*pAuxY;                 
int16	incr;                  
int16	aux_incr;              
uint16	curve_mask;			
uint16	rawX;                  
uint16	rawY;                  
int16	X = 0;                 
int16	Y = 0;                 
int16	dX;                    
int16	dY;                    
int16	auxX;                  
int16	auxY;                  
int16	oldX;                  
int16	oldY;                  

int  outside;
GlyphClass *glyph = t->glyph;

	t->contourOpen = false;
	pointer = pChar + 10;
	
	ContourTreeOffset = (uint16)GET_WORD(pointer);
	
	if (ContourTreeOffset == 0xffff)
		return true;
	pCharOutlineData = pChar + 4 + ContourTreeOffset;
	pointer = pCharOutlineData + 2;
	ContourFlag = (uint16)GET_WORD(pointer);

	if (ContourFlag == 3)
	{	

		if (GET_WORD((pChar + 10)) == 0xFFFF)
			
			return (false);
		pCharOutlineData = pChar + GET_WORD((pChar + 10)) + 4;
	}

	pointer = pCharOutlineData;
	
	nContour = (int16)GET_WORD(pointer);
	pContourTreeData = pCharOutlineData + 4;
	
	for (ii = 0; ii < nContour; ii++, pContourTreeData += 8)
	{
		pointer = pContourTreeData;
		
		outside = (int)pContourTreeData[3];
		if (ContourFlag == 3)
		{	
			XYCoordDataOffset = 6;
			pointer = pChar + GET_WORD((pCharOutlineData + 8*ii + 4)) + 4;
			
			nPoint = (int16)GET_WORD(pointer);
			pointer += XYCoordDataOffset;

			for (jj = 1; jj < nPoint; jj++)
			{
				if (GET_WORD((pointer + 2*jj)) == (nPoint - jj - 1))
					break;
			}
			nAuxPt = (int16)(nPoint - jj - 1);
			if (nAuxPt < 0 || nAuxPt > jj)
			{

#ifdef DEBUG_ALT
				printf("          *** Unable to find auxiliary point count data! ***\n");
#endif

				return(false);
			}

			pXOrg = pointer;  
			pYOrg = pXOrg + (nPoint << 1);  
			nPoint = (int16)jj;	 
		}
		else
		{	
			XYCoordDataOffset = (uint16)GET_WORD(pointer); 
			pointer = pChar + 4 + XYCoordDataOffset;
			nPoint = (int16)GET_WORD(pointer);     
			pointer += 2;
			nAuxPt = (int16)GET_WORD(pointer);     
			pXOrg = pointer + 2;            
			pYOrg = pXOrg + (nPoint << 1);  
		}
		pAuxXOrg = pYOrg + (nPoint << 1); 
		pAuxYOrg = pAuxXOrg + nAuxPt;   
		pX = pXOrg;
		pY = pYOrg;                     
		if (outside)                    
		{
			pAuxX = pAuxXOrg;
			pAuxY = pAuxYOrg;           
			incr = 2;
			aux_incr = 1;               
			curve_mask = 0x8000;
		}
		else                            
		{
			pAuxX = pAuxXOrg + nAuxPt - 1;
			pAuxY = pAuxYOrg + nAuxPt - 1; 
			incr = -2;
			aux_incr = -1;              
			curve_mask = 0x4000;
		}

		
		for (jj = 0; jj <= nPoint; jj++, pX += incr, pY += incr)
		{
			
			if ((jj == nPoint) && (outside))
			{
				
				pX = pXOrg;
				
				pY = pYOrg;
			}

			oldX = X;
			oldY = Y;                   
			rawX = (uint16)GET_WORD(pX);        
			rawY = (uint16)GET_WORD(pY);        
			X = (int16)(rawX & 0x3FFF);
			Y = (int16)(rawY & 0x3FFF);        

			
			if (jj == 0)
			{
				if (t->contourOpen)
					glyph_CloseContour( glyph );
				glyph_AddPoint( glyph, (int32)X + comp_xoff - t->eo_left_reference,
									   (int32)Y + comp_yoff - t->eo_baseline, true  );
				t->contourOpen = true;

				
				if (!outside)
				{
					pX = pXOrg + (nPoint << 1);
					
					pY = pYOrg + (nPoint << 1);
				}
				continue;
			}

			
			if ((X == oldX) && (Y == oldY))
			{
				if ( ContourFlag != 3 && ((rawX & curve_mask) == 0)) 
				{
					pAuxX += aux_incr;  
					pAuxY += aux_incr;  
				}
				continue;
			}

			if ( ContourFlag != 3 && ((rawX & curve_mask) == 0))   
			{
				dX = (int16)((int8 )(*pAuxX)); 
				pAuxX += aux_incr;      
				dY = (int16)((int8 )(*pAuxY)); 
				pAuxY += aux_incr;      
 
				{
					auxX = (int16)(((oldX + X) >> 1) + dX);
					auxY = (int16)(((oldY + Y) >> 1) + dY);
					glyph_AddPoint( glyph,  (int32)oldX + comp_xoff - t->eo_left_reference,
											(int32)oldY + comp_yoff - t->eo_baseline, false );
					glyph_AddPoint( glyph,  (int32)auxX + comp_xoff - t->eo_left_reference,
											(int32)auxY + comp_yoff - t->eo_baseline, false );
					glyph_AddPoint( glyph,  (int32)X + comp_xoff - t->eo_left_reference,
											(int32)Y + comp_yoff - t->eo_baseline, true );
					continue;
				}
			}
			glyph_AddPoint( glyph,  (int32)X + comp_xoff - t->eo_left_reference,
									(int32)Y + comp_yoff - t->eo_baseline, true );
		}

		glyph_CloseContour( glyph );
		t->contourOpen = false;
	}

	return (true);
}


#if NEED_FLIP

static void FlipContourDirection(GlyphClass *glyph)
{
int16	ctr, j;
int16	*oox = 	glyph->oox;
int16	*ooy = 	glyph->ooy;
uint8 	*onCurve = glyph->onCurve;

	for ( ctr = 0; ctr < glyph->contourCount; ctr++ )
	{
		int16	flips, start, end;

		start	= glyph->sp[ctr];
		end		= glyph->ep[ctr];

		flips = (int16)((end - start)/2);
		start++;

		for ( j = 0; j < flips; j++ )
		{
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


uint16 FF_GetAW_PCLClass( void *param1, register uint16 index )
{
register PCLClass *t = (PCLClass *)param1;
int16 setWidth = 0;
uint16 byteCount, charCode, nothing;
uint8 *p;

	if (index < t->NumCharStrings)
	{
		eo_get_char_data((int32)index,
						  0x0008,			
						 (uint8 **)&p,
						 (uint16 *)&byteCount,
						 (uint16 *)&charCode,
						 (uint16 *)&nothing);

		if (p)
			setWidth = eo_get_swidth(p);
	}

	return (uint16)setWidth; 
}

#endif 





