/*****************************************************************************
 *
 *  tsrender.c  - Functions to draw specific image types to device context.
 *
 *  Description:
 *      This file provides reference implementations for rendering
 *      the several glyph image types to the device context.
 *
 *      There are implementations for binary, grayscale (2, 4, or 8 bit),
 *      and compressed grayscale. There is also a faster 4-bit grayscale
 *      implementation. Compressed grayscale glyphs are currently only
 *      produced by UFST.
 *
 *      The implementations in this file are not optimized, but they
 *      illustrate how to render the various glyph image types.
 *
 *      The glyph image is intersected clipping rectangle
 *      This forms a "sub glyph", the subset of the original
 *      glyph image that fits within the clipping rectangle. No pixels
 *      outside of the sub glyph are drawn to the device.
 *
 *      Usually you will want to override these implementations with
 *      your own that are optimized for your specific device context.
 *      Modify the "drawImage" function in your derived TsDC class in
 *      order to call your implementation.
 *
 *  Copyright (C) 2002, 2008, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tsrender.h"


/* Bit IO functions */
typedef struct
{
    TsByte *array;      /* the array of bytes */
    TsUInt32 index;      /* next available bit index */
} TsBitIO;


static TS_CONST TsByte mask8[] =
{
    0x00,
    0x01, 0x03, 0x07, 0x0F, 0x1F, 0x3F, 0x7F, 0xFF
};

static TsByte TsBitIO_readValue(TsBitIO *t, TsByte nBits)
{
    TsUInt32 first, r, mask;
    TsUInt32 n,shift;
    TsByte *p;

    first = t->index >> 3;
    r = t->index + nBits - 1;
    n = 1 + (r>>3) - first;  /* r>>3 = last byte */

    shift = 7 - (r & 7);
    mask = mask8[nBits];
    p = t->array + first;

    if (n==1)
    {
        r = *p;
        r >>= shift;
        r &= mask;
    }
    else if (n==2)
    {
        r = *p++;
        r = (r << 8) | *p;
        r >>= shift;
        r &= mask;
    }

    t->index += nBits;
    return ((TsByte) r);
}


/* Macro: TsBitIO_skipValues(TsBitIO *t, TsByte nBits, TsUInt32 nSkip) */
#define TsBitIO_skipValues(t, nBits, nSkip) ((t)->index += (TsUInt32)((nSkip) * ((nBits))))




/* Utility Functions */

static TsBool
findSubRect(TS_CONST TsDC *dc, TsLength width, TsLength height, TsInt32 x, TsInt32 y, TsRect *subRect)
{
    TsBool isClip, isIntersect;
    TsRect glyphRect, clipRect;
    TsResult result;

    /* glyphRect is rectangle subtended by full glyph in device pixel coordinates */
    TsRect_setCoords(&glyphRect, x, y, x + width, y + height);

    /* apply clipping */
    result = TsDC_getClipRect(dc, &clipRect, &isClip);
    if ((result == TS_OK) && isClip)
    {
        isIntersect = TsRect_intersect(subRect, &glyphRect, &clipRect);
    }
    else
    {
        isIntersect = TRUE;
        *subRect = glyphRect;
    }

    return (isIntersect);
}


/* Draw grayscale image */

static TsResult
touchPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsByte alpha, TsColor color)
{
    TsColor background;
    TsInt32 br, bg, bb, fr, fg, fb;
    TsResult result;

    if (dc==NULL) return(TS_OK);

    /* Get background color and apply gamma */
    background = TS_COLOR_BLACK; /* to avoid a Klockwork complaint */
    result = TsDC_getPixel(dc, x, y, &background);
    TS_CHECK_RESULT(result);

    if (dc->gamma == TS_FIXED_ONE)
    {
        br = TS_GET_RED(background);
        bg = TS_GET_GREEN(background);
        bb = TS_GET_BLUE(background);
        fr = TS_GET_RED(color);
        fg = TS_GET_GREEN(color);
        fb = TS_GET_BLUE(color);

        /* blend foreground and background colors */
        fr = TS_INTERP_COLOR(br, fr, alpha);
        fg = TS_INTERP_COLOR(bg, fg, alpha);
        fb = TS_INTERP_COLOR(bb, fb, alpha);
    }
    else
    {
        br = dc->gammaT[TS_GET_RED(background)];
        bg = dc->gammaT[TS_GET_GREEN(background)];
        bb = dc->gammaT[TS_GET_BLUE(background)];
        fr = dc->gammaT[TS_GET_RED(color)];
        fg = dc->gammaT[TS_GET_GREEN(color)];
        fb = dc->gammaT[TS_GET_BLUE(color)];

        /* blend foreground and background colors */
        fr = TS_INTERP_COLOR(br, fr, alpha);
        fg = TS_INTERP_COLOR(bg, fg, alpha);
        fb = TS_INTERP_COLOR(bb, fb, alpha);

        fr = dc->invgammaT[fr];
        fg = dc->invgammaT[fg];
        fb = dc->invgammaT[fb];
    }
    alpha = background | alpha;
    result = TsDC_setPixel(dc, x, y, alpha/*(TsColor)TS_COLOR_RGB( fr, fg, fb)*/);

    return result;
}

TsResult
TsDC_drawGrayscaleImage_4bpp(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y)
{
    TsByte n;
    TsBool subRectDefined;
    TsBool oddPixel;
    TsInt32 x0, y0, x1, y1;
    TsInt32 u0, v0, u1;
    TsInt32 xx, yy;
    TsInt32  nClipRight;
    TsRect subRect;
    TsColor color;
    TsResult result;
    TsByte *curByte;
    TS_CONST TsByte *alphaT;

    result = TS_OK;

    subRectDefined = findSubRect(dc, img->width, img->height, x, y, &subRect);
    if (!subRectDefined)
        return TS_ERR_DC;

    /* Device coordinates (in pixels) of where sub glyph is to be drawn */
    x0 = subRect.x1;
    y0 = subRect.y1;
    x1 = subRect.x2;
    y1 = subRect.y2;

    /* Glyph coordinates (in pixels)of sub glyph */
    u0 = x0 - x;
    v0 = y0 - y;
    u1 = x1 - x;

    /* Set some local values */
    color = img->color;
    nClipRight = (img->bpl*2) - u1;  /* 2 pixels per byte */

    /* Set up bit io */
    curByte = img->bits;

    /* clip top (skip over first v0 rows) */
    curByte  += v0*img->bpl;

    /* Get the alpha channel transfer function */
    alphaT = TsDC_getAlphaTransfer(dc, TS_GET_ALPHA(color), img->bitsPerPixel);
    if (alphaT == NULL) return TS_ERR;

    for (yy=y0; yy<y1; yy++)
    {
        /* clip left (skip over u0 pixels) */
        oddPixel = FALSE;

        curByte += TS_INT32_DIV2(u0);
        if ((u0 & (TsInt32)0x01) != 0)
            oddPixel = TRUE;

        /* draw row */
        for (xx=x0; xx<x1; xx++)
        {
            if (oddPixel)
            {
                n = (*curByte++ & 0x0F);
                oddPixel = FALSE;
            }
            else
            {
                n = (*curByte & 0xF0) >> 4;
                oddPixel = TRUE;
            }

            if (n != 0)
            {
                n = alphaT[n];

                if (n==255)
                    result = TsDC_setPixel(dc, xx, yy, color);
                else
                    result = touchPixel(dc,xx,yy,n,color);
                TS_CHECK_RESULT(result);
            }
        }

        curByte += TS_INT32_DIV2(nClipRight);
        if ((nClipRight & (TsInt32)0x01) != 0)
        {
            if (oddPixel)
            {
                curByte += 1;
            }
        }
    }
    return result;
}


TsResult
TsDC_drawGrayscaleImage(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y)
{
    TsBool subRectDefined;
    TsInt32 x0, y0, x1, y1;
    TsInt32 u0, v0, u1;
    TsInt32 xx, yy;
    TsRect subRect;
    TsBitIO bio;            /* Used to read bits */
    TsColor color;
    TsByte bitsPerPixel;
    TsInt32 nClipRight;
    TsResult result;
    TS_CONST TsByte *alphaT;

    subRectDefined = findSubRect(dc, img->width, img->height, x, y, &subRect);
    if (!subRectDefined)
        return TS_ERR_DC;

    result = TS_OK;

    /* Device coordinates (in pixels) of where sub glyph is to be drawn */
    x0 = subRect.x1;
    y0 = subRect.y1;
    x1 = subRect.x2;
    y1 = subRect.y2;

    /* Glyph coordinates (in pixels)of sub glyph */
    u0 = x0 - x;
    v0 = y0 - y;
    u1 = x1 - x;

    /* Set some local values */
    color = img->color;
    bitsPerPixel = img->bitsPerPixel;

    /* If bitsPerPixel > 8 then the static function TsBitIO_readValue will overflow
     * buffer by reading beyond array. Catch that here and return an error */
    if (bitsPerPixel > 8) return(TS_ERR_GLYPH_IMAGE_DATA);

    /* Set up bit io structure */
    bio.array = img->bits;
    bio.index = 0;

    /* clip top (skip over first v0 rows) */
    TsBitIO_skipValues(&bio, 8, v0*img->bpl);

    /* Get the alpha channel transfer function */
    alphaT = TsDC_getAlphaTransfer(dc, TS_GET_ALPHA(color), bitsPerPixel);
    if (alphaT == NULL) return(TS_ERR);

    switch (bitsPerPixel)
    {
    case 1:
        nClipRight = (img->bpl*8) - u1;
        break;
    case 2:
        nClipRight = (img->bpl*4) - u1;
        break;
    case 4:
        nClipRight = (img->bpl*2) - u1;
        break;
    case 8:
        nClipRight = (img->bpl) - u1;
        break;
    default:
        return(TS_ERR);
    }

    for (yy=y0; yy<y1; yy++)
    {
        /* clip left (skip over uo pixels) */
        TsBitIO_skipValues(&bio, bitsPerPixel, u0);

        /* draw row */
        for (xx=x0; xx<x1; xx++)
        {
            TsByte n;
            n = (TsByte)TsBitIO_readValue(&bio,bitsPerPixel);

            if (n != 0)
            {
                n = alphaT[n];

                if (n==255)
                    result = TsDC_setPixel(dc, xx, yy, n);
                else
                    result = touchPixel(dc,xx,yy,n,color);
                TS_CHECK_RESULT(result);
            }
        }

        /* Clip right (skip over right hand pixels) */
        TsBitIO_skipValues(&bio, bitsPerPixel, nClipRight);
    }

    return result;
}



#define SWAPBITS(x) \
            ((((x)>>7) & 0x01) | \
             (((x)>>5) & 0x02) | \
             (((x)>>3) & 0x04) | \
             (((x)>>1) & 0x08) | \
             (((x)<<1) & 0x10) | \
             (((x)<<3) & 0x20) | \
             (((x)<<5) & 0x40) | \
             (((x)<<7) & 0x80))


static TsByte TsBitIO_readValue2(TsBitIO *t, TsByte nBits)
{
    TsUInt32 first, r, r2, mask;
    TsUInt32 n,shift;
    TsByte *p;

    TS_ASSERT(t != NULL);
    TS_ASSERT(nBits <= 8);
    TS_ASSERT(nBits > 0);

    /* In case the TS_ASSERT() macro is not implemented: */
    if((t == NULL) || (nBits > 8) || (nBits == 0))
        return 0;

    first = t->index >> 3;
    r = t->index + nBits - 1;
    n = 1 + (r>>3) - first;  /* r>>3 = last byte */

    shift = 7 - (r & 7);
    mask = mask8[nBits];
    p = t->array + first;

    if (n==1)
    {
        r = *p;
        r = SWAPBITS(r);
        r >>= shift;
        r &= mask;
    }
    else if (n==2)
    {
        r = *p++;
        r = SWAPBITS(r);
        r2 = *p;
        r = (r << 8) | SWAPBITS(r2);
        r >>= shift;
        r &= mask;
    }

    t->index += nBits;
    return ((TsByte) r);
}


#define SWAP4BITS(x) \
            ((((x)>>3) & 0x01) | \
             (((x)>>1) & 0x02) | \
             (((x)<<1) & 0x04) | \
             (((x)<<3) & 0x08))

static TsByte
getNextPixel(TsBitIO *bio)
{
    TsByte b;

    b = TsBitIO_readValue2(bio, 1);
    if (b == 0)
        return 0;
    b = TsBitIO_readValue2(bio, 1);
    if (b != 0)
        return 15;
    b = TsBitIO_readValue2(bio, 4);
    return SWAP4BITS(b);
}

TsResult
TsDC_drawUFSTCompressedGrayscaleImage(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y)
{
    TsBool subRectDefined;
    TsInt32 x0, y0, x1, y1;
    TsInt32 u0, u1, v1;
    TsInt32 xx, yy, b, bskip;
    TsRect subRect;
    TsBitIO bio;            /* Used to read bits */
    TsColor color;
    TsResult result;
    TS_CONST TsByte *alphaT;

    subRectDefined = findSubRect(dc, img->width, img->height, x, y, &subRect);
    if (!subRectDefined) return TS_ERR_DC;

    result = TS_OK;

    /* Device coordinates (in pixels) of where sub glyph is to be drawn */
    x0 = subRect.x1;
    y0 = subRect.y1;
    x1 = subRect.x2;
    y1 = subRect.y2;

    /* Glyph coordinates (in pixels)of sub glyph */
    u0 = x0 - x;
    u1 = x1 - x;
    v1 = y1 - y;

    /* Set some local values */
    color = img->color;

    /* Set up bit io structure */
    bio.array = img->bits;
    bio.index = 0;

    /* clip bottom */
    bskip = ((img->height - v1)) *img->width;
    for (b=0; b<bskip; b++)
    {
        getNextPixel(&bio);
    }

    /* Get the alpha channel transfer function */
    alphaT = TsDC_getAlphaTransfer(dc, TS_GET_ALPHA(color), img->bitsPerPixel);
    if (alphaT == NULL) return TS_ERR;

    for (yy=y1-1; yy>=y0; yy--)
    {
        /* clip left (skip over uo pixels) */
        for (b=0; b<u0; b++)
        {
            getNextPixel(&bio);
        }

        /* draw row */
        for (xx=x0; xx<x1; xx++)
        {
            TsByte n;
            n = (TsByte)getNextPixel(&bio);

            /*******************************************************************
             * The following check for n < 16 ensures that touchPixel_4bpp won't
             * overflow the intensities_16 buffer.
             * N >= 16 could occur if the compressed grayscale data had an error.
             */
            if ((n != 0) && (n < 16))
            {
                n = alphaT[n];

                if (n==255)
                    result = TsDC_setPixel(dc, xx, yy, color);
                else
                    result = touchPixel(dc,xx,yy,n,color);
                TS_CHECK_RESULT(result);
            }
        }

        /* Clip right (skip over right hand pixels) */
        bskip = img->width - u1;
        for (b=0; b<bskip; b++)
        {
            getNextPixel(&bio);
        }
    }

    return result;
}


TsResult
TsDC_drawBinaryImage(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y)
{
    TsBool subRectDefined;
    TsInt32 x0, y0, x1, y1;
    TsInt32 u0, v0, u1;
    TsInt32 xx, yy;
    TsRect subRect;
    TsBitIO bio;            /* Used to read bits */
    TsColor color;
    TsInt32 nClipRight;
    TsResult result;
    TS_CONST TsByte *alphaT;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(img);

    subRectDefined = findSubRect(dc, img->width, img->height, x, y, &subRect);
    if (!subRectDefined) return TS_ERR_DC;

    result = TS_OK;

    /* Device coordinates (in pixels) of where sub glyph is to be drawn */
    x0 = subRect.x1;
    y0 = subRect.y1;
    x1 = subRect.x2;
    y1 = subRect.y2;

    /* Glyph coordinates (in pixels)of sub glyph */
    u0 = x0 - x;
    v0 = y0 - y;
    u1 = x1 - x;

    /* Set some local values */
    color = img->color;
    nClipRight = (img->bpl*8) - u1;

    /* Set up bit io structure */
    /* clip top (skip over first v0 rows) */
    bio.array = img->bits;
    bio.index = 0;

    /* clip top (skip over first v0 rows) */
    TsBitIO_skipValues(&bio, 8, v0*img->bpl);

    /* Get the alpha channel transfer function */
    alphaT = TsDC_getAlphaTransfer(dc, TS_GET_ALPHA(color), img->bitsPerPixel);
    if (alphaT == NULL) return TS_ERR;

    for (yy=y0; yy<y1; yy++)
    {
        /* clip left (skip over uo pixels) */
        TsBitIO_skipValues(&bio, 1, u0);

        /* draw row */
        for (xx=x0; xx<x1; xx++)
        {
            TsByte n;
            n = (TsByte)TsBitIO_readValue(&bio,1);

            if (n!=0)
            {
                n = alphaT[n];
                if (n==255)
                    result = TsDC_setPixel(dc, xx, yy, color);
                else
                    result = touchPixel(dc,xx,yy,n,color);
                TS_CHECK_RESULT(result);
            }
        }

        /* Clip right (skip over right hand pixels) */
        TsBitIO_skipValues(&bio, 1, nClipRight);
    }
    return result;
}
