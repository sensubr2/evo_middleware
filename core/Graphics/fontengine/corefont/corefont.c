/* ***************************************************************************

Q U I C K S I L V E R   ( c ) 2 0 0 3   N D S   L t d

Project:		DaVinci III
Component:		Core Font support for daVinci
CVS Module		newdavinci

$Id$

*************************************************************************** */

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"

#include "davinciconfig.h"
#include "davinciapi.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "fontengine.h"
#include "corefont.h"

static int32_t corefont_shutDown( void )
{
	/* do nothing */
	return ( ERR_DAVINCI_OK );
}

static int32_t corefont_canRenderFont(void *fontData, uint32_t fontDataLen)
{
	int32_t ret = 1;

	if (fontDataLen == sizeof(corefont_data))
	{
        corefont_data *cfd = fontData;

        if (memcmp(cfd->magic, COREFONT_MAGIC, sizeof(cfd->magic)) == 0)
        {
			ret = 0;
		}
	}

	return ret;
}

/** in this instance a tag is not the same as later, it's a subtag :-) */
static int32_t corefont_registerFont( uint16_t *fontName, uint16_t *fontFamily,
                                      void *fontData, uint32_t fontDataLen,
                                      int32_t isFlashFileData, FontTag *rTag, 
                                      GlyphEncoding *rEncoding,
                                      uint32_t *pointSize)
{
    corefont_data *cfd = fontData;

    *rTag = (FontTag) cfd;
    *pointSize = cfd->pointsize;
    *rEncoding = GLYPH_MASK_8;

    return ERR_DAVINCI_OK;
}

/** in this instance a tag is not the same as later, it's a subtag :-) */
static int32_t corefont_unRegisterFont( FontTag tag )
{
	/* not need to unregister anything here */
	return (ERR_DAVINCI_OK);
}

static int32_t corefont_render(const BM_FONT *bmf, int character_index, Glyph *g,int pointsize)
{
    void *scratch;
    uint8_t *bm;
    int i, j;

	void * ptr = NULL;
	int lines = 0;
    daVinciHEAP_getScratchSpace(&scratch, NULL);

    g->pixelWidth = bmf->char_width[character_index];
    g->pixelHeight = bmf->lines;
    g->bytesPerScanline = g->pixelWidth;
    g->yLeading = 0;
    g->yAscent = /*pointsize;*/g->pixelHeight;  /* Balaguru-FontMetrics - compatible with DV2 */
    g->yDescent =  /*(pointsize * 3)/10; */0;  /* Balaguru-FontMetrics - compatible with DV2  */
    g->yTrailing = 0;
    g->xLeading = 0;
    g->xAdvance = g->pixelWidth;
    g->bitmapData = scratch;

    if(g->bitmapData == NULL)
    {
        return ERR_DAVINCI_NOMEM;
    }

#if 0
    memset(g->bitmapData, 0, g->pixelHeight * g->bytesPerScanline);
#else
#ifdef ENABLE_LP64_SUPPORT
		memset(g->bitmapData, 0, (int32_t)(bmf->char_start_line[character_index] * g->bytesPerScanline)); /* Clear top part */
#else
		memset(g->bitmapData, 0, bmf->char_start_line[character_index] * g->bytesPerScanline); /* Clear top part */
#endif
		ptr = g->bitmapData + g->bytesPerScanline*(bmf->char_start_line[character_index] + bmf->char_lines[character_index]);
		lines = g->pixelHeight  - bmf->char_start_line[character_index] - bmf->char_lines[character_index];
		memset(ptr, 0, g->bytesPerScanline*lines);
#endif
    bm = g->bitmapData + bmf->char_start_line[character_index] * g->bytesPerScanline;

    if(bmf->char_offset[character_index])
    {
        const uint8_t *d = bmf->char_offset[character_index];
        for(j = 0; j < bmf->char_lines[character_index]; j++)
        {
            for(i = 0; i < g->pixelWidth; i++)
            {
                bm[i] = (d[i/8] >> (7 - (i & 7))) & 1 ? 0xff : 0;
            }
            d += (g->pixelWidth+7) / 8;
            bm += g->bytesPerScanline;
        }
    }

    return ERR_DAVINCI_OK;
}

static int32_t corefont_getGlyph( FontTag tag, uint16_t character,
                                 FontFormatProperties *fontFormatProperties,
                                  ULONG textColor, ULONG textBackColor,
								  Glyph *rGlyph )
{
	int32_t ret = ERR_DAVINCI_NOFONT;
    corefont_data *cfd = (corefont_data *) tag;
    int page = character >> 8;
    int character_index = character & 255;
    const BM_FONT *bmf = NULL;

    if((fontFormatProperties == NULL) || (rGlyph == NULL))
        return ERR_DAVINCI_BADPARAM;
    if(page < cfd->pages)
    {
        if(cfd->pages == 1)
        {
            bmf = cfd->font;
        }
        else
        {
            bmf = ((BM_FONT **)cfd->font)[page];
        }
    }
    else
    {
        DBG((CVR_FRQ, MOD_FON, "No page %d in font.", page));
    }

    if(bmf != NULL)
    {
        ret = corefont_render(bmf, character_index, rGlyph,cfd->pointsize);  /* Balaguru-FontMetrics - compatible with DV2 */
        if(ret == ERR_DAVINCI_OK)
        {
            rGlyph->font = tag;
            rGlyph->character = character;
            rGlyph->encoding = GLYPH_MASK_8;
            rGlyph->style = fontFormatProperties->style;
            rGlyph->pointSize = fontFormatProperties->pointSize;
        }
    }

	return ret;
}

static int32_t corefont_releaseGlyph( FontTag tag, Glyph *g )
{
	return ( ERR_DAVINCI_OK );
}

/**
 * Initialise the font engine.
 *
 * @param	memoryInterface	instance of the font memory manager interface
 * @return	Some status codes, yet to be defined.
 */
int32_t corefont_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface)
{
    fontEngineInterface->pfCanRenderFont = corefont_canRenderFont;
    fontEngineInterface->pfRegisterFont = corefont_registerFont;
    fontEngineInterface->pfUnregisterFont = corefont_unRegisterFont;
    fontEngineInterface->pfPreprocess = NULL;
    fontEngineInterface->pfGetGlyph = corefont_getGlyph;
    fontEngineInterface->pfReleaseGlyph = corefont_releaseGlyph;
    fontEngineInterface->pfShutDown = corefont_shutDown;
    fontEngineInterface->pfGetKerning = NULL;
    fontEngineInterface->pfGetStringGlyph = NULL;
    fontEngineInterface->pfGetStringMetrics = NULL;
    fontEngineInterface->pfGetFontMetrics = NULL;
    fontEngineInterface->pfMapFontToScripts = NULL;
    fontEngineInterface->pfClearFontScriptMaps = NULL;
    fontEngineInterface->pfDefGetScriptID = NULL;
	fontEngineInterface->pfGetMaxAscentAndDecent = NULL;
    fontEngineInterface->pfSetFontProperties = NULL;
    fontEngineInterface->pfGetGlyphIndexes = NULL;
    fontEngineInterface->pfGetFontId = NULL;
    fontEngineInterface->pfSetUnicodeRangeFont = NULL;
    return ( ERR_DAVINCI_OK );
}
