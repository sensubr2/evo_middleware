/*****************************************************************************
 *
 *  tsstubdc.c - Implements TsStubDC -- used for performance testing.
 *
 *  Copyright (C) 2009, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsstubdc.h"
#include "tsrender.h"


/***** Implement virtual functions *****/

static TsResult
TsStubDC_getPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsColor *color)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(x);
    TS_UNUSED_PARAMETER(y);
    TS_UNUSED_PARAMETER(color);
    return TS_OK;
}

static TsResult
TsStubDC_setPixel(TsDC *dc, TsInt32 x, TsInt32 y, TsColor foreground)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(x);
    TS_UNUSED_PARAMETER(y);
    TS_UNUSED_PARAMETER(foreground);
    return TS_OK;
}

static TsResult
TsStubDC_getDeviceClip(TsDC *dc, TsRect *clipRect, TsBool *haveClip)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(clipRect);
    TS_UNUSED_PARAMETER(haveClip);
    return TS_OK;
}

static TsResult
TsStubDC_setDeviceClip(TsDC *dc, TS_CONST TsRect *clipRect)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(clipRect);
    return TS_ERR_DC;
}

static TsResult
TsStubDC_fillRect(TsDC *dc, TS_CONST TsRect *rect, TsColor color)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(rect);
    TS_UNUSED_PARAMETER(color);
    return TS_OK;
}

static TsResult
TsStubDC_highlightRect(TsDC *dc, TS_CONST TsRect *rect)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(rect);
    return TS_OK;
}


static TsResult
TsStubDC_drawLine(TsDC *dc, TsInt32 x1, TsInt32 y1, TsInt32 x2, TsInt32 y2, TS_CONST TsPen *pen)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(x1);
    TS_UNUSED_PARAMETER(y1);
    TS_UNUSED_PARAMETER(x2);
    TS_UNUSED_PARAMETER(y2);
    TS_UNUSED_PARAMETER(pen);
    return TS_OK;
}

static TsResult
TsStubDC_drawImage(TsDC *dc, TsImageType type, TS_CONST void *img, TsInt32 x, TsInt32 y)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(type);
    TS_UNUSED_PARAMETER(img);
    TS_UNUSED_PARAMETER(x);
    TS_UNUSED_PARAMETER(y);
    return TS_OK;
}

static TsResult
TsStubDC_drawGlyphs(TsDC *dc, TS_CONST TsDisplayListEntry *entry, TsInt32 numGlyphs, TsFontStyle *style,
                    TsGlyphLayer layer, TsColor color, TsInt32 x, TsInt32 y, TS_CONST TsRect *clipRect)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(entry);
    TS_UNUSED_PARAMETER(numGlyphs);
    TS_UNUSED_PARAMETER(style);
    TS_UNUSED_PARAMETER(layer);
    TS_UNUSED_PARAMETER(color);
    TS_UNUSED_PARAMETER(x);
    TS_UNUSED_PARAMETER(y);
    TS_UNUSED_PARAMETER(clipRect);
    return(TS_OK);
}

static TsResult
TsStubDC_setTransform(TsDC *dc, TsMatrix33 *m)
{
    TS_UNUSED_PARAMETER(dc);
    TS_UNUSED_PARAMETER(m);
    return TS_ERR_FUNCTION_NOT_SUPPORTED;
}


/***** Virtual function pointer array *****/

static TS_CONST TsDC_Funcs TsStubDC_func =
{
    TsStubDC_getPixel,
    TsStubDC_setPixel,
    TsStubDC_getDeviceClip,
    TsStubDC_setDeviceClip,
    TsStubDC_fillRect,
    TsStubDC_highlightRect,
    TsStubDC_drawLine,
    TsStubDC_drawImage,
    TsStubDC_drawGlyphs,
    TsStubDC_setTransform
};

/***** Constructors and destructor *****/

/*lint +fpn*/ /* be sure to check for NULL pointer issues for exported functions */

TsDC *
TsStubDC_new(TsMemMgr *memMgr)
{
    TsStubDC *stubDC;

    TS_SET_MEMSTR(memMgr, "TsStubDC_new");

    stubDC = TsMemMgr_malloc(memMgr, sizeof(TsStubDC));

    TS_CLEAR_MEMSTR(memMgr);

    if (stubDC != NULL)
    {
        if (TsDC_init(&stubDC->base, &TsStubDC_func, TsMemMgr_copyHandle(memMgr)) != TS_OK)
        {
            TsStubDC_delete(&stubDC->base);
            stubDC = NULL;
        }
    }

    return (TsDC *)(stubDC);
}

void
TsStubDC_delete(TsDC *dc)
{
    TsStubDC *stubDC;
    TsMemMgr *memMgr;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(dc);

    stubDC = (TsStubDC *)dc; /*lint !e826 suppress 'Suspicious pointer-to-pointer
                                    conversion (area too small)' message. We are casting
                                    the passed in pointer back to the object malloced
                                    in TsStubDC_new */

    memMgr = stubDC->base.memMgr;

    (void)TsDC_done(&stubDC->base);

    TS_SET_MEMSTR(memMgr, "TsStubDC_delete");
    TsMemMgr_free(memMgr, stubDC);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
