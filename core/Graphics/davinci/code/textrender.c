/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : textrender.c
*  Description     : text rendering
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 04-11-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#include <string.h> /*memset*/
#include "genutil.h"
#include "davinci2d.h"
#include "davincifm.h"
#include "textrender.h"

#ifdef COUNT_CACHE_HITS
/* GLYPH CACHE DEBUGS - counting hits /misses etc.. */
int char_cache_hits = 0, char_cache_misses = 0;
int alloc_count = 0, free_count = 0, cached_count = 0;

#define COUNT_CHAR_CACHE_HITS   char_cache_hits++
#define COUNT_CHAR_CACHE_MISS   char_cache_misses++
#define COUNT_ALLOC_COUNT       alloc_count++
#define COUNT_FREE_COUNT        free_count++
#else
#define COUNT_CHAR_CACHE_HITS
#define COUNT_CHAR_CACHE_MISS
#define COUNT_ALLOC_COUNT
#define COUNT_FREE_COUNT
#endif

static void rasterizingARGB32PremultGlyph(uint32_t textColor,uint32_t* tempScanline,uint32_t glyphImageDataSize,uint8_t *data);
static void rasterizingARGB32Glyph(uint32_t textColor, uint32_t* tempScanline,uint32_t glyphImageDataSize, uint8_t *data);
static void rasterizingAxxx4444Glyph(uint32_t textColor,uint32_t glyphImageDataSize, uint16_t* tempScanline, uint8_t *data);
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444  
static void rasterizingXXXA4444Glyph(uint32_t textColor,uint32_t glyphImageDataSize, uint16_t* tempScanline, uint8_t *data);
#endif
static void rasterizingARGB1555Glyph(uint32_t textColor, uint32_t glyphImageDataSize, uint16_t* tempScanline, uint8_t *data);
static BOOLEAN drawBackGroundForText(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t width);
static void moveTextXYCoordinate(DavinciCanvas *canvas, Glyph *glyph, int32_t *x, int32_t *y);
static BOOLEAN doTextClip(DavinciCanvas * canvas, int32_t *x, int32_t *y,
                int32_t *glyphX, int32_t *glyphY, int32_t *glyphWidth, int32_t *glyphHeight );
static void updatePaletteForAntialiasingNormal(DavinciCanvas *canvas,int32_t x,int32_t y,int32_t gx,int32_t gh,uint8_t *inefficientPaletteMap,uint32_t *pal,uint8_t *map,uint32_t *palette);
static void renderAntialiasedDataTo32bitCanvas(DavinciCanvas *canvas,int32_t userX, int32_t userY,uint32_t *clippedData32, int32_t bytesPerScanline,int32_t glyphWidth,int32_t glyphHeight);
static void renderAntialiasedDataTo16bitCanvas(DavinciCanvas *canvas,int32_t userX, int32_t userY,uint16_t *clippedData16, int32_t bytesPerScanline, int32_t glyphWidth,int32_t glyphHeight);
static void renderMonoChromeDataTo32bitCanvas(DavinciCanvas *canvas,uint8_t *data, int32_t userX, int32_t userY,Glyph *glyph, int32_t glyphWidth,int32_t glyphHeight);
static void renderMonoChromeDataTo16bitCanvas(DavinciCanvas *canvas,uint8_t *data, int32_t userX, int32_t userY,Glyph *glyph, int32_t glyphWidth,int32_t glyphHeight);
static void allocateTempBuffer(void *renderedBitmap, void** tempScanline, uint32_t imageDataSize, uint8_t bytesPerPixel, uint8_t *cacheHit,uint8_t enableCache);
static int32_t renderTextForNoBlendMode(DavinciCanvas *canvas,Glyph *glyph,int32_t x, int32_t y,int32_t gx ,int32_t gy ,int32_t gw ,int32_t gh,uint8_t *data);
static void cacheGlyphIfEnabled(Glyph *glyph,void *tempScanline,uint8_t enableCache,uint8_t cacheHit);
static uint32_t findColorInPalette(uint32_t argb);
static void renderMonoChromeDataToCLUTCanvas(uint32_t *pal, uint8_t *map, DavinciCanvas *canvas, int32_t x, int32_t y, int32_t gw, int32_t gh, uint8_t *data, Glyph *glyph);

static uint32_t findColorInPalette(uint32_t argb)
{
    uint8_t reqAlpha = argb >> 24;
    if (reqAlpha == 0)
    {
        return 0;
    }
    return daVinci2D_findColorCore42(argb, NULL);
}

static uint32_t calcAliasColor(uint32_t hi, uint32_t lo, int ratio, int divider)
{
    uint32_t rc = 0;
    int h, l;


    /* alpha */
    h = (int)((hi >> 24)&255); l = (int)((lo >> 24)&255);
    h = (((h - l) * ratio) / divider) + l;
    if (h < 0) h = 0; if (h > 255) h = 255;
    rc = rc | (((uint32_t)h) << 24);

    /* red */
    h = (int)((hi >> 16)&255); l = (int)((lo >> 16)&255);
    h = (((h - l) * ratio) / divider) + l;
    if (h < 0) h = 0; if (h > 255) h = 255;
    rc = rc | (((uint32_t)h) << 16);

    /* green */
    h = (int)((hi >> 8)&255); l = (int)((lo >> 8)&255);
    h = (((h - l) * ratio) / divider) + l;
    if (h < 0) h = 0; if (h > 255) h = 255;
    rc = rc | (((uint32_t)h) << 8);

    /* blue */
    h = (int)((hi)&255); l = (int)((lo)&255);
    h = (((h - l) * ratio) / divider) + l;
    if (h < 0) h = 0; if (h > 255) h = 255;
    rc = rc | (((uint32_t)h));

    return rc;
}

#define calcAliasColor_2_3_ARGB(hi,lo) calcAliasColor(hi,lo,2,3)
#define calcAliasColor_1_3_ARGB(hi,lo) calcAliasColor(hi,lo,1,3)

static void rasterizingARGB32PremultGlyph(uint32_t textColor, uint32_t* tempScanline,uint32_t glyphImageDataSize, uint8_t *data)
{
    uint8_t r=0, g=0, b=0, alphaModified = 0, rModified = 0, gModified = 0, bModified = 0;
    register int32_t i = 0;
    register uint8_t orig_alpha = 0;
    orig_alpha = textColor >> 24;
    r = textColor >> 16; /* Auto ending is used */
    g = textColor >> 8;
    b = textColor;
    for (i = 0; i< (int32_t)glyphImageDataSize; i++)
    {
        alphaModified = ((orig_alpha * data[i]) / 255) ;
        if(orig_alpha)
        {
            rModified = ((r * alphaModified) / orig_alpha);
            gModified = (( g * alphaModified) / orig_alpha);
            bModified = ((b * alphaModified) / orig_alpha);
        }
        tempScanline[i] = shiftLeft24Bits[alphaModified] | shiftLeft16Bits[rModified] | shiftLeft8Bits[gModified] | (bModified);
    }

}

static void rasterizingARGB32Glyph(uint32_t textColor, uint32_t* tempScanline,uint32_t glyphImageDataSize, uint8_t *data)
{
    register uint32_t orig_col = 0;
    register int32_t i = 0;
    register uint8_t orig_alpha = 0;
    orig_col = textColor & 0x00ffffff;          /* seperate alpha, keep RGB in ARGB word */
    orig_alpha = textColor >> 24;
    for (i = 0; i< (int32_t)glyphImageDataSize; i++)
    {
		if(data[i])
			tempScanline[i] = orig_col | (((orig_alpha * data[i]) / 255) << 24);    /* shift byte to alpha position */
		else
			tempScanline[i] = 0;
    }
}
static void rasterizingAxxx4444Glyph(uint32_t textColor,uint32_t glyphImageDataSize, uint16_t* tempScanline, uint8_t *data)
{
    register uint32_t orig_col = 0;
    register int32_t i = 0;
    register uint8_t orig_alpha = 0;
    orig_col = textColor & 0x00000fff;          /* seperate alpha, keep RGB in ARGB word */
    orig_alpha = textColor >> 12;
    for (i=0; i< (int32_t)glyphImageDataSize; i++)
    {
        tempScanline[i] = orig_col | (((orig_alpha * data[i] ) / 255) << 12);    /* shift byte to alpha position */
    }
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444  
static void rasterizingXXXA4444Glyph(uint32_t textColor,uint32_t glyphImageDataSize, uint16_t* tempScanline, uint8_t *data)
{
    register uint32_t originalColor = 0;
    register int32_t i = 0;
    register uint8_t originalAlpha = 0;
    originalColor = textColor & 0x0000fff0;          /* seperate alpha, keep RGB in ARGB word */
    originalAlpha = textColor & 0x0000000f;
    for (i=0; i< (int32_t)glyphImageDataSize; i++)
    {
        tempScanline[i] = originalColor | ((originalAlpha * data[i]) / 255);    /* shift byte to alpha position */
    }
}
#endif

static void rasterizingARGB1555Glyph(uint32_t textColor, uint32_t glyphImageDataSize, uint16_t* tempScanline, uint8_t *data)
{
    register uint16_t i = 0;                   
    /* convert glyph data to native OSD Format */
    for (i=0; i< glyphImageDataSize; i++)
    {
        tempScanline[i] = (data[i]>0x80)?textColor:0;
    }
}

static BOOLEAN drawBackGroundForText(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t width)
{
    uint32_t clip_x = 0, clip_y = 0, clip_w = 0, clip_h = 0;
#ifdef DAVINCI_FONT_BASELINE
    clip_y = y-canvas->currentFont->metrics.ascent;
#else
    clip_y = y;
#endif
    clip_x = x;
    clip_w = width;
    clip_h = canvas->currentFont->metrics.ascent + canvas->currentFont->metrics.descent;
    if(clipRect(canvas, (int32_t *)&clip_x, (int32_t *)&clip_y, (int32_t *)&clip_w, (int32_t *)&clip_h))
    {
        canvas->driver->pfFill2D(canvas, clip_x, clip_y, clip_w, clip_h, canvas->textBackColor);
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}
static void  moveTextXYCoordinate(DavinciCanvas *canvas, Glyph *glyph, int32_t *x, int32_t *y)
{
    *y-=glyph->yLeading;
#ifdef DAVINCI_FONT_BASELINE
    *y-=glyph->yAscent;
#else
    *y += canvas->currentFont->metrics.ascent - glyph->yAscent; 
#endif
    *x += glyph->xLeading;

}
static BOOLEAN doTextClip(DavinciCanvas * canvas, int32_t *x, int32_t *y,
                int32_t *glyphX, int32_t *glyphY, int32_t *glyphWidth, int32_t *glyphHeight )
{
    int32_t diff = 0;
    if (*x > canvas->boundsX2) return FALSE;
    if (*y > canvas->boundsY2) return FALSE;
    if ((*x+*glyphWidth) < canvas->boundsX) return FALSE;
    if ((*y+*glyphHeight) < canvas->boundsY) return FALSE;

    /* At least part of the glyph should be visible (I think) */

    if (*x < canvas->boundsX)
    {
        diff = canvas->boundsX - *x;
        *glyphX += diff;
        *x  += diff;
        *glyphWidth -= diff;
    }

    if (*y < canvas->boundsY)
    {
        diff =  canvas->boundsY - *y;
        *glyphY += diff;
        *y  += diff;
        *glyphHeight -= diff;
    }

    if ((*x+*glyphWidth) > canvas->boundsX2 + 1)
    {
        diff = (*x + *glyphWidth) - (canvas->boundsX2 + 1);
        *glyphWidth -= diff;
    }

    if ((*y+*glyphHeight) > canvas->boundsY2 + 1)
    {
        diff = (*y + *glyphHeight) - (canvas->boundsY2 + 1);
        *glyphHeight -= diff;
    }
    return TRUE;
}
static void updatePaletteForAntialiasingNormal(DavinciCanvas *canvas,int32_t x,int32_t y,int32_t gx,int32_t gh,uint8_t *inefficientPaletteMap,uint32_t *pal,uint8_t *map,uint32_t *palette)
{
    uint32_t light=0,darkest=0,i=0,pixfmt=0;
    
    light  = canvas->driver->pfToARGBColor(canvas, canvas->textColor);

    if(canvas->textMode & TEXTMODE_OPAQUE)
    {
        darkest = canvas->driver->pfToARGBColor(canvas, canvas->textBackColor);
    }
    else
    {
        int bpp = canvas->driver->pfBytesPerPixel();
        int bx = x + gx / 2;
        int by = y + gh / 2;
        void *bg;
        canvas->driver->pfGetPointer(canvas, bx, by, &bg, canvas);
        if(pixfmt == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED)
            darkest = *(uint32_t*)bg;
        else if(bpp == 1)
            darkest = canvas->driver->pfToARGBColor(canvas, *(uint8_t*)bg);
        else if(bpp == 2)
            darkest = canvas->driver->pfToARGBColor(canvas, *(uint16_t*)bg);
        else if(bpp == 4)
            darkest = canvas->driver->pfToARGBColor(canvas, *(uint32_t*)bg);
        else
            darkest = 0;
        canvas->driver->pfReleasePointer(canvas);
    }

    if(darkest >> 24 != 0xff)
    {
        int a = darkest >> 24;
        int r = (darkest >> 16) & 0xff;
        int g = (darkest >> 8) & 0xff;
        int b = darkest & 0xff;
        int lr = (light >> 16) & 0xff;
        int lg = (light >> 8) & 0xff;
        int lb = light & 0xff;
        int ia = 255 - a;
        r = ( (a * r) + (ia * lr) ) / 255;
        g = ( (a * g) + (ia * lg) ) / 255;
        b = ( (a * b) + (ia * lb) ) / 255;
        darkest = (a << 24) | (r << 16) | (g << 8) | b;
    }

    for(i = 1; i < 16; i++)
    {
        uint32_t clr = calcAliasColor(light, darkest, i, 16);
        int ix16 = i * 16;  /* Pre-calculated value, used for optimisation */
        if (pixfmt == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED ||pixfmt == DAVINCI_PIXEL_FORMAT_AYUV || pixfmt == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT || pixfmt == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED || pixfmt == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED)
        {
            int j;
            for(j = 0; j < 16; j++)
                palette[ix16 + j] = clr;
        }
        else
        {
            clr = findColorInPalette(clr);
            memset(inefficientPaletteMap + ix16 /* (i * 256/16) */, clr, 16 /* (256/16) */);
        }
    }

    if(pixfmt == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED ||pixfmt == DAVINCI_PIXEL_FORMAT_AYUV || pixfmt == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT || pixfmt == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED || pixfmt == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED)
    {
        memset(palette, 0, 16 * sizeof(palette[0]));
        palette[255] = light;
        pal = palette;
    }
    else
    {
        memset(inefficientPaletteMap, 0, 16);
        inefficientPaletteMap[255] = findColorInPalette(light);
        map = inefficientPaletteMap;
    }
}

static void renderAntialiasedDataTo32bitCanvas(DavinciCanvas *canvas,int32_t userX, int32_t userY,uint32_t *clippedData32, int32_t bytesPerScanline,int32_t glyphWidth,int32_t glyphHeight)
{
    int32_t i = 0, copymode = 0, replaceZeroColor = 0;
    if (canvas->enableTextAliasing == ANTIALIASING_ENHANCED)
    {
        copymode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
        replaceZeroColor = 0;
    }
    else
    {
        copymode = WRITEIMAGELINEMODE_TRANSP_BLEND;
        replaceZeroColor = TRANSPARENT_BLEND_TOTALLY_OPAQUE;
    }
    /* blast it on to the screen */
    for(i = 0; i < glyphHeight; i++)
    {
        canvas->driver->pfWriteImageLine(canvas, userX, userY++, glyphWidth, &clippedData32[i*bytesPerScanline],copymode,replaceZeroColor);
    }
}

static void renderAntialiasedDataTo16bitCanvas(DavinciCanvas *canvas,int32_t userX, int32_t userY,uint16_t *clippedData16, int32_t bytesPerScanline, int32_t glyphWidth,int32_t glyphHeight)
{
    int32_t i = 0, copymode = 0, replaceZeroColor = 0;
    if (canvas->enableTextAliasing == ANTIALIASING_ENHANCED)
    {
        copymode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
        replaceZeroColor = 0;
    }
    else
    {
        copymode = WRITEIMAGELINEMODE_TRANSP_BLEND;
        replaceZeroColor = TRANSPARENT_BLEND_TOTALLY_OPAQUE;
    }
    /* blast it on to the screen */
    for(i = 0; i < glyphHeight; i++)
    {
        canvas->driver->pfWriteImageLine(canvas, userX, userY++, glyphWidth, &clippedData16[i*bytesPerScanline],copymode,replaceZeroColor);
    }
}

static void renderMonoChromeDataTo32bitCanvas(DavinciCanvas *canvas,uint8_t *data, int32_t userX, int32_t userY,Glyph *glyph, int32_t glyphWidth,int32_t glyphHeight)
{
    register uint32_t textColor = 0;
    register uint32_t textBackColor = 0;
    uint32_t *pdata32 = NULL;     
    daVinciHEAP_getScratchSpace((void**)&pdata32, NULL);
    textColor = canvas->textColor;
    if((canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
        textBackColor = canvas->textBackColor;
    else
        textBackColor = 0;
    while (glyphHeight != 0)
    {
        register int32_t i = 0;
        /*  Take alpha from the data and generate truecolour data */
        for(i= 0; i<glyphWidth; i++)
        {
            pdata32[i] = (data[i])? textColor:textBackColor;
        }
        canvas->driver->pfWriteImageLine(canvas, userX, userY++, glyphWidth , pdata32, WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0);
        data += glyph->bytesPerScanline;
        glyphHeight--;
    }
}

static void renderMonoChromeDataTo16bitCanvas(DavinciCanvas *canvas,uint8_t *data, int32_t userX, int32_t userY,Glyph *glyph, int32_t glyphWidth,int32_t glyphHeight)
{
    register uint32_t textColor = 0;
    register uint32_t textBackColor = 0;
    uint16_t *pdata16 = NULL;  
    daVinciHEAP_getScratchSpace((void**)&pdata16, NULL);
    textColor = canvas->textColor;
    if((canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
        textBackColor = canvas->textBackColor;
    else
        textBackColor = 0;
    while (glyphHeight != 0)
    {
        register int32_t i = 0;
        /*  Take alpha from the data and generate truecolour data */
        for(i= 0; i < glyphWidth; i++)
        {
            pdata16[i] = (data[i])? textColor:textBackColor;
        }
        canvas->driver->pfWriteImageLine(canvas, userX, userY++, glyphWidth, pdata16, WRITEIMAGELINEMODE_COPY_NON_TRANSP, 0);
        data += glyph->bytesPerScanline;
        glyphHeight--;
    }
}

static void allocateTempBuffer(void *renderedBitmap, void** tempScanline, uint32_t imageDataSize, uint8_t bytesPerPixel, uint8_t *cacheHit,uint8_t enableCache)
{
    
    if(renderedBitmap == NULL || enableCache == 0)
    {
        *tempScanline = daVinciHEAP_allocate((imageDataSize * bytesPerPixel), DAVINCI_HEAP_USER_FONT_MANAGER);
        COUNT_ALLOC_COUNT;
        COUNT_CHAR_CACHE_MISS;
    }
    else if(renderedBitmap != NULL )
    {
        /* Bitmap is cached, so re-use the cached bitmap */
        *tempScanline = renderedBitmap;
        *cacheHit = TRUE;
        COUNT_CHAR_CACHE_HITS;
    }
}

static int32_t renderTextForNoBlendMode(DavinciCanvas *canvas,Glyph *glyph,int32_t x, int32_t y,int32_t gx ,int32_t gy ,int32_t gw ,int32_t gh,uint8_t *data)
{
    int32_t i = 0;
    data += (gy * glyph->bytesPerScanline);
    data += gx;
    for(i = 0; i < gh; i++)
    {
        canvas->driver->pfWriteImageLine(canvas, x, y++, gw, &data[i*glyph->bytesPerScanline],WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA,canvas->textColor);
    }
    return ERR_DAVINCI_OK;
}

static void cacheGlyphIfEnabled(Glyph *glyph,void *tempScanline,uint8_t enableCache,uint8_t cacheHit)
{
#ifdef GRAPHICS_GLYPH_CACHE_L1
    if( enableCache == 1)
    {
        if(!cacheHit) /* Cache miss */
        {
            /* cache enabled and this time cache miss so, Add bitmap to the cache */
            addCachedBitmapGlyph(glyph->font, glyph->character, glyph->pointSize,
                                   glyph->style,
                                   glyph->textColor,
                                   glyph->textBackColor,
                                   tempScanline,glyph->fontId);
        }
    }
    else /* Cache disabled */
#endif
    {
        daVinciHEAP_free(tempScanline);
        COUNT_FREE_COUNT;
    }
}

int32_t renderGlyphARGB1555(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enableCache)
{
    int32_t rc = ERR_DAVINCI_OK;
    int32_t gx = 0, gy = 0, gw = 0, gh = 0;
    static uint8_t inefficientPaletteMap[256] = {0}, *map = NULL;
    uint32_t *pal = NULL;
    uint32_t firstGlyph= 0;
    uint8_t *data = NULL;
    static uint32_t optimisedRender = FALSE;
    void * renderedBitmap = NULL;
    uint8_t  cacheHit = FALSE, isClipped = FALSE;

#ifdef GRAPHICS_GLYPH_CACHE_L1
    renderedBitmap = glyph->rendered_bitmap;
#else
    renderedBitmap = NULL;
    /* Always disable bitmap caching if GRAPHICS_GLYPH_CACHE_L1 is disabled (ie., not defined) */
    enableCache = 0;
#endif

    if(width != 0)
    {
        firstGlyph = 1;
        optimisedRender = FALSE;
    }

    /* render background for opaque text */
    if (firstGlyph && (canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
    {
        if(width == USE_GLYPH_WIDTH) /* Take width from glyph; This is used by word glyphs */
        {
            width = MAX_VAL(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - overlap;
        }
        isClipped = drawBackGroundForText(canvas, x + overlap, y, width);
        if((isClipped == FALSE))
        {
            return ERR_DAVINCI_OK;
        }
    }
    
    if ((glyph->pixelWidth == 0) || (glyph->pixelHeight == 0))
    {
        return ERR_DAVINCI_OK;      /* quick and easy! */
    }

    moveTextXYCoordinate(canvas, glyph, &x, &y);

    gx = 0;
    gy = 0;
    gw = glyph->pixelWidth;
    gh = glyph->pixelHeight;

    isClipped = doTextClip(canvas, &x, &y, &gx, &gy, &gw, &gh);

    if ( (isClipped == FALSE) || (gw <= 0) || (gh <= 0) )
    {
        return ERR_DAVINCI_OK;
    }

    data = glyph->bitmapData;

    if((canvas->textMode & TEXT_MODE_NO_BLEND) == TEXT_MODE_NO_BLEND)
    {
        return renderTextForNoBlendMode(canvas,glyph,x,y,gx,gy,gw,gh,data);  
    }
    /*antialiased rendering*/
    if (glyph->encoding & GLYPH_WEIGHT_8)
    {
        if ((canvas->enableTextAliasing == ANTIALIASING_ENHANCED) ||
            (canvas->enableTextAliasing == ANTIALIASING_ENHANCED_BLEND) ||
            (canvas->enableTextAliasing == ANTIALIASING_NORMAL))
        {
            uint16_t *tempScanline = NULL,*clippedData = NULL;
            uint32_t glyphImageDataSize = 0;
            glyphImageDataSize = glyph->pixelHeight * glyph->bytesPerScanline;
            
            allocateTempBuffer(renderedBitmap,(void**)&tempScanline, glyphImageDataSize,canvas->driver->pfBytesPerPixel(),&cacheHit,enableCache);

            if(tempScanline == NULL)
            {
                return ERR_DAVINCI_NOMEM;
            }
            if(!cacheHit) /* Cache miss */
            {
                /* Convert the glyph to ARGB1555 format */
                rasterizingARGB1555Glyph(canvas->textColor, glyphImageDataSize, tempScanline, data);
            }

            clippedData = tempScanline;                   
            clippedData += (gy * glyph->bytesPerScanline);
            clippedData += gx;
            renderAntialiasedDataTo16bitCanvas(canvas, x, y, clippedData, glyph->bytesPerScanline, gw, gh);
            cacheGlyphIfEnabled(glyph,(void *)tempScanline,enableCache,cacheHit);
            tempScanline = NULL;
            clippedData = NULL;
            return ERR_DAVINCI_OK;
        }
        else
        {
            uint32_t light = canvas->driver->pfToARGBColor(canvas, canvas->textColor);
            light = findColorInPalette(light);
            memset(inefficientPaletteMap, 0, 128);
            memset(inefficientPaletteMap + 128, light, 128);
            map = inefficientPaletteMap;
        }
    }
    else if(firstGlyph)
    {
        uint32_t light = canvas->driver->pfToARGBColor(canvas, canvas->textColor);
        light = findColorInPalette(light);
        memset(inefficientPaletteMap, light, 256);
        inefficientPaletteMap[0] = 0;
        map = inefficientPaletteMap;
    }
    data += (gy * glyph->bytesPerScanline);
    data += gx;
    /*non antialiased rendering*/
    if(optimisedRender)
    {
       renderMonoChromeDataTo16bitCanvas(canvas,data,x,y,glyph, gw,gh);
    }
    else
    {
        while (gh != 0)
        {
            canvas->driver->pfWriteScanLine8BPP(canvas, x, y++, data, gw /* glyph->pixelWidth? */, map, pal,WRITEIMAGELINEMODE_COPY_NON_TRANSP);
            data += glyph->bytesPerScanline;
            gh--;
        }
    }
    return rc;
}

int32_t renderGlyphAxxx4444(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enableCache)
{
    int32_t rc = ERR_DAVINCI_OK;
    int32_t gx = 0, gy = 0, gw = 0, gh = 0;
    uint32_t firstGlyph= 0;
    uint8_t *data = NULL;
    void * renderedBitmap = NULL;
    uint8_t  cacheHit = FALSE,isClipped = FALSE;

#ifdef GRAPHICS_GLYPH_CACHE_L1
    renderedBitmap = glyph->rendered_bitmap;
#else
    /* Always disable bitmap caching if GRAPHICS_GLYPH_CACHE_L1 is disabled (ie., not defined) */
    enableCache = 0;
#endif

    if(width != 0)
    {
        firstGlyph = 1;
    }

    /* render background for opaque text */
    if (firstGlyph && (canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
    {
        if(width == USE_GLYPH_WIDTH) /* Take width from glyph; This is used by word glyphs */
        {
            width = MAX_VAL(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - overlap;
        }
        isClipped = drawBackGroundForText(canvas, x + overlap, y, width);
        if((isClipped == FALSE))
        {
            return ERR_DAVINCI_OK;
        }
    }

    if ((glyph->pixelWidth == 0) || (glyph->pixelHeight == 0))
    {
        return ERR_DAVINCI_OK;      /* quick and easy! */
    }

    moveTextXYCoordinate(canvas, glyph, &x, &y);

    gx = 0;
    gy = 0;
    gw = glyph->pixelWidth;
    gh = glyph->pixelHeight;

    isClipped = doTextClip(canvas, &x, &y, &gx, &gy, &gw, &gh);

    if ( (isClipped == FALSE) || (gw <= 0) || (gh <= 0) )
    {
        return ERR_DAVINCI_OK;
    }

    data = glyph->bitmapData;
    
    if((canvas->textMode & TEXT_MODE_NO_BLEND) == TEXT_MODE_NO_BLEND)
    {
        return renderTextForNoBlendMode(canvas,glyph,x,y,gx,gy,gw,gh,data); 
    }
    if(glyph->encoding == GLYPH_WEIGHT_8)/*antialiased mode*/
    {
        if (((canvas->enableTextAliasing == ANTIALIASING_ENHANCED) ||
            (canvas->enableTextAliasing == ANTIALIASING_ENHANCED_BLEND)))
        {
            uint16_t *tempScanline = NULL, *clippedData = NULL;
            uint32_t glyphImageDataSize = 0;
            glyphImageDataSize = glyph->pixelHeight * glyph->bytesPerScanline;

            allocateTempBuffer(renderedBitmap,(void**)&tempScanline, glyphImageDataSize,canvas->driver->pfBytesPerPixel(),&cacheHit,enableCache);

            if(tempScanline == NULL)
            {
                return ERR_DAVINCI_NOMEM;
            }

            if(!cacheHit)/* Cache miss, so construct data */
            {
                /* Convert the glyph to Axxx4444 format */
                rasterizingAxxx4444Glyph(canvas->textColor, glyphImageDataSize, tempScanline, data);
            }
            clippedData = tempScanline;
            clippedData += (gy * glyph->bytesPerScanline);
            clippedData += gx;
            renderAntialiasedDataTo16bitCanvas(canvas, x, y, clippedData, glyph->bytesPerScanline, gw, gh);
            cacheGlyphIfEnabled(glyph,(void*)tempScanline,enableCache,cacheHit);
            tempScanline = NULL;
            clippedData = NULL;
            return ERR_DAVINCI_OK;
        }
    }
    data += (gy * glyph->bytesPerScanline);
    data += gx;
    /*non antialiased mode*/
    renderMonoChromeDataTo16bitCanvas(canvas, data, x, y, glyph, gw, gh);

    return rc;
}

/* ***********************************************************************************************************************************
*  Function Name : renderGlyphXXXA4444  
*  Description      : Draw Glyph in RGBA4444 format
*  Returns           : Appropriate Davinci Error Code
*********************************************************************************************************************************** */
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444  
int32_t renderGlyphXXXA4444(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enableCache)
{
    int32_t rc = ERR_DAVINCI_OK;
    int32_t gx = 0, gy = 0, gw = 0, gh = 0;
    uint32_t firstGlyph= 0;
    uint8_t *data = NULL;
    void * renderedBitmap = NULL;
    uint8_t  cacheHit = FALSE,isClipped = FALSE;

#ifdef GRAPHICS_GLYPH_CACHE_L1
    renderedBitmap = glyph->rendered_bitmap;
#else
    /* Always disable bitmap caching if GRAPHICS_GLYPH_CACHE_L1 is disabled (ie., not defined) */
    enableCache = 0;
#endif

    if(width != 0)
    {
        firstGlyph = 1;
    }

    /* render background for opaque text */
    if (firstGlyph && (canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
    {
        if(width == USE_GLYPH_WIDTH) /* Take width from glyph; This is used by word glyphs */
        {
            width = MAX_VAL(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - overlap;
        }
        isClipped = drawBackGroundForText(canvas, x + overlap, y, width);
        if (isClipped == FALSE)
        {
            return ERR_DAVINCI_OK;
        }
    }

    if ((glyph->pixelWidth == 0) || (glyph->pixelHeight == 0))
    {
        return ERR_DAVINCI_OK;      /* quick and easy! */
    }

    moveTextXYCoordinate(canvas, glyph, &x, &y);

    gx = 0;
    gy = 0;
    gw = glyph->pixelWidth;
    gh = glyph->pixelHeight;

    isClipped = doTextClip(canvas, &x, &y, &gx, &gy, &gw, &gh);

    if ( (isClipped == FALSE) || (gw <= 0) || (gh <= 0) )
    {
        return ERR_DAVINCI_OK;
    }

    data = glyph->bitmapData;
    
    if((canvas->textMode & TEXT_MODE_NO_BLEND) == TEXT_MODE_NO_BLEND)
    {
        return renderTextForNoBlendMode(canvas,glyph,x,y,gx,gy,gw,gh,data); 
    }
    if(glyph->encoding == GLYPH_WEIGHT_8)/*antialiased mode*/
    {
        if (((canvas->enableTextAliasing == ANTIALIASING_ENHANCED) ||
            (canvas->enableTextAliasing == ANTIALIASING_ENHANCED_BLEND)))
        {
            uint16_t *tempScanline = NULL, *clippedData = NULL;
            uint32_t glyphImageDataSize = 0;
            glyphImageDataSize = glyph->pixelHeight * glyph->bytesPerScanline;

            allocateTempBuffer(renderedBitmap,(void**)&tempScanline, glyphImageDataSize,canvas->driver->pfBytesPerPixel(),&cacheHit,enableCache);

            if(tempScanline == NULL)
            {
                return ERR_DAVINCI_NOMEM;
            }

            if(!cacheHit)/* Cache miss, so construct data */
            {
                /* Convert the glyph to RGBA4444 format */
                rasterizingXXXA4444Glyph(canvas->textColor, glyphImageDataSize, tempScanline, data);
            }
            clippedData = tempScanline;
            clippedData += (gy * glyph->bytesPerScanline);
            clippedData += gx;
            renderAntialiasedDataTo16bitCanvas(canvas, x, y, clippedData, glyph->bytesPerScanline, gw, gh);
            cacheGlyphIfEnabled(glyph,(void*)tempScanline,enableCache,cacheHit);
            tempScanline = NULL;
            clippedData = NULL;
            return ERR_DAVINCI_OK;
        }
    }
    data += (gy * glyph->bytesPerScanline);
    data += gx;
    /*non antialiased mode*/
    renderMonoChromeDataTo16bitCanvas(canvas, data, x, y, glyph, gw, gh);

    return rc;
}
#endif

int32_t renderGlyph(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enableCache)
{
    int32_t rc = ERR_DAVINCI_OK;
    int32_t gx = 0, gy = 0, gw = 0, gh = 0;
    static uint8_t inefficientPaletteMap[256] = {0},*map = NULL;
    uint8_t *data = NULL;
    uint32_t *pal = NULL;
    static uint32_t optimisedRender = FALSE;
    void * renderedBitmap = NULL;
    uint8_t  cacheHit = FALSE,isClipped = FALSE;
    uint32_t firstGlyph= 0, palette[256] = {0},pixfmt = canvas->driver->pfGetPixelFormat();
#ifdef GRAPHICS_GLYPH_CACHE_L1
    renderedBitmap = glyph->rendered_bitmap;
#else
    /* Always disable bitmap caching if GRAPHICS_GLYPH_CACHE_L1 is disabled (ie., not defined) */
    enableCache = 0;
#endif

    if(width != 0)
    {
        firstGlyph = 1;
        optimisedRender = FALSE;
    }
    /* render background for opaque text */
    if (firstGlyph && (canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
    {
        if(width == USE_GLYPH_WIDTH) /* Take width from glyph; This is used by word glyphs */
        {
            width = MAX_VAL(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - overlap;
        }
        isClipped = drawBackGroundForText(canvas, x + overlap, y, width);
        if ((isClipped == FALSE))
        {
            return ERR_DAVINCI_OK;
        }
    }
    if(firstGlyph)
    {
        if(pixfmt != DAVINCI_PIXEL_FORMAT_CLUT8)
        {
          optimisedRender = TRUE;
        }
        else
        {
            uint32_t light = canvas->driver->pfToARGBColor(canvas, canvas->textColor);
            light = findColorInPalette(light);
            memset(inefficientPaletteMap, light, 256);
            inefficientPaletteMap[0] = 0;
            map = inefficientPaletteMap;
        }
    }
    if ((glyph->pixelWidth == 0) || (glyph->pixelHeight == 0))
    {
        return ERR_DAVINCI_OK;      /* quick and easy! */
    }
    moveTextXYCoordinate(canvas, glyph, &x, &y);
    gx = 0;
    gy = 0;
    gw = glyph->pixelWidth;
    gh = glyph->pixelHeight;
    isClipped = doTextClip(canvas, &x, &y, &gx, &gy, &gw, &gh);
    if ( (isClipped == FALSE) || (gw <= 0) || (gh <= 0) )
    {
        return ERR_DAVINCI_OK;
    }
    data = glyph->bitmapData;
    if((canvas->textMode & TEXT_MODE_NO_BLEND) == TEXT_MODE_NO_BLEND)
    {
        return renderTextForNoBlendMode(canvas,glyph,x,y,gx,gy,gw,gh,data); 
    }
    /*creating pallete in case of sinotype font engine*/
    if(glyph->antialiasingMode == GLYPH_ANTIALIASING_SINOTYPE)
    {
        int i;
        for(i = 0; i < 256; i++)
        {
            uint32_t color = daVinci2D_DriverHook_getColorFromIndex(i);
            palette[i] = color;
        }
        pal = palette;
        map = NULL;
    }
    else
    {   /* antialiased mode*/
        if (glyph->encoding == GLYPH_WEIGHT_8)
        {
            if (((canvas->enableTextAliasing == ANTIALIASING_ENHANCED) ||
                (canvas->enableTextAliasing == ANTIALIASING_ENHANCED_BLEND) ) &&
                (canvas->driver->pfBytesPerPixel() == 4))
            {
                uint32_t *tempScanline = NULL,*clippedData = NULL;
                uint32_t glyphImageDataSize = 0;
                glyphImageDataSize = glyph->pixelHeight * glyph->bytesPerScanline;

                allocateTempBuffer(renderedBitmap,(void**)&tempScanline, glyphImageDataSize,canvas->driver->pfBytesPerPixel(),&cacheHit,enableCache);
                if(tempScanline == NULL)
                {
                    return ERR_DAVINCI_NOMEM;
                }
                if(!cacheHit) /* Cache miss,so construct data */
                {
                    if (pixfmt == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT)
                    {
                        /* Convert the glyph to ARGB32Premult format */
                        rasterizingARGB32PremultGlyph(canvas->textColor, tempScanline, glyphImageDataSize,data);
                    }
                    else
                    {
                        /* Convert the glyph to ARGB32 format */
                        rasterizingARGB32Glyph(canvas->textColor, tempScanline, glyphImageDataSize, data);  
                    }
                }
                clippedData = tempScanline;
                clippedData += (gy * glyph->bytesPerScanline);
                clippedData += gx;
                renderAntialiasedDataTo32bitCanvas(canvas, x, y, clippedData, glyph->bytesPerScanline, gw, gh);
                cacheGlyphIfEnabled(glyph,(void*)tempScanline,enableCache,cacheHit);
                tempScanline = NULL;
                clippedData = NULL;
                return ERR_DAVINCI_OK;
            }
            else if ((canvas->enableTextAliasing == ANTIALIASING_NORMAL) &&
                    (canvas->driver->pfBytesPerPixel() == 4))
            {
                updatePaletteForAntialiasingNormal(canvas,x,y, gx, gh,inefficientPaletteMap,pal,map,palette);
            }
            else 
            {
                uint32_t light = canvas->driver->pfToARGBColor(canvas, canvas->textColor);
                light = findColorInPalette(light);
                memset(inefficientPaletteMap, 0, 128);
                memset(inefficientPaletteMap + 128, light, 128);
                map = inefficientPaletteMap;
            }
        }
        
    }
    data += (gy * glyph->bytesPerScanline);
    data += gx;
    if(optimisedRender)/*non antialiased mode*/
    {
       renderMonoChromeDataTo32bitCanvas(canvas,data,x, y,glyph, gw,gh);
    }
    else /*pallete mode*/
    {
	   renderMonoChromeDataToCLUTCanvas(pal, map, canvas, x, y,  gw, gh , data,  glyph);
    }

    return rc;
}

int32_t renderGlyphTrueColor(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                    int32_t overlap, uint32_t width, uint8_t enableCache)
{
    int32_t rc = ERR_DAVINCI_OK;
    int32_t gx = 0, gy = 0, gw = 0, gh = 0;
    static uint8_t inefficientPaletteMap[256] = {0}, *map = NULL;

    uint32_t *data = NULL;
    uint32_t *pal = NULL;
    static uint32_t optimisedRender = FALSE;
    void * renderedBitmap = NULL;
    uint8_t  cacheHit = FALSE,isClipped = FALSE;
    uint32_t firstGlyph= 0, palette[256] = {0},pixfmt = canvas->driver->pfGetPixelFormat();
#ifdef GRAPHICS_GLYPH_CACHE_L1
    renderedBitmap = glyph->rendered_bitmap;
#else
    /* Always disable bitmap caching if GRAPHICS_GLYPH_CACHE_L1 is disabled (ie., not defined) */
    enableCache = 0;
#endif

    if(width != 0)
    {
        firstGlyph = 1;
        optimisedRender = FALSE;
    }
    /* render background for opaque text */
    if (firstGlyph && (canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
    {
        if(width == USE_GLYPH_WIDTH) /* Take width from glyph; This is used by word glyphs */
        {
            width = MAX_VAL(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - overlap;
        }
        isClipped = drawBackGroundForText(canvas, x + overlap, y, width);
        if ((isClipped == FALSE))
        {
            return ERR_DAVINCI_OK;
        }
    }
    if(firstGlyph)
    {
        if(pixfmt != DAVINCI_PIXEL_FORMAT_CLUT8)
        {
          optimisedRender = TRUE;
        }
        else
        {
            uint32_t light = canvas->driver->pfToARGBColor(canvas, canvas->textColor);
            light = findColorInPalette(light);
            memset(inefficientPaletteMap, light, 256);
            inefficientPaletteMap[0] = 0;
            map = inefficientPaletteMap;
        }
    }
    if ((glyph->pixelWidth == 0) || (glyph->pixelHeight == 0))
    {
        return ERR_DAVINCI_OK;      /* quick and easy! */
    }
    moveTextXYCoordinate(canvas, glyph, &x, &y);
    gx = 0;
    gy = 0;
    gw = glyph->pixelWidth;
    gh = glyph->pixelHeight;
    isClipped = doTextClip(canvas, &x, &y, &gx, &gy, &gw, &gh);
    if ( (isClipped == FALSE) || (gw <= 0) || (gh <= 0) )
    {
        return ERR_DAVINCI_OK;
    }

    if(glyph->encoding == GLYPH_WEIGHT_32)
    {
        data = (uint32_t *)glyph->bitmapData;
    }
    else
    {
        return ERR_DAVINCI_NOT_SUPPORTED;
    }

    /* TODO: TEXT_MODE_NO_BLEND is Not supported Now. Implement if required. */
#if 0
    if((canvas->textMode & TEXT_MODE_NO_BLEND) == TEXT_MODE_NO_BLEND)
    {
        return renderTextForNoBlendMode(canvas,glyph,x,y,gx,gy,gw,gh,data);
    }
#endif

    /*creating pallete in case of sinotype font engine*/
    if(glyph->antialiasingMode == GLYPH_ANTIALIASING_SINOTYPE)
    {
        int i;
        for(i = 0; i < 256; i++)
        {
            uint32_t color = daVinci2D_DriverHook_getColorFromIndex(i);
            palette[i] = color;
        }
        pal = palette;
        map = NULL;
    }
    else
    {   /* antialiased mode*/

        if (glyph->encoding == GLYPH_WEIGHT_32)
        {
            if (((canvas->enableTextAliasing == ANTIALIASING_ENHANCED) ||
                (canvas->enableTextAliasing == ANTIALIASING_ENHANCED_BLEND) ) &&
                (canvas->driver->pfBytesPerPixel() == 4))
            {
                uint32_t *tempScanline = NULL,*clippedData = NULL;
                uint32_t glyphImageDataSize = 0;
                glyphImageDataSize = glyph->pixelHeight * glyph->bytesPerScanline;

                allocateTempBuffer(renderedBitmap,(void**)&tempScanline, glyphImageDataSize,canvas->driver->pfBytesPerPixel(),&cacheHit,enableCache);
                if(tempScanline == NULL)
                {
                    return ERR_DAVINCI_NOMEM;
                }
                if(!cacheHit) /* Cache miss,so construct data */
                {
                    if (pixfmt == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT)
                    {
                        if(glyph->encoding == GLYPH_WEIGHT_32)
                        {
                             register int32_t k = 0;
                             int border = canvas->currentFont->fontFormatProperties.edgeEffect.type;

                             memset(tempScanline, 0, (glyphImageDataSize*canvas->driver->pfBytesPerPixel()));
                             for(k = 0; k < (int32_t)glyphImageDataSize; k++)
                             {
                                 tempScanline[k] = canvas->driver->pfToDriverColor(canvas, data[k]);
                             }//end of for loop

                        }
                    }
                    else
                    {
                        /* TODO: pixfmt other than DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT is not handled. Implement if required. */
                    }
                }
                clippedData = tempScanline;
                clippedData += (gy * glyph->bytesPerScanline);
                clippedData += gx;
                renderAntialiasedDataTo32bitCanvas(canvas, x, y, clippedData, glyph->bytesPerScanline, gw, gh);
                cacheGlyphIfEnabled(glyph,(void*)tempScanline,enableCache,cacheHit);
                tempScanline = NULL;
                clippedData = NULL;
                return ERR_DAVINCI_OK;
            }
            else
            {
                //TODO: canvas->enableTextAliasing == ANTIALIASING_NORMAL and other cases are not supported. Implement if required.
            }


        }

    }

    /* TODO: non antialiased mode and pallete mode is not handled. Implenet if required. */

    return rc;

}

static void renderMonoChromeDataToCLUTCanvas(uint32_t *pal, uint8_t *map, DavinciCanvas *canvas, int32_t x, int32_t y, int32_t gw, int32_t gh, uint8_t *data, Glyph *glyph)
{
        uint32_t canvasStride = 0;
        uint8_t *canvasBaseAdress = NULL ;
        uint8_t table[256];
        uint16_t len = 0 ;
		
		canvasStride = GenUtil_GetCanvasStride(canvas);
 
        canvas->driver->pfGetPointer(canvas, x, y, (void*)&canvasBaseAdress, canvas);
        if (pal != NULL)
        {
            int32_t i, j;
            if (map == NULL)
            {
                for (i = 0; i < 256; i++)
                {
                    table[i] = (uint8_t)daVinci2D_DriverHook_getGlobalPaletteIndexForColor(pal[i]);
                }
            } else
            {
                for (i = 0; i < 256; i++)
                {
                    j = map[i];
                    table[i] = (uint8_t)daVinci2D_DriverHook_getGlobalPaletteIndexForColor(pal[j]);
                }
            }
            map = table;
        }
        while (gh != 0)
        {
            len = 0 ;
            while(len < gw)
            {
                uint8_t c = map[data[len]];
                if (c != 0)
                    canvasBaseAdress[len] = c;
                len++;
            }
            data += glyph->bytesPerScanline;
            gh--;
            canvasBaseAdress = canvasBaseAdress + canvasStride ;
        }
        canvas->driver->pfReleasePointer(canvas);
    }

