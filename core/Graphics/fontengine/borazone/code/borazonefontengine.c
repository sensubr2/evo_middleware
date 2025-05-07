/* ***************************************************************************

Q U I C K S I L V E R   ( c ) 2 0 0 3   N D S   L t d

Project:        DaVinci III
Component:      Borazone font engine support for daVinci
CVS Module      newdavinci

$Id$

*************************************************************************** */
#ifdef BORAZONEFONT_USED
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
#include "bzfontif.h"

static int32_t borazoneFontEngine_shutDown( void )
{
    /* do nothing */
    return ( ERR_DAVINCI_OK );
}

static int32_t borazoneFontEngine_canRenderFont(void *fontData, uint32_t fontDataLen)
{
    int32_t ret = 1;

    if (fontDataLen == sizeof(borazonefont_data))
    {
        borazonefont_data *bfd = (borazonefont_data *)fontData;

        if (memcmp(bfd->magic, BORAZONE_MAGIC, sizeof(bfd->magic)) == 0)
        {
            ret = 0;
        }
    }

    return ret;
}

static int32_t borazoneFontEngine_registerFont( uint16_t *fontName, uint16_t *fontFamily,
                                      void *fontData, uint32_t fontDataLen,
                                      int32_t isFlashFileData, FontTag *rTag, 
                                      GlyphEncoding *rEncoding,
                                      uint32_t *pointSize)
{
    CORE_FONT corefont;
    borazonefont_data *bfd = (borazonefont_data *)fontData;

    corefont.char_set = bfd->charset;
    corefont.font_type = bfd->fonttype;
    corefont.font_ptr.borazone_font = bfd->font;
    
    /* Register the font with Borazone Font Engine */
    if(bz_load_font(&corefont) == NOT_OK)
        return ERR_DAVINCI_FAILED;

    /* To store the pointer to "borazonefont_data" structure in Font structure maintained by DV3, 
    pass the pointer back to the caller */
    *rTag = (FontTag) bfd;
    *pointSize = bfd->pointsize; 
    *rEncoding = GLYPH_MASK_8;

    return ERR_DAVINCI_OK;
}

static int32_t borazoneFontEngine_unRegisterFont( FontTag tag )
{
    CORE_FONT corefont;
    borazonefont_data *bfd = (borazonefont_data *)tag;

    corefont.char_set = bfd->charset;
    corefont.font_type = bfd->fonttype;
    corefont.font_ptr.borazone_font = bfd->font;

    /* UnRegister the font from Borazone Font Engine */
    if(bz_unload_font(&corefont) == NOT_OK)
        return ERR_DAVINCI_FAILED;
       
    return ERR_DAVINCI_OK;
}


static int32_t borazonefont_render(int32_t pointSize, uint16_t character, Glyph *rGlyph)
{
    Font_Char_Metrics  *FontCharMetrics = NULL;
    int32_t  FontIndex = -1;
    void *scratch;
    int i, j;
    uint8_t *bm = NULL;

    if(pointSize == 20) {
        FontIndex = BZ_TV_DOTUM20_FONT_INDEX;
    } else if(pointSize == 24) {
        FontIndex = BZ_TV_DOTUM24_FONT_INDEX;
    }

    FontCharMetrics = bz_get_font_data(FontIndex,character);

    if(FontCharMetrics != NULL) {
        rGlyph->pixelWidth = FontCharMetrics->width;
        rGlyph->pixelHeight = FontCharMetrics->height;
        rGlyph->bytesPerScanline = rGlyph->pixelWidth;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = rGlyph->pixelHeight;
        rGlyph->yDescent = 0;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = 0;
        rGlyph->xAdvance = FontCharMetrics->advance;

        daVinciHEAP_getScratchSpace(&scratch, NULL);
        rGlyph->bitmapData = scratch;
        if(rGlyph->bitmapData == NULL) {
            return ERR_DAVINCI_NOMEM;
        }

        memset(rGlyph->bitmapData, 0, rGlyph->pixelHeight * rGlyph->bytesPerScanline);

        bm = rGlyph->bitmapData;

        if(FontCharMetrics->data != NULL)
        {
            const uint8_t *d = FontCharMetrics->data;
            for(j = 0; j < rGlyph->pixelHeight; j++)
            {
                for(i = 0; i < rGlyph->pixelWidth; i++)
                {
                    bm[i] = ((d[i/8] >> (7 - (i & 7))) & 1 ? 0xff : 0);
                }
                d += (rGlyph->pixelWidth+7) / 8;                
                bm += rGlyph->bytesPerScanline;
            }
        }
        
    } else {
        return ERR_DAVINCI_NOFONT;
    }

    return ERR_DAVINCI_OK;
}


static int32_t borazoneFontEngine_getGlyph( FontTag tag, uint16_t character,
                                  FontFormatProperties *fontFormatProperties,
                                  ULONG textColor, ULONG textBackColor,
								  Glyph *rGlyph )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    borazonefont_data *bfd = (borazonefont_data *) tag;
    if((fontFormatProperties == NULL) || (rGlyph == NULL))
        return ERR_DAVINCI_BADPARAM;

    if(bfd != NULL)
    {
         ret = borazonefont_render(bfd->pointsize,character,rGlyph);

         if(ret == ERR_DAVINCI_OK) {
            rGlyph->font = tag;
            rGlyph->character = character;
            rGlyph->encoding = GLYPH_MASK_8;
            rGlyph->style = fontFormatProperties->style;
            rGlyph->pointSize = fontFormatProperties->pointSize;
         }
    }

    return ret;
}

static int32_t borazoneFontEngine_releaseGlyph( FontTag tag, Glyph *g )
{
    return ( ERR_DAVINCI_OK );
}

/**
 * Initialise the font engine.
 *
 * @param   memoryInterface instance of the font memory manager interface
 * @return  Some status codes, yet to be defined.
 */
int32_t borazoneFontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface)
{
    fontEngineInterface->pfCanRenderFont = borazoneFontEngine_canRenderFont;
    fontEngineInterface->pfRegisterFont = borazoneFontEngine_registerFont;
    fontEngineInterface->pfUnregisterFont = borazoneFontEngine_unRegisterFont;
    fontEngineInterface->pfPreprocess = NULL;
    fontEngineInterface->pfGetGlyph = borazoneFontEngine_getGlyph;
    fontEngineInterface->pfReleaseGlyph = borazoneFontEngine_releaseGlyph;
    fontEngineInterface->pfShutDown = borazoneFontEngine_shutDown;
    fontEngineInterface->pfGetKerning = NULL;
    fontEngineInterface->pfGetStringGlyph = NULL;
    fontEngineInterface->pfGetStringMetrics = NULL;
    fontEngineInterface->pfGetFontMetrics = NULL;
    fontEngineInterface->pfMapFontToScripts = NULL;
    fontEngineInterface->pfClearFontScriptMaps = NULL;
    fontEngineInterface->pfDefGetScriptID = NULL;
	fontEngineInterface->pfGetMaxAscentAndDecent = NULL;
    fontEngineInterface->pfSetFontProperties  = NULL;
	fontEngineInterface->pfGetGlyphIndexes = NULL;
    fontEngineInterface->pfGetFontId = NULL;
    fontEngineInterface->pfSetUnicodeRangeFont = NULL;
    return ( ERR_DAVINCI_OK );
}
#endif

