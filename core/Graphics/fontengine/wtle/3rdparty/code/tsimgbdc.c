/*****************************************************************************
 *
 *  tsimgbdc.c - Implements TsImageBufferDC
 *
 *  Copyright (C) 2004, 2009, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsimgbdc.h"
#include "tsrender.h"
#include "tsglypos.h"       /* for TsGlyphID_NOP */



/***** Implement virtual functions *****/

static TsResult
TsImageBufferDC_getPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsColor *color)
{
    TsByte *pix;
    TsImageBufferDC *ibDC;
    TsImageBuffer *buf;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(color);

    ibDC = (TsImageBufferDC *)dc;

    buf = ibDC->imgBuf;

    if ((x < 0) || (buf->xSize <= x) ||
        (y < 0) || (buf->ySize <= y))
    {
        *color = TS_COLOR_WHITE;
    }
    else
    {
        pix = buf->rows[y] + (x * buf->bpp);
        *color = TS_COLOR_RGB(pix[0], pix[1], pix[2]);
    }

    return TS_OK;
}

static TsResult
TsAlphaImageBufferDC_getPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsColor *color)
{
    TsByte *pix;
    TsImageBufferDC *ibDC;
    TsImageBuffer *buf;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(color);

    ibDC = (TsImageBufferDC *)dc;

    buf = ibDC->imgBuf;

    if ((x < 0) || (buf->xSize <= x) ||
        (y < 0) || (buf->ySize <= y))
    {
        *color = TS_COLOR_WHITE;
    }
    else
    {
        pix = buf->rows[y] + (x * buf->bpp);
        *color = TS_COLOR_ARGB(pix[3], pix[0], pix[1], pix[2]);
    }

    return TS_OK;
}

static TsResult
TsImageBufferDC_setPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsColor foreground)
{
    TsByte *pix;
    TsImageBufferDC *ibDC;
    TsImageBuffer *buf;

    ibDC = (TsImageBufferDC *)dc;
    buf = ibDC->imgBuf;

#ifdef DEBUG_PIXEL_EXTREMES
    if (x < buf->minx) buf->minx = x;
    if (y < buf->miny) buf->miny = y;
    if (x > buf->maxx) buf->maxx = x;
    if (y > buf->maxy) buf->maxy = y;
#endif

    if ((x < 0) || (buf->xSize <= x) ||
        (y < 0) || (buf->ySize <= y))
        return TS_OK;

    pix = buf->rows[y] + (x * buf->bpp);

    pix[0] = TS_GET_BLUE(foreground);
//    pix[1] = TS_GET_GREEN(foreground);
//    pix[2] = TS_GET_BLUE(foreground);

    return TS_OK;
}

static TsResult
TsAlphaImageBufferDC_setPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsColor foreground)
{
    TsByte *pix;
    TsImageBufferDC *ibDC;
    TsImageBuffer *buf;

    ibDC = (TsImageBufferDC *)dc;
    buf = ibDC->imgBuf;

#ifdef DEBUG_PIXEL_EXTREMES
    if (x < buf->minx) buf->minx = x;
    if (y < buf->miny) buf->miny = y;
    if (x > buf->maxx) buf->maxx = x;
    if (y > buf->maxy) buf->maxy = y;
#endif

    if ((x < 0) || (buf->xSize <= x) ||
        (y < 0) || (buf->ySize <= y))
        return TS_OK;

    pix = buf->rows[y] + (x * buf->bpp);

    pix[0] = TS_GET_RED(foreground);
    pix[1] = TS_GET_GREEN(foreground);
    pix[2] = TS_GET_BLUE(foreground);
    pix[3] = TS_GET_ALPHA(foreground);

    return TS_OK;
}

static TsResult
TsImageBufferDC_getDeviceClip(TsDC *dc, TsRect *clipRect, TsBool *haveClip)
{
    TsImageBufferDC *ibDC;
    TsImageBuffer *buf;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(clipRect);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(haveClip);

    ibDC = (TsImageBufferDC *)dc;
    buf = ibDC->imgBuf;

    TsRect_setCoords(clipRect, 0, 0, buf->xSize, buf->ySize);

    *haveClip = TRUE;

    return TS_OK;
}

static TsResult
TsImageBufferDC_setDeviceClip(TsDC *dc, TS_CONST TsRect *clipRect)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(clipRect);

    /* Not implemented */

    return TS_ERR_DC;
}

static TsResult
TsImageBufferDC_fillRect(TsDC *dc,
                         TS_CONST TsRect *rect, TsColor color)
{
    TsInt32 xs, xe, ys, ye, xsave;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(rect);

    result = TS_OK;

    if (rect->x1 > rect->x2) {  xs = rect->x2; xe = rect->x1;  }
    else                     {  xs = rect->x1; xe = rect->x2;  }

    if (rect->y1 > rect->y2) {  ys = rect->y2; ye = rect->y1;  }
    else                     {  ys = rect->y1; ye = rect->y2;  }

    xsave = xs;

    while (ys < ye)
    {
        xs = xsave;

        while (xs < xe)
        {
            result = dc->func->setPixel(dc, xs, ys, color);
            TS_CHECK_RESULT(result);
            xs++;
        }
        ys++;
    }
    return result;
}

static TsResult
TsImageBufferDC_highlightRect(TsDC *dc, TS_CONST TsRect *rect)
{
    TsInt32 xs, xe, ys, ye, xsave;
    TsColor color;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(rect);

    result = TS_OK;

    if (rect->x1 > rect->x2) {  xs = rect->x2; xe = rect->x1;  }
    else                     {  xs = rect->x1; xe = rect->x2;  }

    if (rect->y1 > rect->y2) {  ys = rect->y2; ye = rect->y1;  }
    else                     {  ys = rect->y1; ye = rect->y2;  }

    xsave = xs;

    while (ys < ye)
    {
        xs = xsave;

        while (xs < xe)
        {
            result = dc->func->getPixel(dc, xs, ys, &color);
            TS_CHECK_RESULT(result);

            color ^= 0xFFFFFF;

            result = dc->func->setPixel(dc, xs, ys, color);
            TS_CHECK_RESULT(result);

            xs++;
        }
        ys++;
    }
    return result;
}


static TsResult
TsImageBufferDC_drawLine(TsDC *dc,
                         TsInt32 x1, TsInt32 y1,
                         TsInt32 x2, TsInt32 y2, TS_CONST TsPen *pen)
{
    TsInt32 delx, dely, x, xs, xe, y, ys, ye;
    TsBool xf, yf;
    TsIndex i;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(pen);

    result = TS_OK;

    if (x1 > x2) {  xs = x2; xe = x1; xf = 0;  }
    else         {  xs = x1; xe = x2; xf = 1;  }

    if (y1 > y2) {  ys = y2; ye = y1; yf = 0;  }
    else         {  ys = y1; ye = y2; yf = 1;  }

    delx = xe - xs;
    dely = ye - ys;

    if ((delx > dely) && (delx != 0))
    {
        /*
           Right now this device context only supports pen thickness
           when the line is horizontal.
         */
        if (dely == 0)
        {
            ys = y1 - pen->thickness/2;
            ye = ys + pen->thickness;

            for (y=ys; y<ye; y++)
            {
                x = xs;
                while (x < xe)
                {
                    result = dc->func->setPixel(dc, x, y, pen->color);
                    TS_CHECK_RESULT(result);
                    x++;
                }
            }
        }
        else
        {
            if (xf) {  ys = ye = y1; if (!yf) dely = -dely; }
            else    {  ys = ye = y2; if (yf)  dely = -dely; }

            i = 0;

            while (xs < xe)
            {
                result = dc->func->setPixel(dc, xs, ye, pen->color);
                TS_CHECK_RESULT(result);
                xs++;
                i++;
                ye = ys + (((i * dely) + TS_INT32_DIV2(delx)) / delx);
            }
        }
    }
    else if(dely != 0)
    {
        if (yf) {  xs = xe = x1; if (!xf) delx = -delx; }
        else    {  xs = xe = x2; if (xf)  delx = -delx; }

        i = 0;

        while (ys < ye)
        {
            result = dc->func->setPixel(dc, xe, ys, pen->color);
            TS_CHECK_RESULT(result);
            ys++;
            i++;
            xe = xs + (((i * delx) + TS_INT32_DIV2(dely)) / dely);
        }
    }
    return result;
}

static TsBool
findSubRect(TS_CONST TsDC *dc, TsLength width, TsLength height, TsInt32 x, TsInt32 y, TsRect *subRect)
{
    TsBool isClip, isIntersect;
    TsRect glyphRect, clipRect;
    TsResult result;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(subRect, FALSE);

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

static TsResult
TsImageBufferDC_drawGrayscaleImage_4bpp(TsDC *dc, TS_CONST TsGlyphImage *img, TsInt32 x, TsInt32 y)
{
    TsByte n;
    TsBool oddPixel;
    TsInt32 u0, v0, u1;
    TsInt32 xx, yy;
    TsInt32 nClipRight;
    TsInt32 br, bg, bb, ba, fr, fg, fb, fa;
    TsColor color, fcolor, bcolor;
    TsByte *curByte;
    TsRect subRect;
    TS_CONST TsByte *alphaT;

    /* see if the glyph is in a valid location */
    if (!findSubRect(dc, img->width, img->height, x, y, &subRect))
        return TS_ERR_DC;

    /* subRect contains device coordinates (in pixels) of where sub glyph is to be drawn */

    /* Glyph coordinates (in pixels) of sub glyph */
    u0 = subRect.x1 - x;
    v0 = subRect.y1 - y;
    u1 = subRect.x2 - x;

    /* Set some local values */
    fcolor = img->color;
    nClipRight = (img->bpl*2) - u1;  /* 2 pixels per byte */

    /* Set up bit io */
    curByte = img->bits;

    /* clip top (skip over first v0 rows) */
    curByte  += v0*img->bpl;

    fr = TS_GET_RED(fcolor);
    fg = TS_GET_GREEN(fcolor);
    fb = TS_GET_BLUE(fcolor);
    fa = TS_GET_ALPHA(fcolor);


    /* Get the alpha channel transfer function */
    alphaT = TsDC_getAlphaTransfer(dc, TS_GET_ALPHA(fcolor), img->bitsPerPixel);
    if (alphaT == NULL) return TS_ERR;

    for (yy=subRect.y1; yy<subRect.y2; yy++)
    {
        /* clip left (skip over u0 pixels) */
        oddPixel = FALSE;

        curByte += TS_INT32_DIV2(u0);
        if ((u0 & (TsInt32)0x01) != 0)
            oddPixel = TRUE;

        /* draw row */
        for (xx=subRect.x1; xx<subRect.x2; xx++)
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
                {
                    dc->func->setPixel(dc, xx, yy, fcolor);
                }
                else
                {
                    dc->func->getPixel(dc, xx, yy, &bcolor);


                    br = TS_GET_RED(bcolor);
                    bg = TS_GET_GREEN(bcolor);
                    bb = TS_GET_BLUE(bcolor);
                    ba = TS_GET_ALPHA(bcolor);

                    /* interpolate between foreground and background colors */
                    color = TS_COLOR_ARGB((TsByte)(TS_INTERP_COLOR(ba, fa, n)),
                                          (TsByte)(TS_INTERP_COLOR(br, fr, n)),
                                          (TsByte)(TS_INTERP_COLOR(bg, fg, n)),
                                          (TsByte)(TS_INTERP_COLOR(bb, fb, n)));
                    dc->func->setPixel(dc, xx, yy, color);

                }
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

    return TS_OK;
}


static TsResult
TsImageBufferDC_drawImage(TsDC *dc, TsImageType type, TS_CONST void *img, TsInt32 x, TsInt32 y)
{
    TsResult result;
    TsGlyphImage *image;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(img);

    image = (TsGlyphImage *)img;

    switch (type)
    {
    case TS_IMAGE_GRAYSCALE:
        if (image->comp == TS_IMAGE_COMPRESSION_NONE)
        {
            if (image->bitsPerPixel == 4 && dc->gamma == TS_FIXED_ONE)
            {
                result = TsImageBufferDC_drawGrayscaleImage_4bpp(dc, image, x, y);
            }
            else
            {
                result = TsDC_drawGrayscaleImage(dc, image, x, y);
            }
        }
        else if (image->comp == TS_IMAGE_COMPRESSION_UFST)
        {
            result = TsDC_drawUFSTCompressedGrayscaleImage(dc, image, x, y);
        }
        else
        {
            /* Should never get here since all the TsCompressionType values are accounted for above. */
            /* Klocwork reports 'unreachable code' here. We will leave this code in place
               in case there is an error that causes it to be hit. */
            TS_ASSERT(0);
            result = TS_ERR_DC;
        }
        break;
    case TS_IMAGE_BINARY:
        result = TsDC_drawBinaryImage(dc, image, x, y);
        break;
    case TS_IMAGE_RASTER_ICON:
    case TS_IMAGE_VECTOR_ICON:
        if(dc->colorIconCallback.drawColorIcon != NULL)
            result = dc->colorIconCallback.drawColorIcon(dc->colorIconCallback.view, dc, image, x, y);
        else
            result = TS_OK;
        break;
    default:
        result = TS_ERR_IMAGE_TYPE_NOT_SUPPORTED; /* Klocwork reports 'unreachable code' here. We will leave the
                                                     default case in the code in case something goes wrong that causes
                                                     'type' to be something other than the valid enumerated values. */
        break;
    }

    return result;
}


static TsResult
TsImageBufferDC_drawGlyphs(TsDC *dc, TS_CONST TsDisplayListEntry *entry, TsInt32 numGlyphs,
                                      TsFontStyle *style, TsGlyphLayer layer,
                                      TsColor color, TsInt32 x, TsInt32 y, TS_CONST TsRect *clipRect)
{
    TsInt32 i;
    TsInt32 glyphX, glyphY;
    TsResult result;
    TsGlyph *glyph;
    TsGlyphImage image;
    TsRect boundingBox;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(entry);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);

    /* If clipRect is NULL then clipping rectangle not defined or it exceeds the bounding box
     * of the whole line so there is no need to do checking
     */
    if (clipRect != NULL)
    {
        /* use the 'max' bounding box, which is the same for all glyphs for each fontstyle */
        TsFontStyle_getBoundingBox(style, &boundingBox);
    }
    else
    {
        /* need to initialize boundingBox to avoid compiler complaints */
        boundingBox.x1 = boundingBox.x2 = boundingBox.y1 = boundingBox.y2 = 0;
    }

    for (i=0; i<numGlyphs; i++, entry++)
    {
        glyphX = x + TsFixed_round(entry->glyphX);
        glyphY = y + TsFixed_round(entry->glyphY);

        if (entry->glyphID == TsGlyphID_NOP)
            continue;

        /* If no intersection of boundingBox with clipRect then don't bother getting/drawing glyph */
        if (clipRect != NULL)
        {
            /* This determines if there is an intersection - faster than calling TsRect_intersect */
            if ((MAX(boundingBox.x1 + glyphX, clipRect->x1) > MIN(boundingBox.x2 + glyphX, clipRect->x2)) ||
                (MAX(boundingBox.y1 + glyphY, clipRect->y1) > MIN(boundingBox.y2 + glyphY, clipRect->y2)))
                continue;
        }

        /**** If you have an external glyph cache then try to get the glyph from cache here ****/
        /**** If the DC is applying its own transform - it could be done just before drawing image ****/

        /* If glyph isn't cached then get the glyph from font services - only get one layer at a time */
        glyph = TsFontStyle_getGlyphLayers(style, entry->glyphID, layer);
		printf("\n glyph id =%d", entry->glyphID);
        if(glyph != NULL)
        {
            result = TsGlyph_getImage(glyph, layer, &image);
            if (result == TS_OK)
            {
                image.color = color;
                image.fontStyle = style;
                image.glyphId = entry->glyphID;
                TsDC_drawImage(dc, image.type, &image, glyphX + image.xOffset, glyphY + image.yOffset);
            }
            TsFontStyle_releaseGlyph(style, glyph);
        }
    }
    return(TS_OK);
}


static TsResult
TsImageBufferDC_setTransform(TsDC *dc, TsMatrix33 *m)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(m);
    return TS_ERR_FUNCTION_NOT_SUPPORTED;
}


/***** Virtual function pointer array *****/

static TS_CONST TsDC_Funcs TsImageBufferDC_TsDC_func =
{
    TsImageBufferDC_getPixel,
    TsImageBufferDC_setPixel,
    TsImageBufferDC_getDeviceClip,
    TsImageBufferDC_setDeviceClip,
    TsImageBufferDC_fillRect,
    TsImageBufferDC_highlightRect,
    TsImageBufferDC_drawLine,
    TsImageBufferDC_drawImage,
    TsImageBufferDC_drawGlyphs,
    TsImageBufferDC_setTransform
};

static TS_CONST TsDC_Funcs TsAlphaImageBufferDC_TsDC_func =
{
    TsAlphaImageBufferDC_getPixel,
    TsAlphaImageBufferDC_setPixel,
    TsImageBufferDC_getDeviceClip,
    TsImageBufferDC_setDeviceClip,
    TsImageBufferDC_fillRect,
    TsImageBufferDC_highlightRect,
    TsImageBufferDC_drawLine,
    TsImageBufferDC_drawImage,
    TsImageBufferDC_drawGlyphs,
    TsImageBufferDC_setTransform
};

/***** Constructors and destructor *****/

/*lint +fpn*/ /* be sure to check for NULL pointer issues for exported functions */

TsDC *
TsImageBufferDC_new(TsMemMgr *memMgr, TsImageBuffer *buf)
{
    TsImageBufferDC *ibDC;
    TS_CONST TsDC_Funcs *dcFuncs;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(buf);

    TS_SET_MEMSTR(memMgr, "TsImageBufferDC_new");

    ibDC = TsMemMgr_malloc(memMgr, sizeof(TsImageBufferDC));

    TS_CLEAR_MEMSTR(memMgr);

    if (ibDC != NULL)
    {
        ibDC->imgBuf = buf;

        if(buf->bpp == 4)
        {
            dcFuncs = &TsAlphaImageBufferDC_TsDC_func;
        }
        else
        {
            dcFuncs = &TsImageBufferDC_TsDC_func;
        }

        if (TsDC_init(&ibDC->base, dcFuncs, TsMemMgr_copyHandle(memMgr)) != TS_OK)
        {
            TsImageBufferDC_delete(&ibDC->base);
            ibDC = NULL;
        }
    }

    return (TsDC *)(ibDC);
}

void
TsImageBufferDC_delete(TsDC *dc)
{
    TsImageBufferDC *ibDC;
    TsMemMgr *memMgr;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(dc);

    ibDC = (TsImageBufferDC *)dc; /*lint !e826 suppress 'Suspicious pointer-to-pointer
                                    conversion (area too small)' message. We are casting
                                    the passed in pointer back to the object malloced
                                    in TsImageBufferDC_new */

    memMgr = ibDC->base.memMgr;

    (void)TsDC_done(&ibDC->base);

    TS_SET_MEMSTR(memMgr, "TsImageBufferDC_delete");
    TsMemMgr_free(memMgr, ibDC);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
