/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 3   N D S   L t d

  Project:			DaVinci III
  Component:		Bitmap Font support for daVinci as per ER.TN.289.1a (DME://STA-11323)
  CVS Module		newdavinci

  $Id: BitmapFontEngine.c,v 1.1 2004/12/29 15:03:14 steve Exp $

*************************************************************************** */


#include "type.h"
#include "davinciapi.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "fontengine.h"
#include "corefont.h"

#define EXPECTED_NBF_VERSION	(2)

/* data locations in binary format defined in ER.TN.289.1a3 (DME://STA-11323) */
#define BITMAP_PALETTE_OFFSET	(0x04)
#define BITMAP_CODEPAGE_OFFSET	(0x08)
#define BITMAP_WIDTH_OFFSET		(0x0C)
#define BITMAP_HEIGHT_OFFSET	(0x0D)
#define BITMAP_XOFFSET_OFFSET	(0x0E)
#define BITMAP_YDESCENT_OFFSET	(0x0F)
#define BITMAP_ENCODING_OFFSET	(0x10)
/* 3 reserved bytes after 8bit encoding data */
#define BITMAP_POINTSIZE_OFFSET	(0x14)

#define CODEPAGE_LENGTH_OFFSET	(0x01)
#define CODEPAGE_DATA_OFFSET	(0x04)
#define CODEPAGE_GLYPHS_OFFSET	(0x08)

#define GLYPH_DATAOFFSET_OFFSET	(0x00)
#define GLYPH_WIDTH_OFFSET		(0x03)
#define GLYPH_HEIGHT_OFFSET		(0x04)
#define GLYPH_XADVANCE_OFFSET	(0x05)
#define GLYPH_XOFFSET_OFFSET	(0x06)
#define GLYPH_YDESCENT_OFFSET	(0x07)
#define SIZEOF_CODEPAGE_GLYPH	(0x08)

/* data stored in binary font file is MSB first */
#define READ32(p)	(((*((p)+0) & 0xFF)<<0x18) + ((*((p)+1) & 0xFF)<<0x10) + ((*((p)+2) & 0xFF)<<0x08) + ((*((p)+3) & 0xFF)))
#define READ24(p)	(((*((p)+0) & 0xFF)<<0x10) + ((*((p)+1) & 0xFF)<<0x08) + ((*((p)+2) & 0xFF)))
#define READ8(p)	(*(p) & 0xFF)
/* signed data is stored with sign in highest bit and positive version of number in remaining bits */
#define READ7(p)	((*(p) & 0x7F) * ((*(p) & 0x80) ? -1 : 1))

#define BITMAP_FONT_ENCODING_1BPP_WEIGHT	(0)
#define BITMAP_FONT_ENCODING_2BPP_WEIGHT	(1)
#define BITMAP_FONT_ENCODING_4BPP_WEIGHT	(2)
#define BITMAP_FONT_ENCODING_8BPP_WEIGHT	(3)
#define BITMAP_FONT_ENCODING_1BPP_MASK		(8)
#define BITMAP_FONT_ENCODING_2BPP_MASK		(9)
#define BITMAP_FONT_ENCODING_4BPP_MASK		(10)
#define BITMAP_FONT_ENCODING_8BPP_MASK		(11)

/* ============================================= */

static int32_t bitmapFontEngine_canRenderFont( void *fontData, uint32_t fontDataLen);
static int32_t bitmapFontEngine_registerFont( uint16_t *fontName, uint16_t *fontFamily,
												 void *fontData, uint32_t fontDataLen,
												 int32_t isFlashFileData, FontTag *rTag,
												GlyphEncoding *rEncoding, uint32_t *pointSize );
static int32_t bitmapFontEngine_unRegisterFont( FontTag tag );
static int32_t bitmapFontEngine_getGlyph( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
											 ULONG textColor, ULONG textBackColor,
											 Glyph *rGlyph );

static int32_t bitmapFontEngine_releaseGlyph( FontTag tag, Glyph *rGlyph );
static int32_t bitmapFontEngine_shutDown( void );

/* ============================================= */

/**
 * Initialise the font engine.
 *
 * @param	memoryInterface	instance of the font memory manager interface for use in
 *							this instance - the font subsystem should use this memory
 *							rather than the global heap, or the daVinci heap.
 *							Whereever possible, moveable memory should be used.
 * @return	Some status codes, yet to be defined.
 */
int32_t bitmapFontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
									   DavinciFontEngineInterface *fontEngineInterface)
{
    /* (not interested in dynamic memory here thanks) */

    fontEngineInterface->pfCanRenderFont = bitmapFontEngine_canRenderFont;
    fontEngineInterface->pfRegisterFont = bitmapFontEngine_registerFont;
    fontEngineInterface->pfUnregisterFont = bitmapFontEngine_unRegisterFont;
    fontEngineInterface->pfPreprocess = NULL;
    fontEngineInterface->pfGetGlyph = bitmapFontEngine_getGlyph;
    fontEngineInterface->pfReleaseGlyph = bitmapFontEngine_releaseGlyph;
    fontEngineInterface->pfShutDown = bitmapFontEngine_shutDown;
    fontEngineInterface->pfGetKerning = NULL;
    fontEngineInterface->pfGetStringGlyph = NULL;
    fontEngineInterface->pfGetStringMetrics = NULL;
    fontEngineInterface->pfGetFontMetrics = NULL;
    fontEngineInterface->pfMapFontToScripts = NULL;
    fontEngineInterface->pfClearFontScriptMaps = NULL;
    fontEngineInterface->pfDefGetScriptID = NULL;
	fontEngineInterface->pfGetMaxAscentAndDecent = NULL;	
    fontEngineInterface->pfSetFontProperties = NULL;	
    fontEngineInterface->pfSetUnicodeRangeFont = NULL;
    fontEngineInterface->pfGetGlyphIndexes = NULL;
    fontEngineInterface->pfGetFontId = NULL;
    return ( ERR_DAVINCI_OK );
}

static int32_t bitmapFontEngine_shutDown( void )
{
	/* do nothing */
	return ( ERR_DAVINCI_OK );
}

static int32_t bitmapFontEngine_canRenderFont(void *fontData, uint32_t fontDataLen)
{
	int32_t ret = 1;

	if (fontDataLen > 4)
	{
		uint8_t *font = (uint8_t *)fontData;

		if ((font[0]=='N')
			&& (font[1]=='B')
			&& (font[2]=='F')
			&& (font[3]==EXPECTED_NBF_VERSION))
		{
			ret = 0;
		}
	}

	return ret;
}

/** in this instance a tag is not the same as later, it's a subtag :-) */
static int32_t bitmapFontEngine_registerFont( uint16_t *fontName, uint16_t *fontFamily,
												void *fontData, uint32_t fontDataLen,
												int32_t isFlashFileData, FontTag *rTag,
												GlyphEncoding *rEncoding,
												uint32_t *pointSize)
{
	uint8_t *data = (uint8_t *)((void *)fontData);
	uint8_t font_type_and_encoding = READ8(data + BITMAP_ENCODING_OFFSET);

	if (( font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_WEIGHT )
		|| ( font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_MASK ))
	{
		*rEncoding	= GLYPH_MASK_8;
	}
	else
	{
		*rEncoding	= GLYPH_WEIGHT_8;
	}
	*rTag = (FontTag)fontData;
	*pointSize = READ32(data + BITMAP_POINTSIZE_OFFSET);
	return (ERR_DAVINCI_OK);
}

/** in this instance a tag is not the same as later, it's a subtag :-) */
static int32_t bitmapFontEngine_unRegisterFont( FontTag tag )
{
	/* not need to unregister anything here */
	return (ERR_DAVINCI_OK);
}

/* ============================================= */

/** Upsample glyph data to 8bpp if necessary */
static uint8_t *upsampleGlyphDataTo8bpp( uint8_t *glyph_data, uint8_t font_type_and_encoding, int32_t pixelWidth, int32_t pixelHeight)
{
	static uint8_t		*temporary_glyph_data;
	uint32_t	gsize;
	uint8_t		*p;
	int32_t		x,y;
	uint8_t		*s;
	uint32_t	glyph_bytesPerScanline, temp_bytesPerScanline;

	if ((glyph_data == NULL) || (pixelWidth <= 0) || (pixelHeight <= 0))
	{
		/* urk! */
		return NULL;
	}

	if ( font_type_and_encoding == BITMAP_FONT_ENCODING_8BPP_WEIGHT )
	{
		return glyph_data;			/* already 8 bpp */
	}
	if ( font_type_and_encoding == BITMAP_FONT_ENCODING_8BPP_MASK)
	{
		return glyph_data;			/* ditto */
	}

	/* Glyph needs upsampling */

	daVinciHEAP_getScratchSpace( (void**)&(temporary_glyph_data), (int*)&gsize );

	if ((font_type_and_encoding == BITMAP_FONT_ENCODING_4BPP_WEIGHT)
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_4BPP_MASK))
	{
		/* 4bpp data */
		glyph_bytesPerScanline	=	((pixelWidth / 2) + ((pixelWidth % 2) ? 1 : 0));
	}
	else if ((font_type_and_encoding == BITMAP_FONT_ENCODING_2BPP_WEIGHT)
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_2BPP_MASK))
	{
		/* 2bpp data */
		glyph_bytesPerScanline	=	((pixelWidth / 4) + ((pixelWidth % 4) ? 1 : 0));
	}
	else if ((font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_WEIGHT)
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_MASK))
	{
		/* 1bpp data */
		glyph_bytesPerScanline	=	((pixelWidth / 8) + ((pixelWidth % 8) ? 1 : 0));
	}
	else
	{
		return glyph_data; /* don't know the format, so it's a cop out */
	}

	temp_bytesPerScanline = pixelWidth; /* we're upsampling to 8bpp so pixel width == byte width */

	s = glyph_data;
	p = temporary_glyph_data;

	if (( font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_WEIGHT )
		|| ( font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_MASK ))
	{
		/* 1bpp mask/weight is the same thing */
		for ( y = 0; y < pixelHeight; y ++ )
		{
			for ( x = 0; x < pixelWidth; x+=8 )
			{
				p[x+0] = ( s[x/8] & 0x80 ) ? 255 : 0;
				p[x+1] = ( s[x/8] & 0x40 ) ? 255 : 0;
				p[x+2] = ( s[x/8] & 0x20 ) ? 255 : 0;
				p[x+3] = ( s[x/8] & 0x10 ) ? 255 : 0;
				p[x+4] = ( s[x/8] & 0x08 ) ? 255 : 0;
				p[x+5] = ( s[x/8] & 0x04 ) ? 255 : 0;
				p[x+6] = ( s[x/8] & 0x02 ) ? 255 : 0;
				p[x+7] = ( s[x/8] & 0x01 ) ? 255 : 0;
			}
			p+=temp_bytesPerScanline;
			s+=glyph_bytesPerScanline;
		}
	}
	else if ( font_type_and_encoding == BITMAP_FONT_ENCODING_2BPP_MASK )
	{
		/* 2bpp mask */
		for ( y = 0; y < pixelHeight; y ++ )
		{
			for ( x = 0; x < pixelWidth; x+=4 )
			{
				p[x+0] = ( s[x/4] & 0xC0 ) ? 255 : 0;
				p[x+1] = ( s[x/4] & 0x30 ) ? 255 : 0;
				p[x+2] = ( s[x/4] & 0x0C ) ? 255 : 0;
				p[x+3] = ( s[x/4] & 0x03 ) ? 255 : 0;
			}
			p+=temp_bytesPerScanline;
			s+=glyph_bytesPerScanline;
		}
	} 
	else if ( font_type_and_encoding == BITMAP_FONT_ENCODING_2BPP_WEIGHT )
	{
		/* 2bpp weight mask */
		for ( y = 0; y < pixelHeight; y ++ )
		{
			for ( x = 0; x < pixelWidth; x+=4 )
			{
				p[x+0] = ((s[x/4] & 0xC0) >> 6) * (0xFF / 0x03); /* 0x03 is max 2 bits */
				p[x+1] = ((s[x/4] & 0x30) >> 4) * (0xFF / 0x03);
				p[x+2] = ((s[x/4] & 0x0C) >> 2) * (0xFF / 0x03);
				p[x+3] = (s[x/4] & 0x03) * (0xFF / 0x03);
			}
			p+=temp_bytesPerScanline;
			s+=glyph_bytesPerScanline;
		}
	} 
	else if ( font_type_and_encoding == BITMAP_FONT_ENCODING_4BPP_MASK )
	{
		/* 4bpp mask */
		for ( y = 0; y < pixelHeight; y ++ )
		{
			for ( x = 0; x < pixelWidth; x+=2 )
			{
				p[x+0] = ( s[x/2] & 0xF0 ) ? 255 : 0;
				p[x+1] = ( s[x/2] & 0x0F ) ? 255 : 0;
			}
			p+=temp_bytesPerScanline;
			s+=glyph_bytesPerScanline;
		}
	}
	else if ( font_type_and_encoding == BITMAP_FONT_ENCODING_4BPP_WEIGHT )
	{
		/* 4bpp weight */
		for ( y = 0; y < pixelHeight; y ++ )
		{
			for ( x = 0; x < pixelWidth; x+=2 )
			{
				p[x+0] = ((s[x/2] & 0xF0) >> 4) * (0xFF / 0x0F); /* 0x0F is max 4 bits */
				p[x+1] = (s[x/2] & 0x0F) * (0xFF / 0x0F);
			}
			p+=temp_bytesPerScanline;
			s+=glyph_bytesPerScanline;
		}
	}
	return temporary_glyph_data;
}

/* NB: Binary font format specification defined in ER.TN.289.1a (DME://STA-11323) */
static int32_t bitmapFontEngine_getGlyph( FontTag tag, uint16_t character, FontFormatProperties *fontFormatProperties,
											 ULONG textColor, ULONG textBackColor,
											 Glyph *rGlyph )
{
	int32_t ret = ERR_DAVINCI_NOFONT;

	uint8_t		codepage	= (uint8_t)((character & 0xFF00) >> 8);
	uint8_t		*data;
	uint8_t		*glyph;
	uint8_t		*glyph_data;
	
	uint32_t	codepageindex_offset;
	uint32_t	codepage_offset;

	uint8_t		font_type_and_encoding;
	uint32_t	font_data_length;
	uint32_t	font_data_offset;
	uint32_t	glyph_data_offset;

    if((fontFormatProperties == NULL) || (rGlyph == NULL))
        return ERR_DAVINCI_BADPARAM;

	data = (uint8_t *)((void *)tag);

	codepageindex_offset = READ32(data + BITMAP_CODEPAGE_OFFSET);
	codepage_offset = READ32(data + codepageindex_offset + (codepage * 4));

	font_type_and_encoding = READ8(data + BITMAP_ENCODING_OFFSET);

	if (codepage_offset != 0)
	{
		if ((font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_WEIGHT)		/* NDSCoreBitmap @ 1bpp alpha */
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_MASK)		/* NDSCoreBitmap @ 1bpp mask */
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_2BPP_WEIGHT)		/* NDSCoreBitmap @ 2bpp alpha */
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_2BPP_MASK)		/* NDSCoreBitmap @ 2bpp mask */
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_4BPP_WEIGHT)		/* NDSCoreBitmap @ 4bpp alpha */
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_4BPP_MASK)		/* NDSCoreBitmap @ 4bpp mask */
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_8BPP_WEIGHT)		/* NDSCoreBitmap @ 8bpp alpha */
			|| (font_type_and_encoding == BITMAP_FONT_ENCODING_8BPP_MASK))		/* NDSCoreBitmap @ 8bpp mask */
		{
			font_data_length = READ24(data + codepageindex_offset + codepage_offset + CODEPAGE_LENGTH_OFFSET);
			font_data_offset = READ32(data + codepageindex_offset + codepage_offset + CODEPAGE_DATA_OFFSET);

			glyph = data + codepageindex_offset + codepage_offset + CODEPAGE_GLYPHS_OFFSET + (SIZEOF_CODEPAGE_GLYPH * (character & 0xFF));
			glyph_data_offset = READ24(glyph + GLYPH_DATAOFFSET_OFFSET);

			glyph_data = data + codepageindex_offset + codepage_offset + font_data_offset + glyph_data_offset;

			rGlyph->character			=	character;
			if ((font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_WEIGHT) 
				|| (font_type_and_encoding == BITMAP_FONT_ENCODING_1BPP_MASK))
			{
				/* 1bpp - no point in doing a weight mask */
				rGlyph->encoding		=	GLYPH_MASK_8;
			}
			else 
			{
				/* default to weight mask */
				rGlyph->encoding		=	GLYPH_WEIGHT_8;
			}
			rGlyph->style				=	FONTSTYLE_PLAIN;
			rGlyph->pointSize			=	fontFormatProperties->pointSize;
			rGlyph->yLeading			=	0;
			rGlyph->yTrailing			=	0; /* TODO - fill in yTrailing correctly (Bitstream is yLineGap) */

			if (character == 32) /* special case for space character (used by davinciFM for filling in font metrics) */
			{
				rGlyph->yDescent		=	-1 * (READ7(data + BITMAP_YDESCENT_OFFSET));
				rGlyph->yAscent			=	READ8(data + BITMAP_HEIGHT_OFFSET) - rGlyph->yDescent;
			}
			else
			{
				rGlyph->yDescent		=	-1 * (READ7(glyph + GLYPH_YDESCENT_OFFSET));
				rGlyph->yAscent			=	(READ8(glyph + GLYPH_HEIGHT_OFFSET) - rGlyph->yDescent);
			}

			rGlyph->xAdvance			=	READ7(glyph + GLYPH_XADVANCE_OFFSET);
			rGlyph->xLeading			=	READ7(glyph + GLYPH_XOFFSET_OFFSET);
			rGlyph->pixelWidth			=	READ8(glyph + GLYPH_WIDTH_OFFSET);
			rGlyph->pixelHeight			=	READ8(glyph + GLYPH_HEIGHT_OFFSET);
			/* output is always 8bpp data */
			rGlyph->bytesPerScanline	=	rGlyph->pixelWidth; 
			/* pixel data may need to be upsampled to 8bpp */
			rGlyph->bitmapData			=	upsampleGlyphDataTo8bpp(glyph_data, font_type_and_encoding, rGlyph->pixelWidth, rGlyph->pixelHeight);

			ret = ERR_DAVINCI_OK;
		}
	}

	return ret;
}

static int32_t bitmapFontEngine_releaseGlyph( FontTag tag, Glyph *g )
{
	/* nothing to do here */

	return ( ERR_DAVINCI_OK );
}
