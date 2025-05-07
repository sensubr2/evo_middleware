/*****************************************************************************
 *
 *  itglyph.c  - Implements iType-specific glyph handling glue code.
 *
 *  Copyright (C) 2003, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsitype.h"
#include "tsmem.h"
#include "tsglyph.h"
#include "itglyph.h"


/********* Glyph functions exported via function pointers */

    /************************************************************/
    /*  Note that iType uses +y=up coordinate system, whereas   */
    /*  the layout engine uses +y down.  So we invert the y     */
    /*  direction in several places below.                      */
    /************************************************************/

static void
releaseExternal(void *data)
{
    ItGlyphData *gd;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(data)

    gd = (ItGlyphData *)data;

    if (gd->textLayer != NULL)
    {
        FS_free_char(gd->style->fnt->state, gd->textLayer);
        gd->textLayer = NULL;
    }

    if (gd->edgeLayer != NULL)
    {
        FS_free_char(gd->style->fnt->state, gd->edgeLayer);
        gd->edgeLayer = NULL;
    }
}


static void
deleteGlyph(void *data)
{
    ItGlyphData *gd;
    TsMemMgr *memMgr;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(data)

    gd = (ItGlyphData *)data;

    releaseExternal(data);

    memMgr = gd->style->fontdata->eng->memMgr;

    TS_SET_MEMSTR(memMgr, "deleteGlyph");

    TsMemMgr_free(memMgr, gd);

    TS_CLEAR_MEMSTR(memMgr);
}


static TsPoint
getAdvance(void *data)
{
    TsPoint advance;
    FS_GLYPHMAP *textLayer;
    FS_GLYPHMAP *edgeLayer;
    ItGlyphData *glyphData;

    if (data == NULL)
    {
        advance.x = 0;
        advance.y = 0;
        return(advance);
    }

    glyphData = (ItGlyphData *)data;
    textLayer = (FS_GLYPHMAP *)glyphData->textLayer;
    edgeLayer = (FS_GLYPHMAP *)glyphData->edgeLayer;

    if (textLayer != NULL)
    {
        advance.x = textLayer->dx;
        advance.y = -textLayer->dy;
    }
    else if (edgeLayer != NULL)
    {
        advance.x = edgeLayer->dx;
        advance.y = -edgeLayer->dy;
    }
    else
    {
        advance.x = 0;
        advance.y = 0;
    }

    return(advance);
}


static TsPoint
getPixelAdvance(void *data)
{
    TsPoint advance;
    FS_GLYPHMAP *textLayer;
    FS_GLYPHMAP *edgeLayer;
    ItGlyphData *glyphData;

    if (data == NULL)
    {
        advance.x = 0;
        advance.y = 0;
        return(advance);
    }

    glyphData = (ItGlyphData *)data;
    textLayer = (FS_GLYPHMAP *)glyphData->textLayer;
    edgeLayer = (FS_GLYPHMAP *)glyphData->edgeLayer;

    if (textLayer != NULL)
    {
        if (textLayer->i_dx == 0 && textLayer->i_dy == 0)
        {
            advance.x = textLayer->dx;
            advance.y = -textLayer->dy;
        }
        else
        {
            advance.x = TsFixed_init(textLayer->i_dx);
            advance.y = TsFixed_init(-textLayer->i_dy);
        }
    }
    else if (edgeLayer != NULL)
    {
        if (edgeLayer->i_dx == 0 && edgeLayer->i_dy == 0)
        {
            advance.x = edgeLayer->dx;
            advance.y = -edgeLayer->dy;
        }
        else
        {
            advance.x = TsFixed_init(edgeLayer->i_dx);
            advance.y = TsFixed_init(-edgeLayer->i_dy);
        }
    }
    else
    {
        advance.x = 0;
        advance.y = 0;
    }

    return(advance);
}


static TsRect
getGlyphBoundingBox(void *data)
{

    TsRect box;
    ItFontStyleData *style;
    FS_GLYPHMAP *textLayer;
    FS_GLYPHMAP *edgeLayer;
    ItGlyphData *gd;

    if (data == NULL)
    {
        box.x1 = 0;
        box.x2 = 0;
        box.y1 = 0;
        box.y2 = 0;
        return(box);
    }

    gd = (ItGlyphData *)data;
    textLayer  = ((FS_GLYPHMAP *)(gd->textLayer));
    edgeLayer  = ((FS_GLYPHMAP *)(gd->edgeLayer));
    style = gd->style;

    if (textLayer != NULL)
    {
        if (style->xEdgeOffset <= 0)
        {
            box.x1 = textLayer->lo_x + style->xEdgeOffset;
            box.x2 = textLayer->lo_x + textLayer->width;
        }
        else
        {
            box.x1 = textLayer->lo_x;
            box.x2 = textLayer->lo_x + textLayer->width + style->xEdgeOffset;
        }

        if (style->yEdgeOffset <= 0)
        {
            box.y1 = (-textLayer->hi_y) + style->yEdgeOffset;
            box.y2 = (-textLayer->hi_y) + textLayer->height;
        }
        else
        {
            box.y1 = (-textLayer->hi_y);
            box.y2 = (-textLayer->hi_y) + textLayer->height + style->yEdgeOffset;
        }
    }
    else
    {
        box.x1 = 0;
        box.x2 = 0;
        box.y1 = 0;
        box.y2 = 0;
    }

    if (edgeLayer != NULL)
    {
        TsRect box2;

        box2.x1 = edgeLayer->lo_x;
        box2.x2 = edgeLayer->lo_x + edgeLayer->width;
        box2.y1 = (-edgeLayer->hi_y);
        box2.y2 = (-edgeLayer->hi_y) + edgeLayer->height;

        TsRect_union(&box, &box, &box2);
    }

    return(box);
}

static TsResult
getImage(void *data, TsGlyphLayer layer, TsGlyphImage *img)
{
    FS_GLYPHMAP *glyphmap;
    ItFontStyleData *style;
    ItGlyphData *gd;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(img)

    gd = ((ItGlyphData *)data);
    style = gd->style;

    if ((layer & TS_GLYPH_OPENVG) == 0)
    {
        if (layer == TS_GLYPH_TEXT_LAYER)
        {
            glyphmap = gd->textLayer;
            if (gd->textLayer == NULL)
                return(TS_ERR);
            img->xOffset = glyphmap->lo_x;
            img->yOffset = -glyphmap->hi_y;
        }
        else if (layer == TS_GLYPH_EDGE_LAYER)
        {
            glyphmap = gd->edgeLayer;
            if (gd->edgeLayer == NULL)
                return(TS_ERR);
            img->xOffset = glyphmap->lo_x + style->xEdgeOffset;
            img->yOffset = -glyphmap->hi_y + style->yEdgeOffset;
        }
        else
        {
            return(TS_ERR);
        }

        img->width  = glyphmap->width;
        img->height = glyphmap->height;
        img->bpl    = glyphmap->bpl;
        img->org    = 0;
        img->comp   = TS_IMAGE_COMPRESSION_NONE;
        img->size   = 0; /* zero is special case that means size is height * bpl (avoids a multiple here) */
        img->bits   = glyphmap->bits;

#ifdef TS_ITYPE_SUPPORTS_GLYPHMAP
        img->bitsPerPixel = (TsByte)glyphmap->bitsPerPixel;

        switch(glyphmap->type)
        {
        case FS_MAP_BITMAP:
            img->type = TS_IMAGE_BINARY;
            break;
        case FS_MAP_RASTER_ICON:
            img->type = TS_IMAGE_RASTER_ICON;
            img->size = glyphmap->size - offsetof(FS_GLYPHMAP, bits);
            break;
        case FS_MAP_VECTOR_ICON:
            img->type = TS_IMAGE_VECTOR_ICON;
            img->size = glyphmap->size - offsetof(FS_GLYPHMAP, bits);
            break;
        default:
            img->type = TS_IMAGE_GRAYSCALE;
            break;
        }
#else
        if (style->glyphType == FS_MAP_BITMAP)
        {
            img->type = TS_IMAGE_BINARY;
            img->bitsPerPixel = 1;
        }
        else
        {
            img->type = TS_IMAGE_GRAYSCALE;
            img->bitsPerPixel = 4;
        }
#endif  /* TS_ITYPE_SUPPORTS_GLYPHMAP */

    }
#ifdef TS_ENABLE_OPENVG
    else
    {
        /* init everything to 0, only a few of the elements of img are needed for OpenVG */
        TS_MEMSET(img, 0, sizeof(TsGlyphImage));

        /* determine the type */
        if ((layer & TS_GLYPH_VGPATH_SCALED) != 0)
            img->type = TS_IMAGE_VGPATHSCALED;
        else if ((layer & TS_GLYPH_VGPATH_UNSCALED) != 0)
            img->type = TS_IMAGE_VGPATHUNSCALED;
        else if ((layer & TS_GLYPH_VGBITMAP) != 0)
            img->type = TS_IMAGE_VGBITMAP;
        else /* ((layer & TS_GLYPH_VGGRAYMAP) != 0) */
            img->type = TS_IMAGE_VGGRAYMAP;

        /* use the bits member as a place to put the iType FS_VGGLYPH */
        if ((layer & TS_GLYPH_TEXT_LAYER) != 0)
        {
            if (gd->textLayer == NULL)
                return(TS_ERR);

            img->bits = gd->textLayer;
        }
        else if ((layer & TS_GLYPH_EDGE_LAYER) != 0)
        {
            if (gd->edgeLayer == NULL)
                return(TS_ERR);

            img->bits = gd->edgeLayer;

            /* set the offset */
            img->xOffset = style->xEdgeOffset;
            img->yOffset = -style->yEdgeOffset;
        }
        else
        {
            return(TS_ERR);
        }
    }
#endif /* TS_ENABLE_OPENVG */

    return(TS_OK);
}


/********* Function pointer arrays **************************************/

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
void ItypeInitGlyphFuncs(TsGlyphFuncs *pf)
{
    pf->releaseExternal = releaseExternal;
    pf->deleteIt = deleteGlyph;
    pf->getAdvance = getAdvance;
    pf->getPixelAdvance = getPixelAdvance;
    pf->getBoundingBox = getGlyphBoundingBox;
    pf->getImage = getImage;
}

#else /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */

TS_CONST TsGlyphFuncs  itype_glyph_func =
{
    releaseExternal,
    deleteGlyph,
    getAdvance,
    getPixelAdvance,
    getGlyphBoundingBox,
    getImage
};


#endif /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */
