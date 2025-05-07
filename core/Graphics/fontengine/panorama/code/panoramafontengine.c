/* ***************************************************************************

Project:        DaVinci III
Component:      Panorama font engine support for daVinci
CVS Module      newdavinci

*************************************************************************** */
#ifdef PANORAMAFONT_USED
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
#include "panofontif.h"
#include "davinci2d.h"
#include "pano_cfg.h"


static int32_t f_currentAliasing = GLYPH_MASK_8;

static int32_t getCurrentAnatialiasingMode( void );

static int32_t panoramaFontEngine_shutDown( void )
{
    /* do nothing */
    return ( ERR_DAVINCI_OK );
}

static int32_t panoramaFontEngine_canRenderFont(void *fontData, uint32_t fontDataLen)
{
    int32_t ret = 1;

    if (fontDataLen == sizeof(panoramafont_data))
    {
        panoramafont_data *pfd = (panoramafont_data *)fontData;

        if (memcmp(pfd->magic, PANORAMA_MAGIC, sizeof(pfd->magic)) == 0)
        {
            ret = 0;
        }
    }

    return ret;
}

static int32_t panoramaFontEngine_registerFont( uint16_t *fontName, uint16_t *fontFamily,
                                      void *fontData, uint32_t fontDataLen,
                                      int32_t isFlashFileData, FontTag *rTag,
                                      GlyphEncoding *rEncoding,
                                      uint32_t *pointSize)
{
    CORE_FONT corefont;
    panoramafont_data *pfd = (panoramafont_data *)fontData;
    int32_t scriptID = 0;

    corefont.char_set = pfd->charset;
    corefont.font_type = pfd->fonttype;
    corefont.font_ptr.pano_font = pfd->font;

    /* Register the font with panorama Font Engine */
    if(PANORAMA_RegisterFont(&corefont) == NOT_OK)
        return ERR_DAVINCI_FAILED;
    scriptID = PANORAMA_GetScriptID(corefont.font_ptr.pano_font->language_id);
    PANORAMA_MapFontToScript(corefont.font_ptr.pano_font->font_id,scriptID);
    if(pfd->preData != NULL)
    {
        PANORAMA_RegisterPreprocessedData(corefont.font_ptr.pano_font->font_id,pfd->preData);
    }

    /* To store the pointer to "panoramafont_data" structure in Font structure maintained by DV3,
    pass the pointer back to the caller */
    *rTag = (FontTag) pfd;
    *pointSize = pfd->pointsize;
    *rEncoding = f_currentAliasing;

    return ERR_DAVINCI_OK;
}

static int32_t panoramaFontEngine_unRegisterFont( FontTag tag )
{
    CORE_FONT corefont;
    panoramafont_data *pfd = (panoramafont_data *)tag;

    corefont.char_set = pfd->charset;
    corefont.font_type = pfd->fonttype;
    corefont.font_ptr.pano_font = pfd->font;

    /* UnRegister the font from panorama Font Engine */
    if(PANORAMA_UnregisterFont(&corefont) == NOT_OK)
        return ERR_DAVINCI_FAILED;

    return ERR_DAVINCI_OK;
}

static int32_t panoramafont_getStringMetrics(FONT_FORMAT *font,
                                   uint16_t *string,
                                   Glyph *rGlyph)
{
    BITMAP text_bitmap;
    void *scratch;
    int error;
    GlyphMetrics glyphMetrics = { 0 };

    daVinciHEAP_getScratchSpace(&scratch, NULL);
    if(scratch == NULL) {
        return ERR_DAVINCI_NOMEM;
    }
    else
    {
         //memset(scratch, 0, 80*1024);
        text_bitmap.bits_per_pixel = BPP8 ;
        text_bitmap.data = scratch;
    }

    error = PANORAMA_GetStringMetrics ((UBYTE *)string, font, &text_bitmap, 0, NULL, &glyphMetrics);

    if(!error)
    {
        rGlyph->pixelWidth = glyphMetrics.width;
        rGlyph->pixelHeight = glyphMetrics.height;
        rGlyph->bytesPerScanline = glyphMetrics.width;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = glyphMetrics.ascent;
        rGlyph->yDescent = glyphMetrics.descent;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = glyphMetrics.leftSideBearing;
        rGlyph->xAdvance = glyphMetrics.advanceWidth;

        rGlyph->bitmapData = NULL;
        return ERR_DAVINCI_OK;

    }
    return ERR_DAVINCI_FAILED;
}

static int32_t panoramafont_getStringMetricsEx(FONT_FORMAT_TRUECOLOUR *font,
                                   uint16_t *string,
                                   Glyph *rGlyph)
{
    BITMAP text_bitmap;
    void *scratch;
    int error;
    GlyphMetrics glyphMetrics = { 0 };

    daVinciHEAP_getScratchSpace(&scratch, NULL);
    if(scratch == NULL) {
        return ERR_DAVINCI_NOMEM;
    }
    else
    {
         //memset(scratch, 0, 80*1024);
        text_bitmap.bits_per_pixel = BPP8 ;
        text_bitmap.data = scratch;
    }

    error = PANORAMA_GetStringMetrics_TrueColor ((UBYTE *)string, font, &text_bitmap, 0, NULL, &glyphMetrics);

    if(!error)
    {
        rGlyph->pixelWidth = glyphMetrics.width;
        rGlyph->pixelHeight = glyphMetrics.height;
        rGlyph->bytesPerScanline = glyphMetrics.width;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = glyphMetrics.ascent;
        rGlyph->yDescent = glyphMetrics.descent;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = glyphMetrics.leftSideBearing;
        rGlyph->xAdvance = glyphMetrics.advanceWidth;

        rGlyph->bitmapData = NULL;
        return ERR_DAVINCI_OK;

    }
    return ERR_DAVINCI_FAILED;
}


/* Renders whole string */
static int32_t panoramafont_render_string(FONT_FORMAT *font,
                                   uint16_t *string, int32_t fitWidth, uint16_t *suffix, Glyph *rGlyph)
{
    BITMAP text_bitmap;
    int error = ERR_DAVINCI_FAILED;
    
    GlyphMetrics glyphMetrics = {0};
    error = PANORAMA_RenderText((UBYTE *)string, font, &text_bitmap, fitWidth, (UBYTE *)suffix,&glyphMetrics);
    if(error == ERR_DAVINCI_OK)
    {
        rGlyph->pixelWidth = text_bitmap.width;
        rGlyph->pixelHeight = text_bitmap.height;
        rGlyph->bytesPerScanline = rGlyph->pixelWidth;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = glyphMetrics.ascent;
        rGlyph->yDescent = glyphMetrics.descent;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = 0;
        rGlyph->xAdvance = glyphMetrics.advanceWidth; /* ULive01484474 */

        rGlyph->bitmapData = (uint8_t*)text_bitmap.data;
        error =  ERR_DAVINCI_OK;

    }
    return error;
}

static int32_t panoramafont_render_string_trueColor(FONT_FORMAT_TRUECOLOUR *font,
                                   uint16_t *string, int32_t fitWidth, uint16_t *suffix, Glyph *rGlyph)
{
    BITMAP text_bitmap;
    int error = ERR_DAVINCI_FAILED;

    GlyphMetrics glyphMetrics = {0};

    error = PANORAMA_RenderText_TrueColor((UBYTE *)string, font, &text_bitmap, fitWidth, (UBYTE *)suffix,&glyphMetrics);
    if(error == ERR_DAVINCI_OK)
    {
        rGlyph->pixelWidth = text_bitmap.width;
        rGlyph->pixelHeight = text_bitmap.height;
        rGlyph->bytesPerScanline = rGlyph->pixelWidth;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = glyphMetrics.ascent;
        rGlyph->yDescent = glyphMetrics.descent;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = 0;
        rGlyph->xAdvance = glyphMetrics.advanceWidth; /* ULive01484474 */

        rGlyph->bitmapData = (uint8_t*)text_bitmap.data;

        error =  ERR_DAVINCI_OK;
    }

    return error;
}


#if 0
static int32_t panoramafont_render_char(FONT_FORMAT *font, uint16_t uniChar, Glyph *rGlyph)
{
    BITMAP text_bitmap;
    int error = ERR_DAVINCI_FAILED;
    GlyphMetrics glyphMetrics = {0};

    error = PANORAMA_RenderChar(uniChar, font, &text_bitmap, &glyphMetrics);
    
    if(error == ERR_DAVINCI_OK)
    {
        rGlyph->pixelWidth = text_bitmap.width;
        rGlyph->pixelHeight = text_bitmap.height;
        rGlyph->bytesPerScanline = rGlyph->pixelWidth;
        rGlyph->yLeading = 0;
        rGlyph->yAscent = glyphMetrics.ascent;
        rGlyph->yDescent = glyphMetrics.descent;
        rGlyph->yTrailing = 0;
        rGlyph->xLeading = 0;
        rGlyph->xAdvance = glyphMetrics.advanceWidth;

        rGlyph->bitmapData = (uint8_t*)text_bitmap.data;
        error =  ERR_DAVINCI_OK;

    }
    return error;
}
#endif
static int32_t panoramaFontEngine_mapFontToScripts(FontTag tag,DavinciFontScript* scriptList)
{
       panoramafont_data *pfd = NULL;
    CORE_FONT corefont = {0};
    int32_t *scripIDList = scriptList->scriptIDList;
    uint32_t listSize = scriptList->listSize;
    pfd = (panoramafont_data *) tag;
    corefont.font_ptr.pano_font = pfd->font;
    while(listSize)
    {
        PANORAMA_MapFontToScript(corefont.font_ptr.pano_font->font_id,scripIDList[listSize-1]);
        --listSize;
    }
    return ERR_DAVINCI_OK;
}

static int32_t panoramaFontEngine_clearFontScriptMaps(void)
{
    PANORAMA_ClearMapFontToScriptList();
    return ERR_DAVINCI_OK;
}
static int32_t panoramaFontEngine_getScriptID(FontTag tag)
{
    panoramafont_data *pfd = (panoramafont_data *) tag;
    PANORAMA_FONT *pano_font = pfd->font;  
    return PANORAMA_GetScriptID(pano_font->language_id);
}

static int32_t panoramaFontEngine_getStringGlyphTrueColor( FontTag tag, uint16_t *string,
                                  FontFormatProperties *fontFormatProperties, uint32_t fitWidth, uint16_t *suffix,
                                  ULONG textColor, ULONG textBackColor,
                                  Glyph *rGlyph )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    panoramafont_data *pfd = (panoramafont_data *) tag;

    FONT_FORMAT_TRUECOLOUR font_format;
    CORE_FONT corefont;
    FONT_FORMAT_TRUECOLOUR *font = &font_format;

    TextEdgeEffectProperties edgeEffect;

    corefont.char_set = pfd->charset;
    corefont.font_type = pfd->fonttype;
    corefont.font_ptr.pano_font = pfd->font;

    font->core_font = &corefont;

    font->point_size = fontFormatProperties->pointSize;
    font->fg_colour = textColor;
    font->bg_colour = textBackColor;

    edgeEffect = fontFormatProperties->edgeEffect;

    if( (BORDER == fontFormatProperties->edgeEffect.type) || (FONT_STYLE_BORDERED == fontFormatProperties->style) )
    {
       font->font_style = FONT_STYLE_BORDERED;

       font->edgeEffect.boarderColor1 = fontFormatProperties->edgeEffect.boarderColor1;
       font->edgeEffect.boarderThickness_x = fontFormatProperties->edgeEffect.boarderThickness_x;
    }
    else
    {
       font->font_style = 0x00;
    }

    font->justification = 0x00; /* Left */
    font->line_spacing = fontFormatProperties->pointSize;

    if(pfd != NULL)
    {
         ret = panoramafont_render_string_trueColor(&font_format, string, fitWidth, suffix, rGlyph);

         if(ret == ERR_DAVINCI_OK) {
            rGlyph->font = tag;
            rGlyph->character = string[0];        //character;

            rGlyph->encoding = f_currentAliasing;//it should be GLYPH_WEIGHT_32

            rGlyph->style = fontFormatProperties->style;
            rGlyph->pointSize = fontFormatProperties->pointSize;
            rGlyph->edgeEffect.type = fontFormatProperties->edgeEffect.type;
//            rGlyph->encoding = GLYPH_WEIGHT_32;
            rGlyph->edgeEffect          =    edgeEffect;
         }
    }
    return ret;
}

static int32_t panoramaFontEngine_getStringGlyph( FontTag tag, uint16_t *string,
                                  FontFormatProperties *fontFormatProperties, uint32_t fitWidth, uint16_t *suffix,
                                  ULONG textColor, ULONG textBackColor,
                                  Glyph *rGlyph )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    panoramafont_data *pfd = (panoramafont_data *) tag;

    uint32_t pointSize;
    FontStyleFlags style;

    FONT_FORMAT font_format;
    CORE_FONT corefont;
    FONT_FORMAT *font = &font_format;

    pointSize = fontFormatProperties->pointSize;
    style = fontFormatProperties->style;

    corefont.char_set = pfd->charset;
    corefont.font_type = pfd->fonttype;
    corefont.font_ptr.pano_font = pfd->font;

    font->core_font = &corefont;
    font->point_size = pointSize;
    font->fg_colour = 0xFF ; /*textColor;*/
    font->bg_colour = 0x00 ;/*textBackColor;*/
    font->font_style = 0x00; /* 0x01=Normal, 0x02=Bold, 0x04=Italic, 0x08=Underline */
    font->justification = 0x00; /* Left */
    font->line_spacing = pointSize;

    if(pfd != NULL)
    {
         ret = panoramafont_render_string(&font_format, string, fitWidth, suffix, rGlyph);

         if(ret == ERR_DAVINCI_OK) {
            rGlyph->font = tag;
            rGlyph->character = string[0];        //character;
            rGlyph->encoding = f_currentAliasing;
            rGlyph->style = style;
            rGlyph->pointSize = pointSize;
         }
    }
    return ret;
}

static int32_t panoramaFontEngine_getStringMetrics( FontTag tag, uint16_t *string,
                                                      FontFormatProperties *fontFormatProperties,
                                                      ULONG textColor, ULONG textBackColor,
                                                      Glyph *rGlyph )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    panoramafont_data *pfd = (panoramafont_data *) tag;

    FONT_FORMAT font_format;
    CORE_FONT corefont;
    FONT_FORMAT *font = &font_format;

    uint32_t pointSize = fontFormatProperties->pointSize;
    FontStyleFlags style = fontFormatProperties->style;

    corefont.char_set = pfd->charset;
    corefont.font_type = pfd->fonttype;
    corefont.font_ptr.pano_font = pfd->font;

    font->core_font = &corefont;
    font->point_size = pointSize;
    font->fg_colour = 0xFF ; /*textColor;*/
    font->bg_colour = 0x00 ;/*textBackColor;*/
    font->font_style = 0x00; /* 0x01=Normal, 0x02=Bold, 0x04=Italic, 0x08=Underline */
    font->justification = 0x00; /* Left */
    font->line_spacing = pointSize;

    if(pfd != NULL)
    {
         ret = panoramafont_getStringMetrics(&font_format, string, rGlyph);

         if(ret == ERR_DAVINCI_OK) {
            rGlyph->font = tag;
            rGlyph->character = string[0];        //character;
            rGlyph->style = style;
            rGlyph->pointSize = pointSize;
         }
    }
    return ret;
}

static int32_t panoramaFontEngine_getStringMetricsEx( FontTag tag, uint16_t *string,
                                                      FontFormatProperties *fontFormatProperties,
                                                      ULONG textColor, ULONG textBackColor,
                                                      Glyph *rGlyph )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    panoramafont_data *pfd = (panoramafont_data *) tag;

    FONT_FORMAT_TRUECOLOUR font_format;
    CORE_FONT corefont;
    FONT_FORMAT_TRUECOLOUR *font = &font_format;

    corefont.char_set = pfd->charset;
    corefont.font_type = pfd->fonttype;
    corefont.font_ptr.pano_font = pfd->font;

    font->core_font = &corefont;
    font->point_size = fontFormatProperties->pointSize;

    font->fg_colour = textColor ; /*textColor;*/
    font->bg_colour = textBackColor ;/*textBackColor;*/

    if(BORDER == fontFormatProperties->edgeEffect.type)
    {
       font->font_style = FONT_STYLE_BORDERED;

       font->edgeEffect.boarderColor1 = fontFormatProperties->edgeEffect.boarderColor1;
       font->edgeEffect.boarderThickness_x = fontFormatProperties->edgeEffect.boarderThickness_x;
    }
    else
    {
       font->font_style = 0x00;
    }

    font->justification = 0x00; /* Left */
    font->line_spacing = fontFormatProperties->pointSize;

    if(pfd != NULL)
    {
         ret = panoramafont_getStringMetricsEx(&font_format, string, rGlyph);
         if(ret == ERR_DAVINCI_OK) {
            rGlyph->font = tag;
            rGlyph->character = string[0];        //character;
            rGlyph->style = fontFormatProperties->style;
            rGlyph->pointSize = fontFormatProperties->pointSize;
         }
    }
    return ret;
}


static int32_t panoramaFontEngine_getGlyph( FontTag tag, uint16_t character,
                                  FontFormatProperties *fontFormatProperties,
                                  ULONG textColor, ULONG textBackColor,
                                  Glyph *rGlyph )
{
    int32_t ret = ERR_DAVINCI_NOFONT;
#if 0 /* ULive01484474 - Issue with font-list in Panorama */
    panoramafont_data *pfd = (panoramafont_data *) tag;

    FONT_FORMAT font_format;
    CORE_FONT corefont;
    FONT_FORMAT *font = &font_format;
    if(pfd != NULL)
    {
        corefont.char_set = pfd->charset;
        corefont.font_type = pfd->fonttype;
        corefont.font_ptr.pano_font = pfd->font;

        font->core_font = &corefont;
        font->point_size = fontFormatProperties->pointSize;
        font->fg_colour = 0xFF ; /*textColor;*/
        font->bg_colour = 0x00 ;/*textBackColor;*/
        font->font_style = 0x00; /* 0x01=Normal, 0x02=Bold, 0x04=Italic, 0x08=Underline */
        font->justification = 0x00; /* Left */
        font->line_spacing = fontFormatProperties->pointSize;

        ret = panoramafont_render_char(&font_format, character, rGlyph);

         if(ret == ERR_DAVINCI_OK) {
            rGlyph->font = tag;
            rGlyph->character = character;
            rGlyph->style = fontFormatProperties->style;
            rGlyph->pointSize = fontFormatProperties->pointSize;
            rGlyph->encoding = f_currentAliasing;
         }
    }
#else
	uint16_t string[2];
    string[0]  = character;
    string[1]  = 0;
#ifndef ENABLE_TRUE_COLOR_GLYPH
    ret = panoramaFontEngine_getStringGlyph( tag, string,
                                  fontFormatProperties,0, NULL ,
                                  textColor, textBackColor,
                                  rGlyph );
#else
    ret = panoramaFontEngine_getStringGlyphTrueColor( tag, string,
                                  fontFormatProperties,0, NULL ,
                                  textColor, textBackColor,
                                  rGlyph );
#endif

#endif
    return ret;
}


static int32_t panoramaFontEngine_releaseGlyph( FontTag tag, Glyph *g )
{
    return ( ERR_DAVINCI_OK );
}

static int32_t getCurrentAnatialiasingMode(void)
{
    uint32_t osdFormat = DAVINCI_PIXEL_FORMAT_CLUT8 ;

    daVinci2D_GetOSDFormat(&osdFormat);

    if (osdFormat != DAVINCI_PIXEL_FORMAT_CLUT8)
    {
#ifdef ENABLE_TRUE_COLOR_GLYPH
        return GLYPH_WEIGHT_32;
#else
        return GLYPH_WEIGHT_8;
#endif
    }
    else
    {
        return GLYPH_MASK_8;
    }
}

static int32_t panoramaFontEngine_getFontMetrics(FontTag tag, uint32_t pointSize, FontMetrics *fontMetrics)
{
    int32_t ret = ERR_DAVINCI_NOFONT;
    panoramafont_data *pfd = (panoramafont_data *) tag;
    FONT_FORMAT font_format;
    CORE_FONT corefont;
    FONT_FORMAT *font = &font_format;

    corefont.char_set = pfd->charset;
    corefont.font_type = pfd->fonttype;
    corefont.font_ptr.pano_font = pfd->font;

    if(pfd != NULL)
    {
        font->point_size = pointSize;
        font->fg_colour = 0xFF ; /*textColor;*/
        font->bg_colour = 0x00 ;/*textBackColor;*/
        font->font_style = 0x00; /* 0x01=Normal, 0x02=Bold, 0x04=Italic, 0x08=Underline */
        font->justification = 0x00; /* Left */
        font->line_spacing = pointSize;

        PANORAMA_SetFontInfo (corefont.font_ptr.pano_font->font_id,
                                                                corefont.font_ptr.pano_font->language_id,
                                                                corefont.char_set,
                                                                pointSize,
                                                                font->fg_colour,
                                                                font->bg_colour ,
                                                                font->font_style,
                                                                font->justification,
                                                                font->line_spacing);

        fontMetrics->maxAscent = PANORAMA_GetMaxAscent(corefont.font_ptr.pano_font->font_id, pointSize);
        fontMetrics->maxDescent = PANORAMA_GetMaxDescent(corefont.font_ptr.pano_font->font_id, pointSize);
    }
    return ret;
}

static int32_t panoramaFontEngine_getFontID(FontTag tag,int32_t *fontId)
{
    int32_t ret = ERR_DAVINCI_OK;
    panoramafont_data *pfd = (panoramafont_data *) tag;
    PANORAMA_FONT *pano_font = pfd->font;  
    *fontId = pano_font->font_id;
    return ret;
}

/*Sets the unicode Ranges to the panorama font Engine*/
static int32_t panoramaFontEngine_setUnicodeRange(FontTag tag, DavinciFontUnicodeRangeInfo unicodeRangeInfo)
{
    int32_t ret = ERR_DAVINCI_FAILED;
    ret = PANORAMA_SetUnicodeRange(unicodeRangeInfo);
    return ret;
}


/**
 * Initialise the font engine.
 *
 * @param   memoryInterface instance of the font memory manager interface
 * @return  Some status codes, yet to be defined.
 */
int32_t panoramaFontEngine_initialise(FontManagerMemoryInterface *memoryInterface,
                            DavinciFontEngineInterface *fontEngineInterface)
{
    fontEngineInterface->pfCanRenderFont = panoramaFontEngine_canRenderFont;
    fontEngineInterface->pfRegisterFont = panoramaFontEngine_registerFont;
    fontEngineInterface->pfUnregisterFont = panoramaFontEngine_unRegisterFont;
    fontEngineInterface->pfPreprocess = NULL;
    fontEngineInterface->pfGetGlyph = panoramaFontEngine_getGlyph;
    fontEngineInterface->pfReleaseGlyph = panoramaFontEngine_releaseGlyph;
    fontEngineInterface->pfShutDown = panoramaFontEngine_shutDown;
    fontEngineInterface->pfGetKerning = NULL;
#ifdef ENABLE_TRUE_COLOR_GLYPH
    fontEngineInterface->pfGetStringGlyph = panoramaFontEngine_getStringGlyphTrueColor;
    fontEngineInterface->pfGetStringMetrics = panoramaFontEngine_getStringMetricsEx;
#else
    fontEngineInterface->pfGetStringGlyph = panoramaFontEngine_getStringGlyph;
    fontEngineInterface->pfGetStringMetrics = panoramaFontEngine_getStringMetrics;
#endif

    fontEngineInterface->pfGetFontMetrics = panoramaFontEngine_getFontMetrics;
    fontEngineInterface->pfMapFontToScripts = panoramaFontEngine_mapFontToScripts;
    fontEngineInterface->pfClearFontScriptMaps = panoramaFontEngine_clearFontScriptMaps;
    fontEngineInterface->pfDefGetScriptID = panoramaFontEngine_getScriptID;
    fontEngineInterface->pfGetMaxAscentAndDecent = NULL;
    fontEngineInterface->pfSetFontProperties  = NULL;
    fontEngineInterface->pfGetGlyphIndexes = NULL;
    fontEngineInterface->pfGetFontId = panoramaFontEngine_getFontID;
    fontEngineInterface->pfSetUnicodeRangeFont = panoramaFontEngine_setUnicodeRange;
    /* load font engine */
    PANORAMA_LoadFontEngine( );
    f_currentAliasing = getCurrentAnatialiasingMode();
    PANORAMA_SetAntialiasingMode(f_currentAliasing);
    #ifdef GRAPHICS_SET_YALLIGN
    PANORAMA_SetHinting(HINTING_YALIGN);
    #else
    PANORAMA_SetHinting(HINTING_DISABLE);
    #endif
    #ifdef GRAPHICS_SET_AUTO_KERNING
    PANORAMA_SetAutoKerning();
    #endif

    return ( ERR_DAVINCI_OK );
}
#endif
/* PANORAMAFONT_USED */
