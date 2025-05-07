/*****************************************************************************
 *
 *  tsglyph.c - Implementation of TsGlyph class.
 *
 *  Copyright (C) 2003, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsglyph.h"
#include "pvglyph.h"
#include "tsmem.h"
#include "tsfnteng.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues */


TsGlyph *
TsGlyph_newex(TsMemMgr *memMgr, TS_CONST TsGlyphFuncs *funcs, void *data)
{
    TsGlyph *glyph;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(funcs);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(data);

    TS_SET_MEMSTR(memMgr, "TsGlyph_newex");

    glyph = TsMemMgr_malloc(memMgr, sizeof(TsGlyph));

    TS_CLEAR_MEMSTR(memMgr);

    TS_RETURN_NULL_IF_NULL(glyph);

    glyph->refCount = 0;
    glyph->data = data;
    glyph->memMgr = TsMemMgr_copyHandle(memMgr);

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    glyph->funcTable = *funcs;
    glyph->funcs = &glyph->funcTable;
#else
    glyph->funcs = funcs;
#endif


    return (TsGlyph_copyHandle(glyph));
}

TsGlyph *
TsGlyph_new(TS_CONST TsGlyphFuncs *funcs, void *data)
{
    return (TsGlyph_newex(NULL, funcs, data));
}


void
TsGlyph_releaseExternalData(TS_CONST TsGlyph *glyph)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(glyph);

    /* The check makes sure we don't release if this glyph is referenced by
       some other user of the glyph. We set the check for <= two instead of
       <= one because this is used with the glyph that is cached by TsFontStyle.
       One reference is owned by cache. The other, at the time of this call,
       is owned by the caller of TsFontStyle_releaseGlyph.
     */
    if (glyph->refCount <= 2)
    {
        glyph->funcs->releaseExternal(glyph->data);
    }
}

void
TsGlyph_delete(TsGlyph *glyph)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(glyph);

    if (glyph->refCount <= 1)
    {
        TsMemMgr *memMgr;
        memMgr = glyph->memMgr;

        glyph->funcs->deleteIt(glyph->data);
        TS_SET_MEMSTR(memMgr, "TsGlyph_delete");
        TsMemMgr_free(memMgr, glyph);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
    else
    {
        glyph->refCount--;
    }
}

TsPoint
TsGlyph_getAdvance(TS_CONST TsGlyph *glyph)
{
    TS_ASSERT(glyph != NULL);
    if (glyph == NULL) { TsPoint p; p.x = 0; p.y = 0; return p; }

    return glyph->funcs->getAdvance(glyph->data);
}

TsPoint
TsGlyph_getPixelAdvance(TS_CONST TsGlyph *glyph)
{
    TS_ASSERT(glyph != NULL);
    if (glyph == NULL) { TsPoint p; p.x = 0; p.y = 0; return p; }

    return glyph->funcs->getPixelAdvance(glyph->data);
}

TsRect
TsGlyph_getBoundingBox(TS_CONST TsGlyph *glyph)
{
    TS_ASSERT(glyph != NULL);
    if (glyph == NULL) { TsRect r; TS_MEMSET(&r, 0, sizeof(r)); return r; }

    return glyph->funcs->getBoundingBox(glyph->data);
}

TsResult
TsGlyph_getImage(TS_CONST TsGlyph *glyph, TsGlyphLayer layer, TsGlyphImage *image)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(glyph);

    return glyph->funcs->getImage(glyph->data, layer, image);
}

TsGlyph *
TsGlyph_copyHandle(TsGlyph *glyph)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(glyph);

    glyph->refCount++;

    return (glyph);
}

void
TsGlyph_releaseHandle(TsGlyph *glyph)
{
    TsGlyph_delete(glyph);
}

/* These functions are to be used only by derived classes */

int
TsGlyph_getNumRef(TS_CONST TsGlyph *glyph)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(glyph, 0);

    return(glyph->refCount);
}

void *
TsGlyph_getPrivateData(TS_CONST TsGlyph *glyph)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(glyph);

    return(glyph->data);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
