/*****************************************************************************
 *
 *  itfnteng.c
 *
 *  Implements itype-specific classes derived from TsFontEngine, TsFont
 *  and TsFontStyle.
 *
 *  Copyright (C) 2003, 2007, 2008, 2011, 2012, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsfnteng.h"
#include "pvfnteng.h"
#include "tsitype.h"
#include "tsmem.h"
#include "tsglyph.h"
#include "tsfont.h"
#include "tsfontst.h"
#include "itglyph.h"
#include "otreqtab.h"
#include "pvfont.h"

/****************** Local macros *********************************/
#define STYLE_FLAG_IS_SUPERSCRIPT           (0x01)
#define STYLE_FLAG_IS_SUBSCRIPT             (0x02)
#define STYLE_FLAG_DRAW_EDGE_LAYER          (0x10)
#define STYLE_FLAG_DRAW_EDGE_LAYER_AFTER_TEXT (0x20)

#define FONT_FLAG_IS_STROKE_FONT            (0x01)
#define FONT_FLAG_IS_FIXED_PITCH            (0x02)
#define FONT_FLAG_IS_THAI_PRIVATE_USE_AREA_POPULATED (0x04)
#define FONT_IS_THAI_PUA_FLAG_VALID         (0x08)
#define FONT_FLAG_HAS_ICON_TABLE            (0x10)
#define FONT_FLAG_HAS_KERN_TABLE            (0x20)

#define TS_INVALID_CMAP_VALUE               (0xFFFF)
#define TS_MAX_FONT_NAME_LEN                (1000)

#define TS_ITYPE_ERROR_MSG(wtlefunc, itypefunc, err) \
    TS_UNUSED_PARAMETER(err); /* Suppress Klocwork error about unused value */ \
    TS_PRINTF_DEBUG(("ERROR:   iType %s() returned error %ld to WTLE %s()\n", (itypefunc), (err), (wtlefunc)))

#define IS_ITYPE_ERROR(err) ((err) != SUCCESS)
#define IS_ITYPE_MALLOC_ERROR(err) (((err) == ERR_MALLOC_FAIL) || ((err) == ERR_REALLOC_FAIL))

#ifndef TS_DISABLE_CFR
#define IS_CFE_ERROR(err) ((err) != CFE_SUCCESS)
#define DOUBLE_TO_FIXED(x) ((x < 0) ? (-(long)((-x * (double)TS_FIXED_ONE) + 0.5)) : ((long)((x * (double)TS_FIXED_ONE) + 0.5)))
#endif

#define ITYPE_FONT_ENGINE_NAME "iType"

#if 0
#define TsTag_ItFontEngData TsMakeTag('i','f','e','d')      /* set when there is an iType memory failure in iType_initFont() (FS_set_font() failed)*/
#define TsTag_ItFontData TsMakeTag('i','f','o','d')         /* set when there is an iType memory failure in getTable() (FS_get_table() failed) */
#define TsTag_ItFontStyleData TsMakeTag('i','s','t','l')    /* set when there is an iType memory failure in getExternalData() (FS_get_glyphmap() failed) */
#endif


/* Define wrapper macros that deal with different iType capabilities */
#ifdef TS_ITYPE_SUPPORTS_NEW_CLIENT /* Each font engine and font will have its own iType client */

#define TS_ITYPE_NEW_CLIENT(state, heapSizeIncrease) FS_new_client(state, heapSizeIncrease)
#define TS_ITYPE_END_CLIENT(state) FS_end_client(state)
#define TS_ITYPE_SET_FONT(state, name) (SUCCESS)
#define TS_ITYPE_SET_FONT_CLEANUP_AND_RETURN_NULL_IF_ERROR(state, name)

#elif defined(TS_ITYPE_PARTIALLY_SUPPORTS_NEW_CLIENT) /* Each font engine will have its own iType client  */

#define TS_ITYPE_NEW_CLIENT(state, heapSizeIncrease) (state)
#define TS_ITYPE_END_CLIENT(state) (SUCCESS)
#define TS_ITYPE_SET_FONT(state, name) FS_set_font(state, name)
#define TS_ITYPE_SET_FONT_CLEANUP_AND_RETURN_NULL_IF_ERROR(state, name)\
    err = FS_set_font(state, name);\
    if IS_ITYPE_ERROR(err) { deleteStyle(style); return(NULL); }

#else /* One and only one iType client */

#define TS_ITYPE_NEW_CLIENT(state, heapSizeIncrease) (state)
#define TS_ITYPE_END_CLIENT(state) (SUCCESS)
#define TS_ITYPE_SET_FONT(state, name) FS_set_font(state, name)
#define TS_ITYPE_SET_FONT_CLEANUP_AND_RETURN_NULL_IF_ERROR(state, name)\
    err = FS_set_font(state, name);\
    if IS_ITYPE_ERROR(err) { deleteStyle(style); return(NULL); }
#define FS_new_client(state, heapSizeIncrease)  (state)
#define FS_end_client(state) (SUCCESS)

#endif


/* Define local macro for setting the value of an iType flag */
#define TS_ITYPE_SET_FLAG(renderFlags, rflag, state, flags, on, off) \
    if (TS_GET_FLAG(renderFlags, rflag))    \
    {                                       \
        if (!TS_GET_FLAG(flags, on))        \
            FS_set_flags(state, on);        \
    }                                       \
    else                                    \
    {                                       \
        if (TS_GET_FLAG(flags, on))         \
            FS_set_flags(state, off);       \
    }


/*******************************************************************
 *******************************************************************
 *
 * Implement ItFontStyle class (derived from TsFontStyle)
 *
 *******************************************************************
 *******************************************************************/


static void setTextLayer(TS_CONST ItFontStyleData *sd)
{
    FS_ULONG flag;

    if (sd->edge == TS_EDGE_OUTLINED)
    {
#ifdef TS_ITYPE_SUPPORTS_OUTLINE_WIDTH
        FS_set_outline_width(sd->fnt->state, sd->edgeWidth);
        flag = FLAGS_OUTLINED_UNFILLED;
#else
        flag = FLAGS_OUTLINED;
#endif
    }
    else
    {
        flag = FLAGS_NO_EFFECT;
    }

    FS_set_flags(sd->fnt->state, flag);
}

static void setEdgeLayer(TS_CONST ItFontStyleData *sd)
{
    FS_ULONG flag;
    FS_STATE *state;

    state = sd->fnt->state;

    /* Determine the iType edge effect flags */
    {
        switch (sd->edge)
        {
        case TS_EDGE_EMBOSSED:
            flag = FLAGS_EMBOSSED;
            break;
        case TS_EDGE_ENGRAVED:
            flag = FLAGS_ENGRAVED;
            break;
#ifdef TS_ITYPE_SUPPORTS_OUTLINE_WIDTH
        case TS_EDGE_UNIFORM:  /* use a filled outline */
            flag = FLAGS_OUTLINED_FILLED;
            FS_set_outline_width(state, sd->edgeWidth);
            FS_set_outline_opacity(state, sd->outlineOpacity);
            break;
        case TS_EDGE_UNFILLED: /* use an unfilled outline */
            flag = FLAGS_OUTLINED_UNFILLED;
            FS_set_outline_width(state, sd->edgeWidth);
            FS_set_outline_opacity(state, sd->outlineOpacity);
            break;
        case TS_EDGE_GLOW: /* use a glowing outline */
#ifdef TS_ITYPE_SUPPORTS_FS_OUTLINED_SOFT
            flag = FLAGS_OUTLINED_SOFT;
#else
            flag = FLAGS_OUTLINED_UNFILLED; /* if soft outline not supported then return an unfilled outline */
#endif
            FS_set_outline_width(state, sd->edgeWidth);
            FS_set_outline_opacity(state, sd->outlineOpacity);
            break;
#else   /* outline width, filled outline and outined soft are not supported in earlier iType versions */
        case TS_EDGE_UNIFORM:
        case TS_EDGE_UNFILLED:
        case TS_EDGE_GLOW:
            flag = FLAGS_OUTLINED;
            break;
#endif
        default:
            flag = FLAGS_NO_EFFECT;
            break;
        }
        /* If outlined soft is supported then glow effect is generated -
         * otherwise an unfilled outline is returned. */


        FS_set_flags(state, (FS_LONG)flag);
    }
}


static TsResult
setFontStyle(ItFontStyleData *sd)
{
    FS_LONG err;
    FS_ULONG flags;
    FS_STATE *state;

    state = sd->fnt->state;

#ifndef TS_ITYPE_SUPPORTS_NEW_CLIENT
    /* Set the current font */
    err = TS_ITYPE_SET_FONT(state, sd->fnt->name);
    if (IS_ITYPE_ERROR(err))
    {
        TS_ITYPE_ERROR_MSG("itfnteng: setFontStyle", "FS_set_font", err);
        return(TS_ERR_FM_INIT_STYLE_FAILED);
    }

#else /* TS_ITYPE_SUPPORTS_NEW_CLIENT */
    /* If the fontStyle hasn't changed then we are done -
     * otherwise set the font's style value to NULL in case of error in code that follows */
    if (sd->fontdata->style == sd)
        return(TS_OK);
    else
        sd->fontdata->style = NULL;
#endif


    /* Set the stroke width (only affects stroke fonts) */
    if (TS_GET_FLAG(sd->fnt->flags, FONT_FLAG_IS_STROKE_FONT) != 0)
    {
        err = FS_set_stroke_pct(state, (FS_FIXED)sd->stroke_pct);
        if (IS_ITYPE_ERROR(err))
        {
            TS_ITYPE_ERROR_MSG("itfnteng: setFontStyle", "FS_set_stroke_pct", (long)err);
            return(TS_ERR_FM_INIT_STYLE_FAILED);
        }
    }

    /* Set the boldness */
#ifdef TS_ITYPE_SUPPORTS_PSEUDO_BOLD
    err = FS_set_bold_pct(state, (FS_FIXED)sd->bold_pct);
    if (IS_ITYPE_ERROR(err))
    {
        TS_ITYPE_ERROR_MSG("itfnteng: setFontStyle", "FS_set_bold_pct", (long)err);
        return(TS_ERR_FM_INIT_STYLE_FAILED);
    }
#endif

    /* Set the iType flags. Only call FS_set_flags for those flags that have
     * changed. Get the current flags and effective exclusive-or each 
     * flag with current setting to determine if call needs to be made.
     *
     * Since flags were added to iType over time, use version-dependent #ifdefs
     * (defined in tsitype.h), as needed, to determine whether a flag can be set.
     */
    flags = FS_get_flags(state);

    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_SOFTENED, state, flags, FLAGS_SOFTENED_ON, FLAGS_SOFTENED_OFF);
#ifdef TS_ITYPE_SUPPORTS_AUTOHINT_FLAGS 
    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_FORCE_AUTOHINT, state, flags, FLAGS_FORCE_AUTOHINT, FLAGS_FORCE_AUTOHINT_OFF);
    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_DISABLE_AUTOHINT, state, flags, FLAGS_AUTOHINT_OFF, FLAGS_AUTOHINT_ON);
#endif
    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_DISABLE_HINTS, state, flags, FLAGS_HINTS_OFF, FLAGS_HINTS_ON);
    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_DROPOUTS, state, flags, FLAGS_DROPOUTS_ON, FLAGS_DROPOUTS_OFF);
    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_CHECK_CONTOUR_WINDING, state, flags, FLAGS_CHECK_CONTOUR_WINDING_ON, FLAGS_CHECK_CONTOUR_WINDING_OFF);
#ifdef TS_ITYPE_SUPPORTS_BOLD_METHOD_FLAGS
    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_ADD_WEIGHT_BOLD, state, flags, FLAGS_ADD_WEIGHT_ON, FLAGS_ADD_WEIGHT_OFF);
    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_FRACTIONAL_BOLD, state, flags, FLAGS_FRACTBOLD_ON, FLAGS_FRACTBOLD_OFF);
    TS_ITYPE_SET_FLAG(sd->renderFlags, TS_REGULAR_BOLD, state, flags, FLAGS_REGULARBOLD_ON, FLAGS_REGULARBOLD_OFF);
#endif

    /* Set the scale */
    err = FS_set_scale(state, sd->m.a, sd->m.b, sd->m.c, sd->m.d);
    if (IS_ITYPE_ERROR(err))
    {
        TS_ITYPE_ERROR_MSG("itfnteng: setFontStyle", "FS_set_scale", (long)err);
        return(TS_ERR_FM_INIT_STYLE_FAILED);
    }
#ifdef TS_RUNTIME_EDGE_RENDER
    FS_set_csm(state, sd->insideCutoff,
                      sd->outsideCutoff,
                      sd->gamma);

    if(sd->useDefaultCSM)
        FS_set_flags(state, FLAGS_DEFAULT_CSM_ON);
    else
        FS_set_flags(state, FLAGS_DEFAULT_CSM_OFF);

    FS_set_csm_adjustments(state, sd->sharpnessOffset,
                                  sd->sharpnessSlope,
                                  sd->thicknessOffset,
                                  sd->thicknessSlope);
#endif

    sd->fontdata->style = sd;

    return(TS_OK);
}


/* Implement TsFontStyleFuncs functions */

static void
deleteStyle(void *data)
{
    TsMemMgr *memMgr;
    ItFontStyleData *sd;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(data)

    sd = (ItFontStyleData *) data;

    sd->fontdata->style = NULL;

    if (sd->gposScaleDataCache != NULL) TsDynamicArray_delete(sd->gposScaleDataCache);

    memMgr = sd->fontdata->eng->memMgr;
    TS_SET_MEMSTR(memMgr, "iType glue: deleteStyle");
    TsMemMgr_free(memMgr, sd);
    TS_CLEAR_MEMSTR(memMgr);
}

#ifdef TS_ITYPE_SUPPORTS_FS_GET_GPOS_SCALE
static TsBool
TsGposScaleCache_findId(TS_CONST TsGposScaleDataCache *cache, TsUInt16 index, TsUInt16 *du, TsMatrix *m, TsFixed *xppm, TsFixed *yppm)
{
    TsIndex i;
    TsGposScaleData data;

    if (cache == NULL) return 0;

    data.idRangeEnd = data.idRangeStart = index;
    i = TsDynamicArray_findIndex(cache, &data);
    if (i < 0)
    {
        return 0;
    }
    else
    {
        TsGposScaleData *d = TsDynamicArray_element(cache, i);
        if(d == NULL)
            return 0;
        *du = d->du;
        *m = d->m;
        *xppm = d->xppm;
        *yppm = d->yppm;
        return 1;
    }
}

static TsInt32
TsGposScaleData_compare(TS_CONST TsGposScaleData *objectOne, TS_CONST TsGposScaleData *objectTwo)
{
    /* any overlap is considered an equal range.
       we rely on real data from iType having valid, non-overlapping range.
       the overlap we count on is from TsGposScaleCache_findId() (above) that uses
       single index ranges to find the real range in the array. */
    if (objectOne->idRangeEnd < objectTwo->idRangeStart) return -1;
    else if (objectOne->idRangeStart > objectTwo->idRangeEnd) return 1;
    else return 0;
}

static void
TsGPosScaleCache_add(TsGposScaleDataCache **cache_p, TsMemMgr *memMgr, TsUInt16 idRangeStart, TsUInt16 idRangeEnd, TsUInt16 du, TS_CONST TsMatrix *m, TsFixed xppm, TsFixed yppm)
{
    TsGposScaleDataCache *cache = *cache_p;
    TsGposScaleData data;
    if (cache == NULL)
    {
        cache = TsDynamicArray_new(memMgr, sizeof(TsGposScaleData),
                   NULL,
                   NULL,
                   (TsInt32 (*)(void *, void *))TsGposScaleData_compare,
                   NULL);
        if (cache == NULL) return;
        *cache_p = cache;
        TsDynamicArray_setGrowthElemCount(cache, 2);
    }
    data.du = du;
    data.idRangeEnd = idRangeEnd;
    data.idRangeStart = idRangeStart;
    data.m = *m;
    data.xppm = xppm;
    data.yppm = yppm;
    TsDynamicArray_insert(cache, &data);
}
#endif

static TsResult
getGlyphScale(void *data, TsUInt16 index, TsUInt16 *du, TsMatrix *m, TsFixed *xppm, TsFixed *yppm)
{
#ifndef TS_ITYPE_SUPPORTS_FS_GET_GPOS_SCALE
    ItFontStyleData *sd;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)
    TS_UNUSED_PARAMETER(index);

    sd = (ItFontStyleData *)data;

    *du = TsFixed_trunc(sd->dupem);
    m->a = sd->m.a;
    m->b = sd->m.b;
    m->c = sd->m.c;
    m->d = sd->m.d;
    *xppm = sd->xppem;
    *yppm = sd->yppem;
#else
    ItFontStyleData *sd;
    TsResult result;
    TsUInt16 idRangeStart, idRangeEnd;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)

    sd = (ItFontStyleData *) data;

    if (TsGposScaleCache_findId(sd->gposScaleDataCache, index, du, m, xppm, yppm))
    {
        return TS_OK;
    }
    result = setFontStyle(sd);
    if (result != TS_OK) return(result);

    /* Set to no effect regardless of edge effect - don't worry - this is reset each time we get a glyph */
    FS_set_flags(sd->fnt->state, FLAGS_NO_EFFECT);

    if (FS_get_gpos_scale(sd->fnt->state, index, du, &m->a, &m->b, &m->c, &m->d, xppm, yppm, &idRangeStart, &idRangeEnd) != SUCCESS)
    {
        return(TS_ERR_FM_GET_GLYPH_SCALE_FAILED);
    }
    TsGPosScaleCache_add(&sd->gposScaleDataCache, sd->fontdata->eng->memMgr, idRangeStart, idRangeEnd, *du, m, *xppm, *yppm);
#endif
    return(TS_OK);
}

static TsResult
getGlyphPts(void *data, TsUInt16 index,
                                   TsInt16 num, TsUInt16 *pts,
                                   TsFixed26_6 *x, TsFixed26_6 *y)
{
    ItFontStyleData *sd;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)

    sd = (ItFontStyleData *) data;

    result = setFontStyle(sd);
    if (result != TS_OK) return(result);

    /* Set to no effect regardless of edge effect - don't worry - this is reset each time we get a glyph */
    FS_set_flags(sd->fnt->state, FLAGS_NO_EFFECT);

    if (FS_get_gpos_pts(sd->fnt->state, index, (FS_USHORT)num, pts, (FS_LONG *)x, (FS_LONG *)y) != SUCCESS)
    {
        return(TS_ERR_FM_GET_GLYPH_PTS_FAILED);
    }

    return(TS_OK);
}

extern int TsGlyph_getNumRef(TS_CONST TsGlyph *glyph);
void *TsGlyph_getPrivateData(TS_CONST TsGlyph *glyph);


#ifdef TS_ITYPE_SUPPORTS_GLYPHMAP


static FS_USHORT resolveRenderStyle(TsRenderStyle renderStyle)
{
    FS_USHORT resolved;

    resolved = 0;

    if (renderStyle == 0)   /* 0 indicates to use default */
    {
        resolved = FS_MAP_GRAYMAP | FS_MAP_BITMAP;
    }
    else
    {
        if ((renderStyle & TS_RENDER_BINARY) != 0)      resolved |= FS_MAP_BITMAP;
        if ((renderStyle & TS_RENDER_GRAYSCALE2)!= 0)   resolved |= FS_MAP_GRAYMAP2;
        if ((renderStyle & TS_RENDER_GRAYSCALE4)!= 0)   resolved |= FS_MAP_GRAYMAP4;
        if ((renderStyle & TS_RENDER_GRAYSCALE8)!= 0)   resolved |= FS_MAP_GRAYMAP8;
        if ((renderStyle & TS_RENDER_GRAYSCALE)!= 0)    resolved |= FS_MAP_GRAYMAP;
        if ((renderStyle & TS_RENDER_RASTER_ICON)!= 0)  resolved |= FS_MAP_RASTER_ICON;
        if ((renderStyle & TS_RENDER_VECTOR_ICON)!= 0)  resolved |= FS_MAP_VECTOR_ICON;

        if ((renderStyle & TS_RENDER_EDGE_TECH)!= 0)
        {
            if ((renderStyle & (TS_RENDER_GRAYSCALE | TS_RENDER_GRAYSCALE2 | TS_RENDER_GRAYSCALE4 | TS_RENDER_GRAYSCALE8)) == 0)
#ifdef TS_RUNTIME_EDGE_RENDER
                /* If Edge Tech is selected but not grayscale then set render to the default Edge Tech*/
                resolved |= FS_MAP_EDGE_TECH;
#else
                /* If Edge Tech is selected but not grayscale then set render to the default Edge grayscale */
                resolved |= FS_MAP_EDGE_TECH | FS_MAP_GRAYMAP;
#endif
            else
            /* If Edge Tech is selected and one or more bit depth options are selected then set the corresponding Edge bit depth option */
            {
                if ((renderStyle & TS_RENDER_GRAYSCALE)!= 0)  resolved |= FS_MAP_EDGE_TECH;
                if ((renderStyle & TS_RENDER_GRAYSCALE2)!= 0) resolved |= FS_MAP_EDGE_GRAYMAP2;
                if ((renderStyle & TS_RENDER_GRAYSCALE4)!= 0) resolved |= FS_MAP_EDGE_GRAYMAP4;
                if ((renderStyle & TS_RENDER_GRAYSCALE8)!= 0) resolved |= FS_MAP_EDGE_GRAYMAP8;
            }
        }
#ifdef TS_ITYPE_SUPPORTS_DISTANCE_FIELD
        if ((renderStyle & TS_RENDER_DISTANCE_FIELD)!= 0)
        {
            resolved = FS_MAP_DISTANCEFIELD;
        }
#endif
    }

    return(resolved);
}


#else

static FS_GLYPHMAP* FS_get_glyphmap(FS_STATE *sp, FS_ULONG id, FS_USHORT type)
{
    if ((type & FS_MAP_BITMAP) != 0)
        return(FS_GLYPHMAP*)FS_get_bitmap(sp, id);
    else
        return(FS_GLYPHMAP*)FS_get_graymap(sp, id);
}

static FS_USHORT resolveRenderStyle(TsRenderStyle renderStyle)
{
    if (renderStyle == TS_RENDER_BINARY)
        return(FS_MAP_BITMAP);
    else
        return(FS_MAP_GRAYMAP4);
}


#endif



static TsResult
getExternalData(TS_CONST TsGlyph *glyph, TsInt32 glyphID, TsGlyphLayer layers)
{
    FS_STATE *state;
    FS_ULONG uIndex;
    ItGlyphData *glyphData;
    ItFontStyleData *styleData;
    TsMemMgr *memMgr;
    FS_LONG err;

    glyphData = TsGlyph_getPrivateData(glyph);
    if (glyphData == NULL)
        return(TS_ERR);
    styleData = glyphData->style;
    state  = styleData->fnt->state;
    uIndex = (FS_ULONG)glyphID;
    memMgr = styleData->fontdata->eng->memMgr;
    glyphData->layers = layers;

    /* Get the primary text layer */
    if ((layers & TS_GLYPH_TEXT_LAYER) != 0)
    {
        setTextLayer(styleData);

        if ((layers & TS_GLYPH_OPENVG) == 0)
        {
            glyphData->textLayer = FS_get_glyphmap(state, uIndex, styleData->glyphType);
            if ((glyphData->textLayer == NULL) && (memMgr != NULL))
            {
                err = FS_error(state);

                if (IS_ITYPE_MALLOC_ERROR(err))
                {
                    TsMemMgrMessageData md;
                    md.bytesNeeded = 0;
                    md.freeMaximumPossible = TRUE;
                    md.senderTag = TsTag_memMgrFntEng;
                    md.senderID = 0;
                    md.sender = (void *)styleData;

                    while ((glyphData->textLayer == NULL) && (IS_ITYPE_MALLOC_ERROR(err)) &&
                        (TS_OK == TsMemMgr_reduce(memMgr, &md)))
                    {
                        glyphData->textLayer = FS_get_glyphmap(state, uIndex, styleData->glyphType);
                        err = FS_error(state);
                    }
                }
            }
        }
        else
        {
#ifdef TS_ENABLE_OPENVG
            FS_USHORT typeToGet;

            glyphData->layers = (layers & TS_GLYPH_OPENVG);
            switch (glyphData->layers)
            {
                case TS_GLYPH_VGPATH_SCALED:
                    typeToGet = FS_VGPATHSCALED;
                    break;
                case TS_GLYPH_VGPATH_UNSCALED:
                    typeToGet = FS_VGPATHUNSCALED;
                    break;
                case TS_GLYPH_VGBITMAP:
                    typeToGet = FS_VGBITMAP;
                    break;
                case TS_GLYPH_VGGRAYMAP:
                    typeToGet = FS_VGGRAYMAP;
                    break;
                default:
                    TS_ASSERT(0);
                    return TS_ERR;
            }

            glyphData->textLayer = FS_get_VGglyph(state, glyphID, typeToGet);
#else
            glyphData->textLayer = NULL;
#endif
        }
    }
    else
    {
        glyphData->textLayer = NULL;
    }

    /* Get the edge layer */
    if (((styleData->flags & STYLE_FLAG_DRAW_EDGE_LAYER) != 0) && ((layers & TS_GLYPH_EDGE_LAYER) != 0))
    {
        setEdgeLayer(styleData);

        if ((layers & TS_GLYPH_OPENVG) == 0)
        {
            glyphData->edgeLayer = FS_get_glyphmap(state, uIndex, styleData->glyphType);
            if ((glyphData->edgeLayer == NULL) && (memMgr != NULL))
            {
                err = FS_error(state);
                if (IS_ITYPE_MALLOC_ERROR(err))
                {
                    TsMemMgrMessageData md;
                    md.bytesNeeded = 0;
                    md.freeMaximumPossible = TRUE;
                    md.senderTag = TsTag_memMgrFntEng;
                    md.senderID = 0;
                    md.sender = (void *)styleData;

                    while ((glyphData->edgeLayer == NULL) && (IS_ITYPE_MALLOC_ERROR(err)) &&
                        (TS_OK == TsMemMgr_reduce(memMgr, &md)))
                    {
                        glyphData->edgeLayer = FS_get_glyphmap(state, uIndex, styleData->glyphType);
                        err = FS_error(state);
                    }
                }
            }
        }
        else
        {
#ifdef TS_ENABLE_OPENVG
            FS_USHORT typeToGet;

            glyphData->layers = (layers & TS_GLYPH_OPENVG);
            switch (glyphData->layers)
            {
                case TS_GLYPH_VGPATH_SCALED:
                    typeToGet = FS_VGPATHSCALED;
                    break;
                case TS_GLYPH_VGPATH_UNSCALED:
                    typeToGet = FS_VGPATHUNSCALED;
                    break;
                case TS_GLYPH_VGBITMAP:
                    typeToGet = FS_VGBITMAP;
                    break;
                case TS_GLYPH_VGGRAYMAP:
                    typeToGet = FS_VGGRAYMAP;
                    break;
                default:
                    TS_ASSERT(0);
                    return TS_ERR;
            }

            glyphData->edgeLayer = FS_get_VGglyph(state, glyphID, typeToGet);

#else
            glyphData->edgeLayer = NULL;
#endif
        }
    }
    else
    {
        glyphData->edgeLayer = NULL;
    }

    if (glyphData->edgeLayer == NULL && glyphData->textLayer == NULL)
        return(TS_ERR_FM_INIT_GLYPH_FAILED);
    else
        return(TS_OK);
}


static TsGlyph *
constructNewGlyph(void *style)
{
    ItGlyphData *glyphData;
    ItFontStyleData *styleData;
    TsGlyph *glyph;
    TsMemMgr *memMgr;

    styleData = (ItFontStyleData *) style;
    if (styleData == NULL) return(NULL);

    memMgr = styleData->fontdata->eng->memMgr;

    TS_SET_MEMSTR(memMgr, "iType glue: constructNewGlyph (glyph data)");
    glyphData = TsMemMgr_malloc(memMgr, sizeof(ItGlyphData));
    TS_CLEAR_MEMSTR(memMgr);

    TS_RETURN_NULL_IF_NULL(glyphData);

    glyphData->edgeLayer = NULL;
    glyphData->textLayer = NULL;
    glyphData->style = styleData;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    {
        TsGlyphFuncs funcTable;    /* function pointer table */
        ItypeInitGlyphFuncs(&funcTable);
        glyph = TsGlyph_newex(memMgr, &funcTable, glyphData);
    }
#else
    {
        TS_CONST TsGlyphFuncs *funcs;
        funcs = &itype_glyph_func;
        glyph = TsGlyph_newex(memMgr, funcs, glyphData);
    }
#endif

    if (glyph == NULL)
    {
        TS_SET_MEMSTR(memMgr, "iType glue: constructNewGlyph (error)");
        TsMemMgr_free(memMgr, glyphData);
        TS_CLEAR_MEMSTR(memMgr);
    }

    return(glyph);
}



static TsGlyph *
getGlyph(void *styleData, TsInt32 glyphID, TsGlyph *returnedGlyph, TsGlyphLayer layers)
{
    TsGlyph *glyph;
    TsResult result;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(styleData)

    if (returnedGlyph != NULL)
    {
        if (TsGlyph_getNumRef(returnedGlyph) == 1)
        {
            TsGlyph_releaseExternalData(returnedGlyph);
            glyph = returnedGlyph;
        }
        else
        {
            TsGlyph_releaseHandle(returnedGlyph);
            glyph = constructNewGlyph(styleData);
        }
    }
    else
    {
        glyph = constructNewGlyph(styleData);

    }

    if (glyph == NULL)
    {
        TS_PRINTF_DEBUG(("WARNING: returning NULL from getGlyph() (could not construct glyph)\n"));
        return(NULL);
    }

    if (setFontStyle(styleData) != TS_OK)
    {
        TsGlyph_releaseHandle(glyph);
        TS_PRINTF_DEBUG(("WARNING: returning NULL from getGlyph() (setFontStyle failed)\n"));
        return(NULL);
    }

    result = getExternalData(glyph, glyphID, layers);
    if (result != TS_OK)
    {
        TsGlyph_releaseHandle(glyph);
        TS_PRINTF_DEBUG(("WARNING: returning NULL from getGlyph() (getExternalData failed)\n"));
        return(NULL);
    }

    return(glyph);
}

static TsResult
mapChar(void *data, TsInt32 charID, TsInt32 *glyphID)
{
    ItFontData *fd;
    FS_LONG err;
    Fontdata *d;

    d = (Fontdata *) data;

    TS_ASSERT_AND_RETURN_VALUE((d->isCFE == FALSE), TS_ERR_FM_INVALID_FONTDATA);

    fd = (ItFontData *)(d->fontdata);

    *glyphID = 0;

    if (charID < 0)
        return(TS_ERR_FM_INVALID_CHARID);

    err = TS_ITYPE_SET_FONT(fd->state, d->name);
    if (IS_ITYPE_ERROR(err))  /*lint !e774*/
        return(TS_ERR_FM_MAPCHAR_FAILED);

#ifndef TS_ITYPE_SUPPORTS_NEW_CLIENT
    if (setCmap(fd) != SUCCESS)
        return(TS_ERR_FM_MAPCHAR_FAILED);
#endif

#ifndef TS_DISABLE_CFR
    if(d->pCFE != NULL)
    {
        FS_USHORT x_glyphID = 0;
        err = CFE_get_unicode_data_for_index(d->pCFE, (FS_ULONG)charID, fd->componentIndex, &x_glyphID);

        *glyphID = x_glyphID;

        if(IS_CFE_ERROR(err))
            return TS_ERR_FM_MAPCHAR_FAILED;
    }
    else
#endif
    {
        *glyphID = (TsInt32)FS_map_char(fd->state, (FS_ULONG)charID);
    }

    return(TS_OK);
}

static TsBool
isThaiPrivateUseAreaPopulated(Fontdata *fd)
{
    TsInt32 glyphID = 0;
    TsUInt32 unicodeVal;
    TsResult result;

    TS_ASSERT_AND_RETURN_VALUE((fd->isCFE == FALSE), FALSE);

    /* The Thai Private Use Area range is U+F700 to U+F71A
     * A common technique is to store alternate Thai glyphs in this range
     * for use as part of a "poor man's" GSUB/GPOS algorithm.
     * If there is a glyph for each code in this rang then this function
     * returns TRUE. The function doesn't truly detect that the glyphs
     * are Thai. It is possible that  these PUA codes are used for
     * some other purpose, in which case use of this function could
     * cause confusion.
     */

    for(unicodeVal=0xF700; unicodeVal <= 0xF71A; unicodeVal++)
    {
        /* check if the corresponding glyph exists in this font */
        result = mapChar(fd, unicodeVal, &glyphID);
        if(glyphID == 0 || result != TS_OK)
        {
            /* if we did not find a glyph,
            then the Thai Private Use Area must not be fully populated */
            return FALSE;
        }
    }

    /* we found all the glyphs, ergo the Thai Private Use Area is fully populated */
    return TRUE;
}

static TsBool
getBoolMetric(void *data, TsFontMetric metric)
{
    TsBool value;
    ItFontStyleData *sd;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(data, FALSE)

    sd = (ItFontStyleData *) data;

    switch (metric)
    {
    case TS_FONT_DO_UNDERLINE:
        value = TS_GET_FLAG(sd->emphasis, TS_EMPHASIS_UNDERLINE);
        break;
    case TS_FONT_DO_STRIKEOUT:
        value = TS_GET_FLAG(sd->emphasis, TS_EMPHASIS_STRIKEOUT);
        break;
    case TS_FONT_DO_OVERLINE:
        value = TS_GET_FLAG(sd->emphasis, TS_EMPHASIS_OVERLINE);
        break;
    case TS_FONT_DRAW_EDGE_LAYER:
        value = TS_GET_FLAG(sd->flags, STYLE_FLAG_DRAW_EDGE_LAYER);
        break;
    case TS_FONT_DRAW_EDGE_LAYER_AFTER_TEXT:
        value = TS_GET_FLAG(sd->flags, STYLE_FLAG_DRAW_EDGE_LAYER_AFTER_TEXT);
        break;
    case TS_FONT_IS_COMPLEX_TO_DISPLAY:
        value = TS_GET_FLAG(sd->flags, (STYLE_FLAG_DRAW_EDGE_LAYER | STYLE_FLAG_IS_SUPERSCRIPT | STYLE_FLAG_IS_SUBSCRIPT)) |
                TS_GET_FLAG(sd->emphasis, (TS_EMPHASIS_UNDERLINE | TS_EMPHASIS_STRIKEOUT | TS_EMPHASIS_OVERLINE));
        break;
    case TS_FONT_IS_SUPERSCRIPT:
        value = TS_GET_FLAG(sd->flags, STYLE_FLAG_IS_SUPERSCRIPT);
        break;
    case TS_FONT_IS_SUBSCRIPT:
        value = TS_GET_FLAG(sd->flags, STYLE_FLAG_IS_SUBSCRIPT);
        break;
    case TS_FONT_IS_ITALIC:
        value = TS_GET_FLAG(sd->emphasis, TS_EMPHASIS_ITALIC);
        break;
    case TS_FONT_IS_BOLD:
        value = TS_GET_FLAG(sd->emphasis, TS_EMPHASIS_BOLD);
        break;
    case TS_FONT_IS_PAIRWISE_KERNING_SUPPORTED:
        value = TS_GET_FLAG(sd->fnt->flags, FONT_FLAG_HAS_KERN_TABLE);
        break;
    case TS_FONT_IS_TO_RENDER_COLOR_ICONS:
        if ((sd->glyphType & (TS_RENDER_RASTER_ICON | TS_RENDER_VECTOR_ICON)) != 0)
            value = TRUE;
        else
            value = FALSE;
        break;
    case TS_FONT_IS_FIXED_PITCH:
        value = TS_GET_FLAG(sd->fnt->flags, FONT_FLAG_IS_FIXED_PITCH);
        break;
    case TS_FONT_IS_THAI_PRIVATE_USE_AREA_POPULATED:
        if(TS_GET_FLAG(sd->fnt->flags, FONT_IS_THAI_PUA_FLAG_VALID))
        {
            value = TS_GET_FLAG(sd->fnt->flags, FONT_FLAG_IS_THAI_PRIVATE_USE_AREA_POPULATED);
        }
        else
        {
            if (isThaiPrivateUseAreaPopulated(sd->fontdata))
            {
                sd->fnt->flags |= FONT_FLAG_IS_THAI_PRIVATE_USE_AREA_POPULATED;
                value = TRUE;
            }
            else
            {
                value = FALSE;
            }
            sd->fnt->flags |= FONT_IS_THAI_PUA_FLAG_VALID;
        }
        break;
    default:
        value = FALSE;
        break;
    }

    return(value);
}


static TsFixed
getFixedMetric(void *data, TsFontMetric metric)
{
    TsFixed value;
    ItFontStyleData *sd;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(data, 0)

    sd = (ItFontStyleData *) data;

    switch (metric)
    {
    case TS_FONT_X_BASELINE_OFFSET:
        value = sd->xBaselineOffset;
        break;
    case TS_FONT_Y_BASELINE_OFFSET:
        value = sd->yBaselineOffset;
        break;
    case TS_FONT_ASCENDER:
        value = sd->ascender;
        break;
    case TS_FONT_DESCENDER:
        value = sd->descender;
        break;
    case TS_FONT_LEADING:
        value = sd->leading;
        break;
    case TS_FONT_X_SIZE:
        value = sd->xppem;
        break;
    case TS_FONT_Y_SIZE:
        value = sd->yppem;
        break;
    case TS_FONT_ITALIC_ANGLE:
        value = sd->italicAngle;
        break;
    case TS_FONT_ORIENTATION:
        value = sd->orientation;
        break;
    case TS_FONT_TYPO_ASCENDER:
        value = sd->typoAscender;
        break;
    case TS_FONT_TYPO_DESCENDER:
        value = sd->typoDescender;
        break;
    case TS_FONT_TYPO_LINEGAP:
        value = sd->typoLineGap;
        break;
    case TS_FONT_CURSOR_ASCENDER:
        value = sd->cursorAscender;
        break;
    case TS_FONT_CURSOR_DESCENDER:
        value = sd->cursorDescender;
        break;
    default:
        value = 0;
        break;
    }

    return(value);
}


#define SCALE_VALUE(value) \
                    (TsFixed_mulDiv(TsFixed_init(value), \
                    sd->m.d, TsFixed_init(sd->fnt->unitsPerEm)))

static TsInt32
getInt32Metric(void *data, TsFontMetric metric)
{
    TsFixed scaled;
    TsInt32 value;
    ItFontStyleData *sd;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(data, 0)

    sd = (ItFontStyleData *) data;

    switch (metric)
    {
        /* Thickness and position are returned in integer pixels.

           Strikeout and underline position values stored within the font
           are defined relative to the top of the line. This function returns
           the line's center relative to baseline, so we must subtract half
           the thickness of the line and use the floor function instead of rounding
        */

        case TS_FONT_STRIKEOUT_THICKNESS:
            scaled = SCALE_VALUE(sd->fnt->yStrikeoutSize);
            value = MAX(TsFixed_round(scaled),1);
            break;
        case TS_FONT_STRIKEOUT_POSITION:
            scaled = SCALE_VALUE(sd->fnt->yStrikeoutPosition - sd->fnt->yStrikeoutSize/2);
            value = TsFixed_floor(scaled);
            break;
        case TS_FONT_UNDERLINE_THICKNESS:
            scaled = SCALE_VALUE(sd->fnt->underlineThickness);
            value = MAX(TsFixed_round(scaled),1);
            break;
        case TS_FONT_UNDERLINE_POSITION:
            scaled = SCALE_VALUE(sd->fnt->underlinePosition - sd->fnt->underlineThickness/2);
            value = TsFixed_floor(scaled);
            break;
        case TS_FONT_OVERLINE_THICKNESS:
            /* Use underline thickness */
            scaled = SCALE_VALUE(sd->fnt->underlineThickness);
            value = MAX(TsFixed_round(scaled),1);
            break;
        default:
            value = 0;
            break;
    }

    return(value);
}

static void
designUnits2Pixels(TsFixed dupem, TS_CONST TsMatrix *m, TsInt16 x_du, TsInt16 y_du, TsFixed *x_pix, TsFixed *y_pix)
{
    TsFixed x_scaled, y_scaled;

    x_scaled = TsFixed_div(TsFixed_init(x_du), dupem);
    y_scaled = TsFixed_div(TsFixed_init(y_du), dupem);

    TsMatrix_transform2(m, x_scaled, y_scaled, x_pix, y_pix);
}

static void
getDesignUnits2Pixels(void *data, TsInt16 x_du, TsInt16 y_du, TsFixed *x_pix, TsFixed *y_pix)
{
    ItFontStyleData *sd;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(data)

    sd = (ItFontStyleData *) data;
    
    designUnits2Pixels(sd->dupem, &sd->m, x_du, y_du, x_pix, y_pix);
}

static TsResult
getBoundingBox(void *data, TsRect *boundingBox)
{
    ItFontStyleData *sd;
    sd = (ItFontStyleData *) data;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)

    *boundingBox = sd->boundingBox;

    return(TS_OK);
}

static TsResult
getGlyphMetrics(void *data, TsInt32 glyphID, TsGlyphMetrics *metrics)
{
    FS_STATE *state;
    FS_GLYPHMAP *glyphmap;

    TsResult result;
    ItFontStyleData *style;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(metrics)

    style = (ItFontStyleData *) data;
    state  = style->fnt->state;

    result = setFontStyle(style);
    if (result != TS_OK) return(result);

    /* Get the text layer */
    setTextLayer(style);
    glyphmap = FS_get_glyphmap(state, (FS_ULONG)glyphID, style->glyphType);
    if (glyphmap == NULL)
    {
        /* TODO: release some iType memory and try again */
        TS_MEMSET(metrics, 0, sizeof(TsGlyphMetrics));
        TS_PRINTF_DEBUG(("WARNING: returning NULL from FS_get_glyphmap() (getGlyphMetrics failed)\n"));
        return(TS_ERR_GLYPHMAP_NOT_FOUND);
    }

    /* Get the advance metrics */
    metrics->advance.x = glyphmap->dx;
    metrics->advance.y = -glyphmap->dy;

    if (glyphmap->i_dx == 0 && glyphmap->i_dy == 0)
    {
        metrics->pixelAdvance.x = metrics->advance.x;
        metrics->pixelAdvance.y = metrics->advance.y;
    }
    else
    {
        metrics->pixelAdvance.x = TsFixed_init(glyphmap->i_dx);
        metrics->pixelAdvance.y = TsFixed_init(-glyphmap->i_dy);
    }

    /* Get the exact bounding box for text layer */
    metrics->boundingBox.x1 = glyphmap->lo_x;
    metrics->boundingBox.x2 = glyphmap->lo_x + glyphmap->width;
    metrics->boundingBox.y1 = (-glyphmap->hi_y);
    metrics->boundingBox.y2 = (-glyphmap->hi_y) + glyphmap->height;

    FS_free_char(state, glyphmap);

    /* If there is an edge layer then adjust bounding box to account for the edge layer */
    if (TS_GET_FLAG(style->flags, STYLE_FLAG_DRAW_EDGE_LAYER))
    {
        TsRect box;

        setEdgeLayer(style);
        glyphmap = FS_get_glyphmap(state, (FS_ULONG)glyphID, style->glyphType);
        if (glyphmap == NULL)
        {
            /* TODO: release some iType memory and try again */
            TS_MEMSET(metrics, 0, sizeof(TsGlyphMetrics));
            TS_PRINTF_DEBUG(("WARNING: returning NULL from FS_get_glyphmap() (getGlyphMetrics failed)\n"));
            return(TS_ERR_GLYPHMAP_NOT_FOUND);
        }

        /* Get the exact bounding box */
        if (style->xEdgeOffset <= 0)
        {
            box.x1 = glyphmap->lo_x + style->xEdgeOffset;
            box.x2 = glyphmap->lo_x + glyphmap->width;
        }
        else
        {
            box.x1 = glyphmap->lo_x;
            box.x2 = glyphmap->lo_x + glyphmap->width + style->xEdgeOffset;
        }

        if (style->yEdgeOffset <= 0)
        {
            box.y1 = (-glyphmap->hi_y) + style->yEdgeOffset;
            box.y2 = (-glyphmap->hi_y) + glyphmap->height;
        }
        else
        {
            box.y1 = (-glyphmap->hi_y);
            box.y2 = (-glyphmap->hi_y) + glyphmap->height + style->yEdgeOffset;
        }

        FS_free_char(state, glyphmap);

        TsRect_union(&metrics->boundingBox, &metrics->boundingBox, &box);
    }

    return(TS_OK);
}


#ifdef TS_ITYPE_SUPPORTS_FS_GET_ADVANCE

static TsResult
getGlyphAdvance(void *data, TsInt32 glyphID, TsPoint *advance)
{
    FS_SHORT i_dx, i_dy;
    FS_FIXED dx, dy;
    FS_LONG err;
    TsResult result;
    ItFontStyleData *sd;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(advance)

    sd = (ItFontStyleData *) data;

    result = setFontStyle(sd);
    if (result != TS_OK) return(result);

    err = FS_get_advance(sd->fnt->state, glyphID, sd->glyphType, &i_dx, &i_dy, &dx, &dy);
    if (IS_ITYPE_ERROR(err))
    {
        advance->x = advance->y = 0;
        return(TS_ERR);
    }

    if (i_dx == 0 && i_dy == 0)
    {
        advance->x = dx;
        advance->y = dy;
    }
    else
    {
        advance->x = TsFixed_init(i_dx);
        advance->y = TsFixed_init(i_dy);
    }

    return(TS_OK);
}

#else  /* FS_get_advance not supported so get advance width from glyphmap */

static TsResult
getGlyphAdvance(void *data, TsInt32 glyphID, TsPoint *advance)
{
    FS_STATE *state;
    FS_GLYPHMAP *glyphmap;

    TsResult result;
    ItFontStyleData *style;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(advance)

    style = (ItFontStyleData *) data;
    state  = style->fnt->state;

    result = setFontStyle(style);
    if (result != TS_OK) return(result);

    /* Get the text layer */
    setTextLayer(style);
    glyphmap = FS_get_glyphmap(state, (FS_ULONG)glyphID, style->glyphType);
    if (glyphmap == NULL)
    {
        advance->x = advance->y = 0;
        return(TS_ERR);
    }

    if (glyphmap->i_dx == 0 && glyphmap->i_dy == 0)
    {
        advance->x = glyphmap->dx;
        advance->y = glyphmap->dy;
    }
    else
    {
        advance->x = TsFixed_init(glyphmap->i_dx);
        advance->y = TsFixed_init(glyphmap->i_dy);
    }

    FS_free_char(state, glyphmap);

    return(TS_OK);
}

#endif /* TS_ITYPE_SUPPORTS_FS_GET_ADVANCE */


static TsResult
getKerning(void *data, TsInt32 glyphID_1, TsInt32 glyphID_2, TsFixed *dx, TsFixed *dy)
{
    TsResult result;
    FS_LONG err;
    ItFontStyleData *sd;
    sd = (ItFontStyleData *) data;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dx)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dy)

    result = setFontStyle(sd);
    if (result != TS_OK) return(result);

    err = FS_get_kerning(sd->fnt->state, (FS_ULONG)glyphID_1, (FS_ULONG)glyphID_2, dx, dy);
    if (IS_ITYPE_ERROR(err))
    {
        *dx = 0;
        *dy = 0;
        return(TS_ERR);
    }
    else
    {
        return(TS_OK);
    }
}


#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
static void initStyleFuncs(TsFontStyleFuncs *pfsf)
{
    pfsf->deleteIt = deleteStyle;
    pfsf->mapChar = NULL;                   /* NULL means the base class just calls TsFont_mapChar() */
    pfsf->mapCharVariant = NULL;            /* NULL means the base class just calls TsFont_mapCharVariant() */
    pfsf->getGlyphPts = getGlyphPts;
    pfsf->getGlyph = getGlyph;
    pfsf->getBoolMetric = getBoolMetric;
    pfsf->getFixedMetric = getFixedMetric;
    pfsf->getInt32Metric = getInt32Metric;
    pfsf->getKerning = getKerning;
    pfsf->designUnits2pixels = designUnits2Pixels;
    pfsf->getBoundingBox = getBoundingBox;
    pfsf->getGlyphAdvance = getGlyphAdvance;
    pfsf->getGlyphMetrics = getGlyphMetrics;
    pfsf->getGlyphScale = getGlyphScale;
}
#else /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */
TS_CONST TsFontStyleFuncs itype_fontstyle_func =
{
    deleteStyle,
    NULL,   /* NULL means the base class just calls TsFont_mapChar() */
    NULL,   /* NULL means the base class just calls TsFont_mapCharVariant() */
    getGlyphPts,
    getGlyph,
    getBoolMetric,
    getFixedMetric,
    getInt32Metric,
    getKerning,
    designUnits2Pixels,
    getBoundingBox,
    getGlyphAdvance,
    getGlyphMetrics,
    getGlyphScale
};

#endif /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */

/*******************************************************************
 *******************************************************************
 *
 * Implement ItFont class (derived from TsFont)
 *
 *******************************************************************
 *******************************************************************/


static FS_LONG
setCmap(ItFontData *fd)
{
    FS_LONG err;

    if (fd->platform == TS_INVALID_CMAP_VALUE ||
        fd->encoding == TS_INVALID_CMAP_VALUE)
    {
        /* Try (platform, encoding) = (Microsoft, Unicode UCS-4) = (3, 10) */
        /* this encoding supports the supplementary planes (U+10000 and above), */
        /* not just the BMP (U+0000 to U+FFFF) */
        if (SUCCESS == (err = FS_set_cmap(fd->state, 3, 10)))
        {
            fd->platform = 3;
            fd->encoding = 10;
        }
#ifndef TS_ITYPE_SUPPORTS_CMAP_FALLBACK
        /* Then try (platform, encoding) = (Unicode, Unicode full repertoire ) = (0, 6) */
        else if (SUCCESS == (err = FS_set_cmap(fd->state, 0, 6)))
        {
            fd->platform = 0;
            fd->encoding = 6;
        }
        /* Then try (platform, encoding) = (Unicode, Unicode 2.0 and onwards semantics, Unicode full repertoire ) = (0, 4) */
        else if (SUCCESS == (err = FS_set_cmap(fd->state, 0, 4)))
        {
            fd->platform = 0;
            fd->encoding = 4;
        }
        /* Then try (platform, encoding) = (Microsoft, Unicode BMP (UCS-2)) = (3, 1) */
        else if (SUCCESS == (err = FS_set_cmap(fd->state, 3, 1)))
        {
            fd->platform = 3;
            fd->encoding = 1;
        }
        /* Then try (platform, encoding) = (Unicode, Unicode 2.0 and onwards semantics, Unicode BMP only ) = (0, 3) */
        else if (SUCCESS == (err = FS_set_cmap(fd->state, 0, 3)))
        {
            fd->platform = 0;
            fd->encoding = 3;
        }
        /* Then try (platform, encoding) = (Unicode, Unicode 1.1 semantics ) = (0, 1) */
        else if (SUCCESS == (err = FS_set_cmap(fd->state, 0, 1)))
        {
            fd->platform = 0;
            fd->encoding = 1;
        }
        /* Then try (platform, encoding) = (Unicode, Unicode 1.0 semantics ) = (0, 0) */
        else if (SUCCESS == (err = FS_set_cmap(fd->state, 0, 0)))
        {
            fd->platform = 0;
            fd->encoding = 0;
        }
#endif
    }
    else
    {
        err = FS_set_cmap(fd->state, fd->platform, fd->encoding);
    }

    if (IS_ITYPE_ERROR(err))
    {
        TS_ITYPE_ERROR_MSG("setCmap", "FS_set_cmap", (long)err);
    }

    return(err);
}


/* Implement TsFontFuncs functions */

static void
deleteFont(void *data)
{
    Fontdata *d;
    ItFontData *fd;
    FS_LONG err;
    TsMemMgr *memMgr;

    if (data == NULL) return;

    d = (Fontdata *) data;

    fd = (ItFontData *)(d->fontdata);

    err = TS_ITYPE_SET_FONT(fd->state, d->name);
    if (err == SUCCESS) /*lint !e774 (Boolean within 'if' always evaluates to False) */
    {
        err = TS_ITYPE_END_CLIENT(fd->state);
        if (err != SUCCESS)
        {
            TS_ITYPE_ERROR_MSG("deleteFont", "FS_end_client", (long)err);
        }

        if (d->name != NULL 
#ifndef TS_DISABLE_CFR
            && d->pCFE == NULL
#endif
            )
        {
            err = FS_delete_font((d->eng->pstate), d->name);

        /* Deleting the font should not fail, so report an message if it does.
         * iType 2.3 has a bug that causes it to return ERR_FNT_IN_USE
         * deleting the current font. We want to suppress the message in that case.
         */
#ifndef TS_ITYPE_REPORTS_ERROR_WHEN_DELETING_CURRENT_FONT
            if (err != SUCCESS)
            {
                TS_ITYPE_ERROR_MSG("deleteFont", "FS_delete_font", (long)err);
            }
#endif
        }

        d->eng->refCount--;

        /* even if delete_font fails, free the privData because it should not fail.
         */
        memMgr = d->eng->memMgr;
        TS_SET_MEMSTR(memMgr, "iType glue: deleteFont (font name)");
        TsMemMgr_free(memMgr, d->name);

        if(!d->isCFE)
        {
            TS_SET_MEMSTR(memMgr, "iType glue: deleteFont (font family name)");
            TsMemMgr_free(memMgr, d->familyName);
        }
#ifndef TS_DISABLE_CFR
        else
        {
            TS_SET_MEMSTR(memMgr, "iType glue: deleteFont (Unload CFE Components)");
            CFE_unload(d->pCFE);
        }

        if(d->cfe_itype_state != NULL)
        {
            err = TS_ITYPE_END_CLIENT(d->cfe_itype_state);
            if ((err != SUCCESS) && (err != ERR_BAD_REF_COUNT))
            {
                TS_ITYPE_ERROR_MSG("deleteFont", "FS_end_client", (long)err);
            }
        }
#endif
        TS_SET_MEMSTR(memMgr, "iType glue: deleteFont (font data)");
        TsMemMgr_free(memMgr, fd);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_free(memMgr, d);
    }
}

static TsSize
getFontName(void *data, TsSize arrayLen, TsChar *name)
{
    TsSize nameLen;

    Fontdata *d;

    if (data == NULL)
        return(0);

    d = (Fontdata *) data;

#ifndef TS_DISABLE_CFR
    if(d->isCFE)
    {
        TsChar *fontname;
        FS_LONG err;
        TsMemMgr *memMgr;

        memMgr = d->eng->memMgr;
        nameLen = MAX_FONT_NAME_LEN;
        fontname = TsMemMgr_calloc(memMgr, nameLen+1, sizeof(TsChar));
        if(fontname == NULL)
        {
            return 0;
        }

        err = CFE_get_name(d->pCFE, fontname, (FS_USHORT)nameLen);
        if(IS_CFE_ERROR(err))
        {
            TsMemMgr_free(memMgr, fontname);
            return 0;
        }

        nameLen = TS_STRLEN(fontname);

        if (name != NULL)
        {
            TsSize copyLen;

            if (arrayLen < 2)
            {
                TsMemMgr_free(memMgr, fontname);
                return(0);
            }

            copyLen = MIN(nameLen+1, (TsSize)arrayLen);
            TS_STRNCPY(name, fontname, copyLen);
            name[arrayLen-1] = '\0';   /* Make sure string is NULL terminated */
        }
        TsMemMgr_free(memMgr, fontname);
    }
    else
#endif
    {
        nameLen = TS_STRLEN(d->name);

        if (name != NULL)
        {
            TsSize copyLen;

            if (arrayLen < 2)
                return(0);

            copyLen = MIN(nameLen+1, (TsSize)arrayLen);
            TS_STRNCPY(name, d->name, copyLen);
            name[arrayLen-1] = '\0';   /* Make sure string is NULL terminated */
        }
    }

    return(nameLen);
}


static TsSize
getFontFamilyName(void *data, TsSize arrayLen, TsChar *name)
{
    TsSize nameLen;

    Fontdata *d;

    if (data == NULL)
        return(0);

    d = (Fontdata *) data;

    if(!d->isCFE)
    {
        nameLen = TS_STRLEN(d->familyName);

        if (name != NULL)
        {
            TsSize copyLen;

            if (arrayLen < 2)
                return(0);

            copyLen = MIN(nameLen+1, (TsSize)arrayLen);
            TS_STRNCPY(name, d->familyName, copyLen);
            name[arrayLen-1] = '\0';   /* Make sure string is NULL terminated */
        }

        return(nameLen);
    }
    else
    {
        return getFontName(d, arrayLen, name);
    }
}


static TsSize
getNumEmbeddedFonts(void *data)
{
    Fontdata *d;

    d = (Fontdata *) data;

    return(d->numFonts);
}

static void *
getTable(void *data, TsTag tag)
{
    TsUInt32 len;
    FS_BYTE *table;
    FS_LONG err;
    Fontdata *d;
    ItFontData *fd;

    d = (Fontdata *)data;

    TS_ASSERT_AND_RETURN_VALUE((d->isCFE == FALSE), NULL);

    fd = (ItFontData *) (d->fontdata);

    err = TS_ITYPE_SET_FONT(fd->state, d->name);
    if (IS_ITYPE_ERROR(err)) return(NULL); /*lint !e774*/

    table = FS_get_table(fd->state, tag, TBL_EXTRACT, &len);
    if ((table == NULL) && (d->eng->memMgr != NULL))
    {
        err = FS_error(fd->state);
        if (IS_ITYPE_MALLOC_ERROR(err))
        {
            TsMemMgrMessageData md;
            md.bytesNeeded = 0;
            md.freeMaximumPossible = TRUE;
            md.senderTag = TsTag_memMgrFntEng;
            md.senderID = 0;
            md.sender = data;

            while ((table == NULL) && (IS_ITYPE_MALLOC_ERROR(err)) &&
                   (TS_OK == TsMemMgr_reduce(d->eng->memMgr, &md)))
            {
                table = FS_get_table(fd->state, tag, TBL_EXTRACT, &len);
                err = FS_error(fd->state);
            }
        }
    }

    return (table);
}

static TsBool
isTable(TS_CONST Fontdata *d, TsTag tag)
{
    TsUInt32 len;
    FS_LONG err;
    FS_BYTE *table;
    FS_STATE *state;
    ItFontData *fd;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(d->fontdata, FALSE);

    fd = (ItFontData *)(d->fontdata);
    state = fd->state;

    err = TS_ITYPE_SET_FONT(state, d->name);
    if (IS_ITYPE_ERROR(err)) return(FALSE);  /*lint !e774*/

#ifdef TS_ITYPE_DO_NOT_USE_TBL_QUERY
    table = FS_get_table(state, tag, TBL_EXTRACT, &len);
    if (table == NULL)
    {
        return(FALSE);
    }
    else
    {
        FS_free_table(state, table);
        return(TRUE);
    }
#else
    table = FS_get_table(state, tag, TBL_QUERY, &len);
    if (table == NULL)
        return(FALSE);
    else
        return(TRUE);
#endif
}


static TsResult
releaseTable(void *data, void *table)
{
    FS_LONG err;
    Fontdata *d;
    ItFontData *fd;

    d = (Fontdata *) data;

    TS_ASSERT_AND_RETURN_VALUE((d->isCFE == FALSE), TS_ERR_FM_INVALID_FONTDATA);

    fd = (ItFontData *)(d->fontdata);

    if (table == NULL)
        return(TS_OK);

    err = TS_ITYPE_SET_FONT(fd->state, fd->name);
    if (IS_ITYPE_ERROR(err))  /*lint !e774*/
        return(TS_ERR_FM_RELEASE_TABLE_FAILED);

    err = FS_free_table(fd->state, table);
    if (IS_ITYPE_ERROR(err))
    {
        TS_ITYPE_ERROR_MSG("releaseTable", "FS_free_table", (long)err);
        return(TS_ERR_FM_RELEASE_TABLE_FAILED);
    }

    return(TS_OK);
}

#ifndef TS_DISABLE_CFR

static TsFont*
getCfeElement(void *data, TsInt32 pComponentIndex, TsChar *language);

static TsResult
mapCharsCFR(void *data, TsInt32 *charIDs, TsChar *language, TsUInt16 *glyphIDs, TsInt32 *pComponentIndex)
{
    Fontdata *d;
    CFC *pCfc;
    FS_LONG err;
    FS_USHORT x_componentIndex = 0;

    d = (Fontdata *)data;

    TS_ASSERT_AND_RETURN_VALUE(d->isCFE, TS_ERR_FM_INVALID_FONTDATA);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(pComponentIndex, TS_ERR_ARGUMENT_IS_NULL_PTR);

    err = CFE_get_unicode_data_array(d->pCFE, (FS_ULONG *)charIDs, language, glyphIDs, &pCfc, &x_componentIndex);

    *pComponentIndex = x_componentIndex;

    if(IS_CFE_ERROR(err))
        return TS_ERR_FM_INVALID_FONTDATA;

    return TS_OK;
}

static TsResult
mapCharCFR(void *data, TsInt32 charID, TsChar *language, TsInt32 *glyphID, TsInt32 *pComponentIndex)
{
    Fontdata *d;
    CFC *pCfc;
    FS_LONG err;
    FS_USHORT x_componentIndex = 0;
    FS_USHORT x_glyphID = 0;

    d = (Fontdata *)data;

    TS_ASSERT_AND_RETURN_VALUE(d->isCFE, TS_ERR_FM_INVALID_FONTDATA);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(glyphID, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(pComponentIndex, TS_ERR_ARGUMENT_IS_NULL_PTR);

    err = CFE_get_unicode_data(d->pCFE, (FS_ULONG)charID, language, &x_glyphID, &pCfc, &x_componentIndex);

    *pComponentIndex = x_componentIndex;
    *glyphID = x_glyphID;

    if(IS_CFE_ERROR(err))
        return TS_ERR_FM_INVALID_FONTDATA;

    return TS_OK;
}

static TsResult
mapCharVariantCFR(void *data, TsInt32 charID, TsInt32 varSelector, TsChar *language, TsInt32 *glyphID, TsInt32 *pComponentIndex)
{
#ifdef TS_ITYPE_SUPPORTS_MAP_CHAR_VARIANT
    Fontdata *d;
    CFC *pCfc;
    FS_ULONG err;
    FS_USHORT x_componentIndex = 0;
    FS_USHORT x_glyphID = 0;

    d = (Fontdata *)data;

    TS_ASSERT_AND_RETURN_VALUE(d->isCFE, TS_ERR_FM_INVALID_FONTDATA);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(glyphID, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(pComponentIndex, TS_ERR_ARGUMENT_IS_NULL_PTR);

    err = CFE_get_unicode_data_variant(d->pCFE, (FS_ULONG)charID, (FS_ULONG)varSelector, language, &x_glyphID, &pCfc, &x_componentIndex);

    *pComponentIndex = x_componentIndex;
    *glyphID = x_glyphID;

    if(IS_CFE_ERROR(err))
        return TS_ERR_FM_INVALID_FONTDATA;

    return (TS_OK);
#else
    TS_UNUSED_PARAMETER(data);
    TS_UNUSED_PARAMETER(charID);
    TS_UNUSED_PARAMETER(varSelector);
    TS_UNUSED_PARAMETER(language);
    TS_UNUSED_PARAMETER(pComponentIndex);

    *glyphID = TsGlyphID_MissingGlyph;
    return (TS_OK);
#endif /*TS_ITYPE_SUPPORTS_MAP_CHAR_VARIANT*/
}

#endif /*TS_DISABLE_CFR*/

static TsResult
mapCharVariant(void *data, TsInt32 charID, TsInt32 varSelector, TsInt32 *glyphID)
{
#ifdef TS_ITYPE_SUPPORTS_MAP_CHAR_VARIANT
    FS_LONG err;
    Fontdata *d;
    ItFontData *fd;

    d = (Fontdata *) data;

    TS_ASSERT_AND_RETURN_VALUE((d->isCFE == FALSE), TS_ERR_FM_INVALID_FONTDATA);

    fd = (ItFontData *)(d->fontdata);

    *glyphID = 0;

    if (charID < 0)
        return(TS_ERR_FM_INVALID_CHARID);

    err = TS_ITYPE_SET_FONT(fd->state, d->name);
    if (IS_ITYPE_ERROR(err))  /*lint !e774*/
        return(TS_ERR_FM_MAPCHAR_FAILED);

#ifndef TS_ITYPE_SUPPORTS_NEW_CLIENT
    if (setCmap(fd) != SUCCESS)
        return(TS_ERR_FM_MAPCHAR_FAILED);
#endif

    *glyphID = (TsInt32)FS_map_char_variant(fd->state, (FS_ULONG)charID, (FS_ULONG)varSelector);
    return(TS_OK);
#else
    TS_UNUSED_PARAMETER(data);
    TS_UNUSED_PARAMETER(charID);
    TS_UNUSED_PARAMETER(varSelector);

    *glyphID = TsGlyphID_MissingGlyph;
    return (TS_OK);
#endif
}


static TsFontStyle *
ItFontStyleData_cleanupAndReturnNULL(ItFontStyleData *style)
{
    if (style != NULL)
        deleteStyle(style);

    return(NULL);
}

/******************************************************************************
 * Calculates integer pixel offset in display coordinates.
 * Uses the tranformation matrix to compute fixed-point offset then
 * rounds each dimension to nearest pixel. Ensures that the offet is
 * at least one pixel in one of the dimensions or both if the pre-rounded
 * values are equal.
 * @param   m   scaling matrix
 * @param   x   x offset in fixed-point fraction of m square
 * @param   y   y offset in fixed-point fraction of m square
 * @param   xr  returned x offset in pixels
 * @param   yr  returned y offset in pixels
 */
static void calcEdgeOffsetInPixels(TS_CONST TsMatrix *m, TsFixed x, TsFixed y, TsInt16 *xr, TsInt16 *yr)
{
    TsInt32 xp, yp;
    TsInt16 xi, yi;

    /* Use negative y to go from +y down to normal caresian */
    TsMatrix_transform2(m, x, -y, &xp, &yp);

    xi = (TsInt16)TsFixed_round(xp);
    yi = (TsInt16)TsFixed_round(yp);

    if (xi == 0 && yi == 0)
    {
        if (ABS(xp) == ABS(yp))
        {
            xi = (TsInt16)TsFixed_ceil(xp);
            yi = (TsInt16)TsFixed_ceil(yp);
        }
        else if (ABS(xp) > ABS(yp))
        {
            xi = (TsInt16)TsFixed_ceil(xp);
        }
        else
        {
            yi = (TsInt16)TsFixed_ceil(yp);
        }
    }

    /* Again use negative y to get back to +y down */
    *xr = xi;
    *yr = -yi;
}


/******************************************************************************
 * Calculates scaled bounding box for font.
 * Uses the font bounding box from head table and the tranformation matrix
 * to compute scaled-rotated-skewed font-wide bounding box.
 * Expands the box a bit using floor/ceiling and then adds extra to
 * to account for hinting and edge effects.
 * @param   style   private itype-specific font style data
 *
 */
static void calcBoundingBox(ItFontStyleData *style)
{
    TsInt32 growth;

    TsFixed xa, ya, xb, yb, xc, yc, xd, yd;
    TsFixed xmin, ymin, xmax, ymax;

    getDesignUnits2Pixels(style, (TsInt16)style->fnt->boundingBox.x1, (TsInt16)(style->fnt->boundingBox.y1), &xa, &ya);
    getDesignUnits2Pixels(style, (TsInt16)style->fnt->boundingBox.x1, (TsInt16)(style->fnt->boundingBox.y2), &xb, &yb);
    getDesignUnits2Pixels(style, (TsInt16)style->fnt->boundingBox.x2, (TsInt16)(style->fnt->boundingBox.y2), &xc, &yc);
    getDesignUnits2Pixels(style, (TsInt16)style->fnt->boundingBox.x2, (TsInt16)(style->fnt->boundingBox.y1), &xd, &yd);

    xmin = MIN(xa, xb);
    xmin = MIN(xmin, xc);
    xmin = MIN(xmin, xd);

    xmax = MAX(xa, xb);
    xmax = MAX(xmax, xc);
    xmax = MAX(xmax, xd);

    ymin = MIN(-ya, -yb);
    ymin = MIN(ymin, -yc);
    ymin = MIN(ymin, -yd);

    ymax = MAX(-ya, -yb);
    ymax = MAX(ymax, -yc);
    ymax = MAX(ymax, -yd);

    xmin = TsFixed_floor(xmin);
    xmax = TsFixed_ceil(xmax);

    ymin =  (TsFixed_floor(ymin));
    ymax =  (TsFixed_ceil(ymax));

    TsRect_setCoords(&style->boundingBox, xmin, ymin, xmax, ymax);

    /* Compute adjustment for hinting - there is no way to know
     * how much to adjust for hinting so we add an estimated amount -
     * this value was refined after testing many fonts.
     */
    growth = 6;

    /* Approximate adjustment for edge effects */
    switch (style->edge)
    {
    case TS_EDGE_EMBOSSED:
    case TS_EDGE_ENGRAVED:
        growth += 1;
        break;
    case TS_EDGE_OUTLINED:
    case TS_EDGE_UNIFORM:
    case TS_EDGE_UNFILLED:
        growth += style->edgeWidth;

       /* Account for odd behavior in the metrics of some glyphs when:
         *      - glyph is very small
         *      - pseudo-bold is enabled,
         *      - outline is enabled and
         *      - renderStyle is bold
         */
        if (style->yppem <= TsFixed_init(9) &&
            style->bold_pct >= 0 &&
            TS_GET_FLAG(style->glyphType, TS_RENDER_BINARY))
        {
            growth += 8;
        }
        break;
    case TS_EDGE_DROP_SHADOW:
    case TS_EDGE_RAISED:
    case TS_EDGE_DEPRESSED:
        style->boundingBox.x1 += MIN(0, style->xEdgeOffset);
        style->boundingBox.y1 += MIN(0, style->yEdgeOffset);
        style->boundingBox.x2 += MAX(0, style->xEdgeOffset);
        style->boundingBox.y2 += MAX(0, style->yEdgeOffset);
        break;
    default:
        break;
    }

    /* If this is a stroke font then add an adjustment for stroke width  */
    if (TS_GET_FLAG(style->fnt->flags, FONT_FLAG_IS_STROKE_FONT))
    {
        TsFixed strokeAdjust;
        strokeAdjust = TsFixed_mul(MAX(style->xppem, style->yppem), style->stroke_pct);
        growth += TsFixed_ceil(strokeAdjust);
    }

    /* Adjust for hinting and for stroke width */
    style->boundingBox.x1 -= growth;
    style->boundingBox.y1 -= growth;
    style->boundingBox.x2 += growth;
    style->boundingBox.y2 += growth;

    /* Account for pseudo-bold by adding an extra +-12.5% in horizontal direction */
    if (style->bold_pct != 0)
    {
        style->boundingBox.x1 += TS_INT32_DIV8(style->boundingBox.x1);
        style->boundingBox.x2 += TS_INT32_DIV8(style->boundingBox.x2);
    }
}


static TsFontStyle *
initStyle(void *data, TS_CONST TsFontParam *fa, TsFont *font)
{
    ItFontStyleData *style;
    TsFixed skew;
    TsFixed xppem, yppem, orig_yppem;
    TsMatrix *m;
    TsBool useInteger_ppem;
    Fontdata *d;
    TsResult result;
    TsMemMgr *memMgr;
    ItFontData *fd;

    TS_CONST TsFontStyleFuncs *funcs;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsFontStyleFuncs funcTable;    /* function pointer table */
    initStyleFuncs(&funcTable);
    funcs = &funcTable;
#else
    funcs = &itype_fontstyle_func;
#endif

    d = (Fontdata *) data;

    memMgr = d->eng->memMgr;

    fd = (ItFontData *)(d->fontdata);

    TS_SET_MEMSTR(memMgr, "iType glue: initStyle");
    style = TsMemMgr_malloc(memMgr, sizeof(ItFontStyleData));
    TS_CLEAR_MEMSTR(memMgr);

    TS_RETURN_NULL_IF_NULL(style);

    TS_MEMSET(style, 0, sizeof(ItFontStyleData));

    /* set font so that the mem mgr can be accessed */
    style->fnt = fd;
    style->fontdata = d;

    TS_ITYPE_SET_FONT_CLEANUP_AND_RETURN_NULL_IF_ERROR(state, fd->name);

    /* Define some short local variables */
    m  = &style->m;


    /******** Initialize actual attributes/metrics ************/
    style->dupem = TsFixed_init(fd->unitsPerEm);
    style->emphasis = fa->emphasis;
    style->flags = 0;

    /* Set initial height [ppem] */
    yppem = fa->size;

    /* Calculate ascender, descender, leading using the initial height */
    style->ascender = TsFixed_mulDiv(TsFixed_init(fd->ascender), fa->size, style->dupem);
    style->descender = TsFixed_mulDiv(TsFixed_init(fd->descender), fa->size, style->dupem);
    style->leading = TsFixed_mulDiv(TsFixed_init(fd->leading), fa->size, style->dupem);

    /* Calculate typographic ascender, descender, linegap using the initial height */
    style->typoAscender = TsFixed_mulDiv(TsFixed_init(fd->typoAscender), fa->size, style->dupem);
    style->typoDescender = TsFixed_mulDiv(TsFixed_init(fd->typoDescender), fa->size, style->dupem);
    style->typoLineGap = TsFixed_mulDiv(TsFixed_init(fd->typoLineGap), fa->size, style->dupem);


    /* Set render flags */
    style->renderFlags = fa->renderFlags;

    /* Set initial width [ppem] */
    if (fa->width > 0)
        xppem = fa->width;
    else
        xppem = yppem;

    /* Adjust width and height for superscript or subscript */
    switch (fa->baseline)
    {
    case TS_BASELINE_SUPERSCRIPT:

        /* If normal sizes are both integer ppem and equal then round to nearest
           integer ppem when calculating the superscript sizes.
         */
        if (TsFixed_isInt(xppem) &&  xppem==yppem)
            useInteger_ppem = TRUE;
        else
            useInteger_ppem = FALSE;

        orig_yppem = yppem; /* Used below for scaling the cursor values */

        xppem = TsFixed_mulDiv(xppem, TsFixed_init(fd->ySuperscriptXSize), style->dupem);
        yppem = TsFixed_mulDiv(yppem, TsFixed_init(fd->ySuperscriptYSize), style->dupem);

        if (useInteger_ppem)
        {
            xppem = yppem = TsFixed_init(TsFixed_round(yppem));
        }

        style->cursorAscender = TsFixed_mulDiv(style->ascender, yppem, orig_yppem);
        style->cursorDescender = TsFixed_mulDiv(style->descender, yppem, orig_yppem);

        style->flags |= STYLE_FLAG_IS_SUPERSCRIPT;

        break;
    case TS_BASELINE_SUBSCRIPT:
        /* If normal sizes are both integer ppem and equal then round to nearest
           integer ppem when calculating the subscript sizes.
         */
        if (TsFixed_isInt(xppem) && (xppem==yppem))
            useInteger_ppem = TRUE;
        else
            useInteger_ppem = FALSE;

        orig_yppem = yppem; /* Used below for scaling the cursor values */

        xppem = TsFixed_mulDiv(xppem, TsFixed_init(fd->ySubscriptXSize), style->dupem);
        yppem = TsFixed_mulDiv(yppem, TsFixed_init(fd->ySubscriptYSize), style->dupem);

        if (useInteger_ppem)
        {
            xppem = yppem = TsFixed_init(TsFixed_round(yppem));
        }
        
        style->cursorAscender = TsFixed_mulDiv(style->ascender, yppem, orig_yppem);
        style->cursorDescender = TsFixed_mulDiv(style->descender, yppem, orig_yppem);

        style->flags |= STYLE_FLAG_IS_SUBSCRIPT;
        break;
    default:
        style->cursorAscender = style->ascender;
        style->cursorDescender = style->descender;
        break;
    }

    /* Set skew angle for pseudo-italics */
    if ((fd->fsSelection & 0x01) != 0) /* Bit 0 indicates italic: if font is already italic then don't skew */
    {
        skew = 0;
        style->italicAngle = fd->italicAngle;
        TS_SET_FLAG(style->emphasis, TS_EMPHASIS_ITALIC);
    }
    else if (fa->skew != 0) /* if skew attrib is non-zero then use that value */
    {
        skew = fa->skew;
        style->italicAngle = skew;
        TS_SET_FLAG(style->emphasis, TS_EMPHASIS_ITALIC);
    }
    else if(TS_GET_FLAG(fa->emphasis, TS_EMPHASIS_ITALIC)) /* if emphasis includes italic then skew 15 degrees*/
    {
        skew = TsFixed_init(15);    /* 15 degrees for pseudo italic */
        style->italicAngle = skew;
    }
    else
    {
        skew = 0;
        style->italicAngle = skew;
    }


    /* Set bold_pct for pseudo-bold */
    if (TS_GET_FLAG(fd->fsSelection, 0x20)) /* Bit 5 indicates boldness: if font is already bold then do not psuedo bold */
    {
        style->bold_pct = 0;
        TS_SET_FLAG(style->emphasis, TS_EMPHASIS_BOLD);
    }
    else if (fa->bold_pct != 0) /* if boldness attrib is non-zero then use that value */
    {
        style->bold_pct = (FS_FIXED)fa->bold_pct;
        TS_SET_FLAG(style->emphasis, TS_EMPHASIS_BOLD);
    }
    else if(TS_GET_FLAG(fa->emphasis, TS_EMPHASIS_BOLD)) /* if emphasis includes bold then apply psuedo-bold */
    {
        if (TsFixed_round(xppem) > 8)
            style->bold_pct = 4000;  /* ~6% of em box (.06 * 65536) */
        else
            style->bold_pct = 6000;  /* Use ~9% for very small glyphs to make a difference */
    }
    else
    {
        style->bold_pct = 0;
    }

    /* Set up stroke width */
    if (fa->stroke_pct == 0) /* if 0 then use default stroke percent */
        style->stroke_pct = IT_DEFAULT_STROKE_PCT;
    else
        style->stroke_pct = (FS_FIXED)fa->stroke_pct;


    /********************************************************
        Restrict glyph dimensions to minimum of
        one ppem and -89 < skew angle  < 89 degrees.

        These checks ensure that glyphs have some form and
        don't just disappear on the screen or skew too much.

        Also, earlier revisions of iType crashed
        if the scale matrix was all zero.
    */
    xppem = MAX(xppem, TS_FIXED_ONE);
    yppem = MAX(yppem, TS_FIXED_ONE);
    skew = MAX(skew,TsFixed_init(-89));
    skew = MIN(skew, TsFixed_init(89));

    TsMatrix_init(m, xppem, yppem, fa->orientation, skew);
    style->xppem = xppem;
    style->yppem = yppem;
    style->orientation = fa->orientation;

    /* Calculate baseline offset that results from superscript/subscript */
    {
        TsFixed xOffset;
        TsFixed yOffset;

        switch (fa->baseline)
        {
        case TS_BASELINE_SUPERSCRIPT:
            xOffset = 0;
            yOffset = TsFixed_mulDiv(fa->size, TsFixed_init(-fd->ySuperscriptYOffset),style->dupem);
            break;
        case TS_BASELINE_SUBSCRIPT:
            xOffset = 0;
            yOffset = TsFixed_mulDiv(fa->size, TsFixed_init(fd->ySubscriptYOffset), style->dupem);
            break;
        default:
            xOffset = 0;
            yOffset = 0;
            break;
        }

        if (style->orientation != 0)
        {
            TsFixed c, s, t;

            c = TsAngle_cos(style->orientation);
            s = TsAngle_sin(style->orientation);

            t = yOffset;

            xOffset = TsFixed_mul(t, s);
            yOffset = TsFixed_mul(t, c);
        }

        style->xBaselineOffset = xOffset;
        style->yBaselineOffset = yOffset;
    }

    style->edge = fa->edge;
    style->glyphType = resolveRenderStyle(fa->render);
    if (style->edge != TS_EDGE_NORMAL && style->edge != TS_EDGE_OUTLINED)
        style->flags |= STYLE_FLAG_DRAW_EDGE_LAYER;

    /* Set the edge thickness to a value between 1 and 10 */
    {
        TsInt32 edgeWidth;

        /* treat 0 as default which is 1 pixel */
        edgeWidth = TsFixed_round(fa->edgeThickness);
        edgeWidth = MIN(MAX(1,edgeWidth), 10);
        style->edgeWidth = (FS_USHORT)edgeWidth;
    }

    /* Set the outline width */
    style->outlineOpacity = fa->outlineOpacity;

    /*  Embossed and engraved effects require the text layer to be drawn before the edge layer */
    if (style->edge == TS_EDGE_EMBOSSED || style->edge == TS_EDGE_ENGRAVED)
    {
        style->flags |= STYLE_FLAG_DRAW_EDGE_LAYER_AFTER_TEXT;
    }

    /*
       If user specified a non-zero shadow length (vector) then use it,
       otherwise calculate the length based on edge type. The shadow
       value must be defined correctly here, even if there is the edge
       effect does not call for a shadow since the bounding box
       calculuation uses this value without further checking the edge type.
    */
    {
        if (fa->shadowLength_x != 0 ||  fa->shadowLength_y != 0)
        {
            switch (fa->edge)
            {
            case TS_EDGE_DROP_SHADOW:
            case TS_EDGE_RAISED:
            case TS_EDGE_DEPRESSED:
                style->xEdgeOffset = (TsInt16)TsFixed_round(fa->shadowLength_x);
                style->yEdgeOffset = (TsInt16)TsFixed_round(fa->shadowLength_y);
                break;
            default:
                style->xEdgeOffset = 0;
                style->yEdgeOffset = 0;
                break;
            }
        }
        else
        {
            switch (fa->edge)
            {
            case TS_EDGE_DROP_SHADOW:
                calcEdgeOffsetInPixels(m, 3000, 3000, &style->xEdgeOffset, &style->yEdgeOffset);
                break;
            case TS_EDGE_RAISED:
                calcEdgeOffsetInPixels(m, -4000, -4000, &style->xEdgeOffset, &style->yEdgeOffset);
                break;
            case TS_EDGE_DEPRESSED:
                calcEdgeOffsetInPixels(m, 4000, 4000, &style->xEdgeOffset, &style->yEdgeOffset);
                break;
            default:
                style->xEdgeOffset = 0;
                style->yEdgeOffset = 0;
                break;
            }
        }
    }
#ifdef TS_RUNTIME_EDGE_RENDER
    style->useDefaultCSM = fa->useDefaultCSM;
    style->insideCutoff = fa->insideCutoff;
    style->outsideCutoff = fa->outsideCutoff;
    style->gamma = fa->gamma;
    style->sharpnessOffset = fa->sharpnessOffset;
    style->sharpnessSlope = fa->sharpnessSlope;
    style->thicknessOffset = fa->thicknessOffset;
    style->thicknessSlope = fa->thicknessSlope;
#endif

    /* This defines the bounding box for this font style */
    calcBoundingBox(style);

    result = setFontStyle(style);
    if (result != TS_OK)
    {
        return(ItFontStyleData_cleanupAndReturnNULL(style));
    }

    return(TsFontStyle_newex(memMgr, font, fa, funcs, style));
}

static TsBool
getBoolDesignMetric(void *data, TsFontDesignMetric metric)
{
    TsBool retVal;
    Fontdata *d;
    ItFontData *fd;

    d = (Fontdata *) data;
    fd = (ItFontData *)(d->fontdata);

    switch(metric)
    {
    case TS_FONT_DESIGN_IS_BOLD:
        retVal = TS_GET_FLAG(fd->fsSelection, 0x20); /* Bit 5 indicates boldness */ /* NOTE: iType uses HEAD table, this is from OS2 */
        break;
    case TS_FONT_DESIGN_IS_ITALIC:
        retVal = TS_GET_FLAG(fd->fsSelection, 0x01); /* Bit 0 indicates italic */ /* NOTE: iType uses HEAD table, this is from OS2 */
        break;
    case TS_FONT_DESIGN_IS_MONOSPACE:
        retVal = TS_GET_FLAG(fd->flags, FONT_FLAG_IS_FIXED_PITCH); /* NOTE: iType uses OS2 table, this is from HHEA */
        break;
    default:
        retVal = FALSE;
    }

    return retVal;
}



#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
static void initFontFuncs(TsFontFuncs *pff)
{
    pff->deleteIt = deleteFont;
    pff->getName = getFontName;
    pff->getFamilyName = getFontFamilyName;
    pff->getNumEmbeddedFonts = getNumEmbeddedFonts;
    pff->getTable = getTable;
    pff->releaseTable = releaseTable;
    pff->mapChar = mapChar;
    pff->mapCharVariant = mapCharVariant;
    pff->createFontStyle = initStyle;
    pff->getBoolMetric = getBoolDesignMetric;
#ifndef TS_DISABLE_CFR
    pff->mapCharsCFR = mapCharsCFR;
    pff->mapCharCFR = mapCharCFR;
    pff->mapCharVariantCFR = mapCharVariantCFR;
    pff->getCfeElement = getCfeElement;
#else /* TS_DISABLE_CFR */
    pff->mapCharsCFR = NULL;
    pff->mapCharCFR = NULL;
    pff->mapCharVariantCFR = NULL;
    pff->getCfeElement = NULL;
#endif /* TS_DISABLE_CFR */
}
#else /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */
TS_CONST TsFontFuncs itype_font_func =
{
    deleteFont,
    getFontName,
    getFontFamilyName,
    getNumEmbeddedFonts,
    getTable,
    releaseTable,
    mapChar,
    mapCharVariant,
    initStyle,
    getBoolDesignMetric,

#ifndef TS_DISABLE_CFR
    mapCharsCFR,
    mapCharCFR,
    mapCharVariantCFR,
    getCfeElement
#else /* TS_DISABLE_CFR */
    NULL,
    NULL,
    NULL,
    NULL
#endif /* TS_DISABLE_CFR */
};

#endif /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */


/*******************************************************************
 *******************************************************************
 *
 * Implement iTypeFontEngine class (derived from TsFontEngine)
 *
 *******************************************************************
 *******************************************************************/

/* iType validates font format when font is loaded. But older
 * versions of iType did not anticipate future versions of CCC,
 * so we handle that here for known cases.
 */
static TsResult
validateGlyphDataFormat(ItFontData *fd)
{
#ifndef TS_ITYPE_SUPPORTS_CCC8
    /***********************************************************************************
     * san_950.ccc8 appears to work with iType 2.3/2.4 so a test had been built using it.
     * But these iType revisions do not officially support CCC8.
     * TODO: Remove the comment on following line once internal test for  2.3/2.4 is
     * changed to use CCC7 font.
     */
                                            /* CCC8 compressed: */
    if (/* fd->glyphDataFormat == 0x202 */  /* Regular stroke font */
        fd->glyphDataFormat == 0x402  ||    /* TrueType outline */
        fd->glyphDataFormat == 0x602)       /* Offlined (SmartHinted) stroke */
    {
        return(TS_ERR_FM_UNSUPPORTED_GLYPHDATAFORMAT);
    }
#endif

    TS_UNUSED_PARAMETER(fd);  /* lint */

    return(TS_OK);
}

static TsResult
get_head_metrics(Fontdata *d)
{
    void *table;
    TsOthead head;
    ItFontData *fd;

    TS_ASSERT_AND_RETURN_VALUE((d->isCFE == FALSE), TS_ERR_FM_INVALID_FONTDATA);

    table = getTable(d, TsTag_head);

    fd = (ItFontData *)(d->fontdata);
    if (table == NULL)
    {
        return(TS_ERR_FM_GET_TABLE_FAILED);
    }

    TsOthead_init(&head, table, table);

    fd->glyphDataFormat = head.glyphDataFormat;
    fd->boundingBox.x1 = head.xMin;
    fd->boundingBox.y1 = head.yMin;
    fd->boundingBox.x2 = head.xMax;
    fd->boundingBox.y2 = head.yMax;

    return(releaseTable(d, table));
}


static TsResult
get_hhea_metrics(Fontdata *d)
{
    void *table;
    ItFontData *fd;

    TS_ASSERT_AND_RETURN_VALUE((d->isCFE == FALSE), TS_ERR_FM_INVALID_FONTDATA);

    table = getTable(d, TsTag_hhea);
    fd = (ItFontData *)(d->fontdata);

    if (table != NULL)
    {
        TsOtHhea hhea;
        TsOtHhea_init(&hhea, table, table);

        /* To calculate ascender, descender, and leading we use the
           recommended formula for Windows/Mac compatibility found at
           http://www.microsoft.com/typography/otspec/recom.htm
           in the section "Baseline to Baseline Distances"

           If OS/2 exists and usWinAscend and usWinDescend are not both zero then:

           fm->ascender   = usWinAscend
           fm->descender  = usWinDescend
           fm->leading = "external leading" =
                MAX(0, LineGap - ((usWinAscent + usWinDescent) -
                                  (hhea->ascender - hhea->descender)))

            If usWinAscend and usWinDescend are both 0 then we fall back to using
            the hhea metrics.
        */

        if (fd->ascender == 0 && fd->descender == 0)
        {
            fd->ascender = hhea.ascender;
            fd->descender = -hhea.descender;
            fd->leading = hhea.lineGap;
        }
        else
        {
            fd->leading = MAX(0, hhea.lineGap -
                      ((fd->ascender + fd->descender) -
                       (hhea.ascender - hhea.descender)));
        }

        if (fd->typoAscender == 0 && fd->typoDescender == 0)
        {
            fd->typoAscender = fd->ascender;
            fd->typoDescender = fd->descender;
        }
        if (fd->typoLineGap == 0)
        {
            fd->typoLineGap = fd->leading;
        }

        return(releaseTable(d, table));
    }
    else
    {
        return(TS_ERR_FM_GET_TABLE_FAILED);
    }
}

static TsResult
get_OS2_metrics(Fontdata *d)
{
    void *table;
    ItFontData *fd;

    TS_ASSERT_AND_RETURN_VALUE((d->isCFE == FALSE), TS_ERR_FM_INVALID_FONTDATA);

    table = getTable(d, TsTag_OS_2);
    fd = (ItFontData *)(d->fontdata);

    if (table != NULL)
    {
        TsOtOS_2 OS2;
        TsOtOS_2_init(&OS2, table, table);

        /***************************************************************
           usWinAscent and usWinDescent are supposed to be unsigned.
           Some fonts have an error in descender in which this value is
           stored as a negative number within an unsigned field.
           To correct this we cast the number to signed integer
           then take absolute value.
         */
        fd->ascender =  ABS((TsInt16)OS2.usWinAscent);
        fd->descender = ABS((TsInt16)OS2.usWinDescent);

        fd->ySubscriptXSize = OS2.ySubscriptXSize;
        fd->ySubscriptYSize = OS2.ySubscriptYSize;
        fd->ySubscriptXOffset = OS2.ySubscriptXOffset;
        fd->ySubscriptYOffset = OS2.ySubscriptYOffset;
        fd->ySuperscriptXSize = OS2.ySuperscriptXSize;
        fd->ySuperscriptYSize = OS2.ySuperscriptYSize;
        fd->ySuperscriptXOffset = OS2.ySuperscriptXOffset;
        fd->ySuperscriptYOffset = OS2.ySuperscriptYOffset;
        fd->yStrikeoutPosition = OS2.yStrikeoutPosition;
        fd->yStrikeoutSize = OS2.yStrikeoutSize;
        fd->fsSelection = OS2.fsSelection;
        fd->typoAscender = OS2.sTypoAscender;
        fd->typoDescender = OS2.sTypoDescender;
        fd->typoLineGap = OS2.sTypoLineGap;

        return(releaseTable(d, table));
    }
    else
    {
        TsFixed fixedTemp;
        TsInt16 temp;

        /* These will be set later from hhea metric */
        fd->ascender = 0;
        fd->descender = 0;

        /* Set temp value to .7 of em size for use below */
        fixedTemp = TsFixed_mul(TsFixed_init(fd->unitsPerEm), 45875);
        temp = (TsInt16) TsFixed_round(fixedTemp);
        fd->ySubscriptXSize = temp;
        fd->ySubscriptYSize = temp;
        fd->ySubscriptXOffset = 0;
        fd->ySubscriptYOffset = fd->unitsPerEm / 7;
        fd->ySuperscriptXSize = temp;
        fd->ySuperscriptYSize = temp;
        fd->ySuperscriptXOffset = 0;
        fd->ySuperscriptYOffset = fd->unitsPerEm / 2;
        fd->yStrikeoutPosition = fd->unitsPerEm / 4; /* Note: this (and yStrikeoutSize) are educated guesses, since we can't get the value from the OS2 table */
        fd->yStrikeoutSize = fd->unitsPerEm / 40;

        fd->typoAscender = 0;
        fd->typoDescender = 0;
        fd->typoLineGap = 0;

        fd->fsSelection = 0;
        return(TS_OK);
    }
}


static TsResult
get_post_metrics(Fontdata *d)
{
    void *table;
    ItFontData *fd;

    TS_ASSERT_AND_RETURN_VALUE((d->isCFE == FALSE), TS_ERR_FM_INVALID_FONTDATA);

    table = getTable(d, TsTag_post);
    fd = (ItFontData *)(d->fontdata);

    if (table != NULL)
    {
        TsOt_post post;
        TsOt_post_init(&post, table, table);
        fd->underlinePosition = post.underlinePosition;
        fd->underlineThickness = post.underlineThickness;
        /* Italic angle in post table is counterclockwise from vertical. We measure it clockwise from vertical */
        fd->italicAngle = -post.italicAngle;
        if (post.isFixedPitch != 0)
            TS_SET_FLAG(fd->flags, FONT_FLAG_IS_FIXED_PITCH);
        else
            TS_CLEAR_FLAG(fd->flags, FONT_FLAG_IS_FIXED_PITCH);

        return(releaseTable(d, table));
    }
    else
    {
        fd->underlinePosition = -fd->unitsPerEm / 8;
        fd->underlineThickness = fd->unitsPerEm / 40;
        fd->italicAngle = 0;
        TS_CLEAR_FLAG(fd->flags, FONT_FLAG_IS_FIXED_PITCH);
        return(TS_OK);
    }
}

#ifndef TS_DISABLE_CFR
static TsResult
get_CFE_metrics(ItFontData *cfd, CFEFontMetrics *cfm)
{
    TsFixed fixedTemp;
    TsInt16 temp;

    cfd->unitsPerEm = (TsInt16)cfm->unitsPerEm;

    fixedTemp = TsFixed_mul(TsFixed_init(cfd->unitsPerEm), 45875);
    temp = (TsInt16) TsFixed_round(fixedTemp);
    cfd->ySubscriptXSize = temp;
    cfd->ySubscriptYSize = temp;
    cfd->ySubscriptXOffset = 0;
    cfd->ySubscriptYOffset = cfd->unitsPerEm / 7;
    cfd->ySuperscriptXSize = temp;
    cfd->ySuperscriptYSize = temp;
    cfd->ySuperscriptXOffset = 0;
    cfd->ySuperscriptYOffset = cfd->unitsPerEm / 2;
    cfd->yStrikeoutPosition = cfd->unitsPerEm / 4; /* Note: these are educated guesses */

    cfd->typoAscender = 0;
    cfd->typoDescender = 0;
    cfd->typoLineGap = 0;

    cfd->fsSelection = 0;

    if((cfm->macStyle & 0x01) != 0)
        cfd->fsSelection |= 0x20;     /* indicates CFR is bold */

    if((cfm->macStyle & 0x02) != 0)
        cfd->fsSelection |= 0x01;    /* indicates CFR is italics */


    cfd->ascender = (TsInt16)cfm->ascender;

    cfd->descender = ABS((TsInt16)cfm->descender);

    if (cfd->ascender == 0 && cfd->descender == 0)
    {
        cfd->leading = (TsInt16)cfm->lineGap;
    }
    else
    {
        cfd->leading = MAX(0, (TsInt16)cfm->lineGap -
                      ((cfd->ascender + cfd->descender) -
                       ((TsInt16)cfm->ascender - (TsInt16)cfm->descender)));
    }

    if (cfd->typoAscender == 0 && cfd->typoDescender == 0)
    {
        cfd->typoAscender = cfd->ascender;
        cfd->typoDescender = cfd->descender;
    }
    if (cfd->typoLineGap == 0)
    {
        cfd->typoLineGap = cfd->leading;
    }

    cfd->boundingBox.x1 = cfm->xMin;
    cfd->boundingBox.x2 = cfm->xMax;
    cfd->boundingBox.y1 = cfm->yMin;
    cfd->boundingBox.y2 = cfm->yMax;

    cfd->underlinePosition = (TsInt16)cfm->underlinePosition;
    cfd->underlineThickness = (TsInt16)cfm->underlineThickness;
    cfd->italicAngle = DOUBLE_TO_FIXED(-cfm->italicAngle);

    if(cfm->isFixedPitch != 0)
        TS_SET_FLAG(cfd->flags, FONT_FLAG_IS_FIXED_PITCH);
    else
        TS_CLEAR_FLAG(cfd->flags, FONT_FLAG_IS_FIXED_PITCH);

    if(cfd->underlinePosition == 0)
        cfd->underlinePosition = -cfd->unitsPerEm / 8;

    if(cfd->underlineThickness == 0)
        cfd->underlineThickness = cfd->unitsPerEm / 40;

    cfd->yStrikeoutSize = cfd->underlineThickness;

    return(TS_OK);
}
#endif /*TS_DISABLE_CFR*/

/* Implement TsFontEngineFuncs functions */

#if 0
static TsFont *
ItFontData_cleanupAndReturnNULL(ItFontData *fd)
{
    if (fd != NULL)
        deleteFont(fd);

    return(NULL);
}
#endif

/* macros to handle errors */
#define FontData_cleanupAndReturnNULL(d) deleteFont(d); return(NULL)
#define CLEANUP_AND_RETURN_NULL_IF_IS_TS_ERROR(res,d) if TS_IS_ERROR(res) { deleteFont(d); return(NULL); }
#define CLEANUP_AND_RETURN_NULL_IF_IS_ITYPE_ERROR(err,d) if (IS_ITYPE_ERROR(err)) { deleteFont(d); return(NULL); }

#ifndef TS_DISABLE_CFR
#define CLEANUP_AND_RETURN_NULL_IF_IS_CFE_ERROR(err,d) if (IS_CFE_ERROR(err)) { deleteFont(d); return(NULL); }
#define TS_MAX_FONT_PATH_LEN           512

static void*
getCfeElementFontData(Fontdata *data, TsInt32 pComponentIndex, TsChar *language)
{
    CFC            *pCfc;
    FS_LONG        err;
    ItFontData     *fd;
    TsMemMgr       *memMgr;
    TsSize          nameLen;
    CFEFontMetrics  *cfm;
    TsResult        result;

    FS_STATE *state;    /* used for FS_STATE owned by font engine */

    err = CFE_get_CFC_from_component_index(data->pCFE, (FS_USHORT) pComponentIndex, &pCfc);

    if(IS_CFE_ERROR(err))
        return NULL;

    err  = CFE_set_font_CFC(data->pCFE, pCfc);
    if(IS_CFE_ERROR(err))
        return NULL;

    memMgr = data->eng->memMgr;

    TS_SET_MEMSTR(memMgr, "iType glue: iType_Fontdata");

    fd = TsMemMgr_calloc(memMgr, 1, sizeof(ItFontData));
    if(fd == NULL)
    {
        TsMemMgr_free(memMgr, data);
        return NULL;
    }

    fd->platform = TS_INVALID_CMAP_VALUE;
    fd->encoding = TS_INVALID_CMAP_VALUE;

    data->fontdata = fd;

    state = data->cfe_itype_state;

    fd->state = TS_ITYPE_NEW_CLIENT(state, 0);
    if (fd->state == NULL){FontData_cleanupAndReturnNULL(data); }

    nameLen = TS_STRLEN(pCfc->szFsName) + 1;
    data->name = TsMemMgr_malloc(memMgr, nameLen);
    if (data->name != NULL)
    {
        TS_MEMCPY(data->name, pCfc->szFsName, nameLen);
    }
    else
    {
        FontData_cleanupAndReturnNULL(data);
    }

    TS_CLEAR_MEMSTR(memMgr);

    fd->componentIndex = (FS_USHORT) pComponentIndex;

    /* Now set the font */
    err = FS_set_font(fd->state, data->name);
    CLEANUP_AND_RETURN_NULL_IF_IS_ITYPE_ERROR(err, data);

    /* Set the cmap  */
    err = setCmap(fd);
    CLEANUP_AND_RETURN_NULL_IF_IS_ITYPE_ERROR(err, data);

    /* Get metrics from CFE library */
    cfm = TsMemMgr_malloc(memMgr, sizeof(CFEFontMetrics));
    if(cfm == NULL)
    {
        FontData_cleanupAndReturnNULL(data);
    }

    err = CFE_get_metrics(data->pCFE, language, cfm);
    if(IS_CFE_ERROR(err))
    {
        TsMemMgr_free(memMgr, cfm);
        FontData_cleanupAndReturnNULL(data);
    }

    result = get_CFE_metrics(fd, cfm);
    if(result != TS_OK)
    {
        TsMemMgr_free(memMgr, cfm);
        FontData_cleanupAndReturnNULL(data);
    }

    TsMemMgr_free(memMgr, cfm);

    /* Determine whether this font has an icon table */
    {
        if (isTable(data, TsMakeTag('I', 'c', 'o', 'n')))
            fd->flags |= FONT_FLAG_HAS_ICON_TABLE;
    }

    /* Determine whether this font has a kerning table */
    {
        if (isTable(data, TsMakeTag('k', 'e', 'r', 'n')))
            fd->flags |= FONT_FLAG_HAS_KERN_TABLE;
    }

    /* Set the flag that indicates get_glyph functions will  turn off cmap */
    err = FS_set_flags(fd->state, FLAGS_CMAP_OFF);
    CLEANUP_AND_RETURN_NULL_IF_IS_ITYPE_ERROR(err, data);

    return fd;
}

static TsFont*
getCfeElement(void *data, TsInt32 pComponentIndex, TsChar *language)
{
    Fontdata       *cfed, *cfcd;   /* Font data for CFE and CFC respectively*/
    TsFont         *font;
    TsMemMgr       *memMgr;

    TS_CONST TsFontFuncs *funcs;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsFontFuncs funcTable;    /* function pointer table */
    initFontFuncs(&funcTable);
    funcs = &funcTable;
#else
    funcs = &itype_font_func;
#endif

    cfed = (Fontdata *)data;

    memMgr = cfed->eng->memMgr;

    cfcd = TsMemMgr_calloc(memMgr, 1, sizeof(Fontdata));
    TS_RETURN_NULL_IF_NULL(cfcd);

    cfcd->eng = cfed->eng;
    cfcd->pCFE = cfed->pCFE;
    cfcd->isCFE = FALSE;
    cfcd->cfe_itype_state = cfed->cfe_itype_state;
    getCfeElementFontData(cfcd, pComponentIndex, language);

    font = TsFont_newex(memMgr, funcs, cfcd);

    if(font != NULL)
        cfcd->eng->refCount++;

    return font;
}

CfeErrCode fontNameHandler(FS_STATE *state, TS_CONST TsChar* CFEPath, TS_CONST TsChar* ComponentFontName, TS_CONST TsChar* locationHint, void *data, TsChar *fileBuffer,
    TsUInt32_t bufferLength, void **address, TsUInt32_t *offset, TsUInt32_t *length)
{
    TsFontResourceFromNameCallbacks callbacks;
    TsResource *resource;
    TsChar *sf, *sb;
    TsChar *compPath;
    TsChar *compFile;
    TsULong compLen;

    TS_UNUSED_PARAMETER(state);
    resource = (TsResource *)data;
    callbacks = resource->fontResourceFromNameCallbacks;

    if ((callbacks.getFontResourceFromName == NULL) ||
        (TS_OK != callbacks.getFontResourceFromName(callbacks.data, CFEPath, ComponentFontName, locationHint,fileBuffer, bufferLength, address, offset, length)))
    {
        /* try the location hint as full path */
        if (TS_STRLEN(locationHint) != 0)
        {
            if((TS_ACCESS(locationHint, 0)) != -1)
            {
                TS_STRNCPY(fileBuffer, locationHint, bufferLength);
                return CFE_SUCCESS;
            }
        }

        compPath = (TsChar *)TsMemMgr_malloc(resource->memMgr, TS_MAX_FONT_PATH_LEN);
        if(compPath == NULL)
        {
            TS_PRINTF_DEBUG(("TsMemMgr_malloc failed in fontNameHandler\n"));
            return CFE_MALLOC_ERROR;
        }

        /* copied from CFE code - isolate the .cfr file path */
        TS_STRNCPY(compPath, CFEPath, TS_MAX_FONT_PATH_LEN - 1);
        compPath[TS_MAX_FONT_PATH_LEN - 1] = '\0';
        sf = TS_STRRCHR(compPath, '/');
        if (sf != NULL) 
        {
            sf++;
        }
        sb = TS_STRRCHR(compPath, '\\');
        if (sb != NULL)
        {
            sb++;
        }
        compFile = ( (sf != NULL) && (sb != NULL)) ? ((sf > sb) ? sf : sb) : ((sf != NULL) ? sf : ( (sb != NULL) ? sb : compPath));
        compLen = (TsULong)((TS_MAX_FONT_PATH_LEN - 1) - (compFile - compPath));

        /* try the location hint as relative path */
        if (TS_STRLEN(locationHint) != 0)
        {
            TS_STRNCPY(compFile, locationHint, compLen);
            compPath[TS_MAX_FONT_PATH_LEN - 1] = '\0';

            if((TS_ACCESS(compPath, 0)) != -1)
            {
                TS_STRNCPY(fileBuffer, compPath, bufferLength);
                TsMemMgr_free(resource->memMgr, compPath);
                return CFE_SUCCESS;
            }
        }

        TsMemMgr_free(resource->memMgr, compPath);
        return CFE_FILE_NOT_FOUND_ERROR;
    }

    return CFE_SUCCESS;
}

static TsFont *
iType_CFEinitFont(void *data, TsFontSpec fontSpec)
{
    Fontdata *d;
    ItFontEngData *fe;
    TsMemMgr *memMgr;

    FS_STATE *state;    /* used for FS_STATE owned by font engine */
    FS_LONG err;

    TS_CONST TsFontFuncs *funcs;

    CFE *pCfe = NULL;
    FS_USHORT cfcCount = 0;
    TsFont *font;
    FontNameHandler cfeFnHandler = fontNameHandler;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsFontFuncs funcTable;    /* function pointer table */
    initFontFuncs(&funcTable);
    funcs = &funcTable;
#else
    funcs = &itype_font_func;
#endif

    fe = (ItFontEngData *)data;

    memMgr = fe->memMgr;

    state =  TS_ITYPE_NEW_CLIENT(fe->pstate, 0);
    if (state == NULL){ return NULL; }

    /* Extract the name to be used to set the font */
    err = ERR_FONT_BUFFER_TOO_SMALL;

    TS_SET_MEMSTR(memMgr, "iType glue: iType_CFEinitFont");

    switch (fontSpec.resource.type)
    {
        case TS_RESOURCETYPE_MEMORY:
            err = CFE_load(state, NULL, (FS_BYTE *)fontSpec.resource.file.mem.address, fontSpec.resource.file.mem.length, cfeFnHandler, &fontSpec.resource, &pCfe);
            break;
        case TS_RESOURCETYPE_PATH:
            err = CFE_load(state, fontSpec.resource.file.spec.path, NULL, 0, cfeFnHandler, &fontSpec.resource, &pCfe);
            break;
#if 0   /* Note: Klocwork reports 'unreachable code' here since the resource type is an enumeration */
        default:
            TS_PRINTF_DEBUG(("iType_CFEinitFont: invalid TsResource type\n"));
            FontData_cleanupAndReturnNULL(d); 
#endif
    }

    if (IS_CFE_ERROR(err) || pCfe == NULL)
    {
        TS_ITYPE_ERROR_MSG("iType_CFEinitFont", "CFE_load", (long)err);
        TS_ITYPE_END_CLIENT(state);
        return NULL;
    }

    d = TsMemMgr_calloc(memMgr,1,sizeof(Fontdata));
    if(d == NULL)
    {
        TS_ITYPE_END_CLIENT(state);
        return NULL;
    }

    d->eng = fe;
    d->cfe_itype_state = state;

    TS_CLEAR_MEMSTR(memMgr);

    d->numFonts = 1;
    d->pCFE = pCfe;
    d->isCFE = TRUE;

    getCfeElementFontData(d, 0, NULL); /* CFR fontdata will contain the fontdata of first component in CFR with language as NULL. */

    font = TsFont_newex(memMgr, funcs, d);

    /* Deferred Loading of components. Component fonts will be loaded when required.*/
    if(font != NULL)
    {
        d->eng->refCount++;

        err = CFE_get_component_count(pCfe, &cfcCount);
        CLEANUP_AND_RETURN_NULL_IF_IS_CFE_ERROR(err, d);
        font->cfcCount = cfcCount;

        font->cfrFonts = TsMemMgr_calloc(memMgr, cfcCount, sizeof(TsDynamicArray*));
        if(font->cfrFonts == NULL)
        {
            FontData_cleanupAndReturnNULL(d);
        }
    }

    return font;
}
#endif /* TS_DISABLE_CFR */

static TsFont *
iType_initFont(void *data, TsFontSpec fontSpec)
{
    ItFontEngData *fe;
    TsSize nameLen;
    TsChar *fontname;
    TsMemMgr *memMgr;
    Fontdata *d;
    ItFontData *fd;
    FONT_METRICS *fm;

    FS_STATE *state;    /* used for FS_STATE owned by font engine */
    FS_LONG err;
    TsFont *font;
    TsResult result;

    TS_CONST TsFontFuncs *funcs;

#ifndef TS_DISABLE_CFR
    CFE_TYPE cfe_type = CFE_TYPE_UNKNOWN;
#endif

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
        TsFontFuncs funcTable;    /* function pointer table */
        initFontFuncs(&funcTable);
        funcs = &funcTable;
#else
        funcs = &itype_font_func;
#endif

    fe = (ItFontEngData *)data;
    memMgr = fe->memMgr;
    state = fe->pstate;

#ifndef TS_DISABLE_CFR
    err = CFE_SUCCESS;

    switch (fontSpec.resource.type)
    {
        case TS_RESOURCETYPE_MEMORY:
            err = CFE_get_file_type(NULL, fontSpec.resource.file.mem.address, fontSpec.resource.file.mem.length, state, &cfe_type);
            break;
        case TS_RESOURCETYPE_PATH:
            err = CFE_get_file_type(fontSpec.resource.file.spec.path, NULL, 0, state, &cfe_type);
            break;
    }

    if(IS_CFE_ERROR(err))
    {
        TS_ITYPE_ERROR_MSG("iType_initFont", "CFE_get_file_type", (long)err);
        return NULL;
    }

    if(cfe_type == CFE_TYPE_CFR)
    {
        font = iType_CFEinitFont(data, fontSpec);
    }
    else
#endif /* TS_DISABLE_CFR */
    {
        /* Extract the name to be used to set the font */
        err = ERR_FONT_BUFFER_TOO_SMALL;
        nameLen = MAX_FONT_NAME_LEN;
        fontname = NULL;

        TS_SET_MEMSTR(memMgr, "iType glue: iType_initFont");

        while ((err == ERR_FONT_BUFFER_TOO_SMALL) && (nameLen <= TS_MAX_FONT_NAME_LEN))
        {
            fontname = TsMemMgr_calloc(memMgr, nameLen+1, sizeof(TsChar));
            if (fontname == NULL)
            {
                TS_CLEAR_MEMSTR(memMgr);
                return NULL;
            }

            switch (fontSpec.resource.type)
            {
                case TS_RESOURCETYPE_MEMORY:
                    err = FS_load_font(state, NULL,
                                (FS_BYTE *)fontSpec.resource.file.mem.address, (FS_ULONG)fontSpec.index,
                                (FS_ULONG)nameLen, fontname);
                    break;
                case TS_RESOURCETYPE_PATH:
#ifdef TS_ITYPE_SUPPORTS_FS_LOAD_FONT_WITH_OFFSET
                    err = FS_load_font_with_offset(state, fontSpec.resource.file.spec.path,
                            NULL, (FS_ULONG)fontSpec.index, (FS_ULONG)nameLen, fontname,
                            (FS_ULONG)fontSpec.resource.file.spec.offset,
                            (FS_ULONG)fontSpec.resource.file.spec.length);

#else
                    if (fontSpec.resource.file.spec.offset == 0)
                    {
                        err = FS_load_font(state, fontSpec.resource.file.spec.path,
                                NULL, (FS_ULONG)fontSpec.index, (FS_ULONG)nameLen, fontname);
                    }
                    else
                    {
                        TS_PRINTF_DEBUG(("iType_initFont: resource with offset not supported by this iType revision\n"));
                        TsMemMgr_free(memMgr, fontname);
                    }
#endif
                    break;
#if 0       /* Note: Klocwork reports 'unreachable code' here since the resource type is an enumeration */
                default:
                    TS_PRINTF_DEBUG(("iType_initFont: invalid TsResource type\n"));
                    TsMemMgr_free(memMgr, fontname);
#endif
            }

            nameLen *= 2;

            if (IS_ITYPE_MALLOC_ERROR(err) && (memMgr != NULL))
            {
                /* attempt to recover memory */
                TsMemMgrMessageData md;
                md.bytesNeeded = 0;
                md.freeMaximumPossible = TRUE;
                md.sender = data;
                md.senderID = 0;
                md.senderTag = TsTag_memMgrFntEng;
                if (TS_OK == TsMemMgr_reduce(memMgr, &md))
                {
                    err = ERR_FONT_BUFFER_TOO_SMALL; /* make loop continue */
                }
            }
        }

        if (IS_ITYPE_ERROR(err))
        {
            TS_ITYPE_ERROR_MSG("iType_initFont", "FS_load_font", (long)err);
            TsMemMgr_free(memMgr, fontname);
            return NULL;
        }

        d = TsMemMgr_calloc(memMgr, 1, sizeof(Fontdata));
        if(d == NULL)
        {
            TsMemMgr_free(memMgr, fontname);
            TS_CLEAR_MEMSTR(memMgr);
            return NULL;
        }

        fd = TsMemMgr_calloc(memMgr, 1, sizeof(ItFontData));
        if(fd == NULL)
        {
            TsMemMgr_free(memMgr, fontname);
            TsMemMgr_free(memMgr, d);
            TS_CLEAR_MEMSTR(memMgr);
            return NULL;
        }

        fd->platform = TS_INVALID_CMAP_VALUE;
        fd->encoding = TS_INVALID_CMAP_VALUE;

        d->eng = fe;
        d->fontdata = fd;
        d->cfe_itype_state = NULL;

        state = fe->pstate;

        fd->state = TS_ITYPE_NEW_CLIENT(state, 0);
        if (fd->state == NULL) {FontData_cleanupAndReturnNULL(d); }

        nameLen = TS_STRLEN(fontname) + 1;
        d->name = TsMemMgr_malloc(memMgr, nameLen);
        if (d->name != NULL)
        {
            TS_MEMCPY(d->name, fontname, nameLen);
            TsMemMgr_free(memMgr, fontname);
        }
        else
        {
            TsMemMgr_free(memMgr, fontname);
            FontData_cleanupAndReturnNULL(d);
        }

        d->isCFE = FALSE;

#ifndef TS_DISABLE_CFR
        d->pCFE = NULL;
#endif

        fd->componentIndex = (FS_USHORT)-1;

        /* Now set the font */

        err = FS_set_font(fd->state, d->name);
        CLEANUP_AND_RETURN_NULL_IF_IS_ITYPE_ERROR(err, d);

        /* Set the cmap  */
        err = setCmap(fd);
        CLEANUP_AND_RETURN_NULL_IF_IS_ITYPE_ERROR(err, d);

        /* Get metrics from head table */
        result = get_head_metrics(d);
        CLEANUP_AND_RETURN_NULL_IF_IS_TS_ERROR(result, d);

        /* Validate the glyph data format */
        result = validateGlyphDataFormat(fd);
        CLEANUP_AND_RETURN_NULL_IF_IS_TS_ERROR(result, d);  /* Note: Klocwork reports 'unreachable code' here since
                                                               validateGlyphDataFormat returns TS_OK for most builds. */

        /* Get metrics from OS2 table */
        result = get_OS2_metrics(d);
        CLEANUP_AND_RETURN_NULL_IF_IS_TS_ERROR(result, d);

        /* Get metrics from hhea table */
        result = get_hhea_metrics(d);
        CLEANUP_AND_RETURN_NULL_IF_IS_TS_ERROR(result, d);

        /* malloc the font metrics structure */
        fm = TsMemMgr_malloc(memMgr, sizeof(FONT_METRICS));
        if (fm == NULL) { FontData_cleanupAndReturnNULL(d); }

        /* Get metrics from iType metrics function */
        err = FS_font_metrics(fd->state, fm);
        if (IS_ITYPE_ERROR(err))
        {
            TsMemMgr_free(memMgr, fm);
            FontData_cleanupAndReturnNULL(d);
        }

        /* legal range is 16 to 16386 */
        fd->unitsPerEm = (TsInt16)MIN(MAX(fm->unitsPerEm, 16), 16386);

        /* Extract the number of fonts */
        d->numFonts = ((fm->font_type & FM_FLAGS_TTC) != 0) ? fm->numFontsInTTC : 1;

        /* Is this a stroke (STIK) font? */
        if ((fm->font_type & FM_FLAGS_STIK) != 0)
            fd->flags |= FONT_FLAG_IS_STROKE_FONT;

        /* get the family name */
        nameLen = TS_STRLEN(fm->font_family_name) + 1;
        d->familyName = TsMemMgr_malloc(memMgr, nameLen);
        if (d->familyName != NULL)
        {
            TS_MEMCPY(d->familyName, fm->font_family_name, nameLen-1);
            d->familyName[nameLen-1] = 0;
        }
        else
        {
            TsMemMgr_free(memMgr, fm);
            FontData_cleanupAndReturnNULL(d);
        }

        /* free the font metrics structure */
        TsMemMgr_free(memMgr, fm);

        /* Get metrics from post table */
        result = get_post_metrics(d);
        CLEANUP_AND_RETURN_NULL_IF_IS_TS_ERROR(result, d);

        /* Determine whether this font has an icon table */
        {
            if (isTable(d, TsMakeTag('I', 'c', 'o', 'n')))
                fd->flags |= FONT_FLAG_HAS_ICON_TABLE;
        }

        /* Determine whether this font has a kerning table */
        {
            if (isTable(d, TsMakeTag('k', 'e', 'r', 'n')))
                fd->flags |= FONT_FLAG_HAS_KERN_TABLE;
        }

        /* Set the flag that indicates get_glyph functions will  turn off cmap */
        err = FS_set_flags(fd->state, FLAGS_CMAP_OFF);
        CLEANUP_AND_RETURN_NULL_IF_IS_ITYPE_ERROR(err, d);

        font = TsFont_newex(memMgr, funcs, d);

        if(font != NULL)
            d->eng->refCount++;

    }

    return font;
}

static void
iType_doneEngine(void *data)
{
    ItFontEngData *itypeEngineData;
    FS_LONG err;
    TsMemMgr *memMgr;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(data);

    itypeEngineData = (ItFontEngData *)data;

    if(itypeEngineData->refCount <= 1)
    {
        if (itypeEngineData->isAttached)
        {
            /* This client attached to an existing iType instance */
            err = FS_end_client(itypeEngineData->pstate);
            if (IS_ITYPE_ERROR(err))
            {
                TS_ITYPE_ERROR_MSG("iType_doneEngine", "FS_end_client", (long)err);
            }
        }
        else /* This client created the iType instance */
        {
            err = FS_exit(itypeEngineData->pstate);
            if (IS_ITYPE_ERROR(err))
            {   /* Note: Klocwork reports 'unreachable code' here since it thinks FS_exit always returns SUCCESS. */
                TS_ITYPE_ERROR_MSG("iType_doneEngine", "FS_exit", (long)err);
            }
        }

        memMgr = itypeEngineData->memMgr;
        TS_SET_MEMSTR(memMgr, "iType glue: iType_doneEngine");
        TsMemMgr_free(memMgr, itypeEngineData);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
    else
    {
        TS_PRINTF_DEBUG(("Memory Leak: iType_doneEngine called with refcount %ld\n", (long)itypeEngineData->refCount))
        TS_ASSERT(0);
    }
}

static TsResult
iTypeFontEngine_getEngineInfo(void *data, TsFontEngineInfo *info)
{
    ItFontEngData *itypeEngineData;
    FS_ULONG versionNum;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(data);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(info);

    /* Copy the font engine name. There is no function to get name...so just define it */
    TS_STRNCPY(info->name, ITYPE_FONT_ENGINE_NAME, TS_FONT_ENGINE_NAME_MAX_LENGTH);
    info->name[TS_FONT_ENGINE_NAME_MAX_LENGTH] = 0;

    /* Build a version string from the version number returned by iType */
    itypeEngineData = (ItFontEngData *)data;

    versionNum = FS_get_version(itypeEngineData->pstate);
    /* Must be iType 2.3 or later.
    * MAJOR_VERSION = 2   (0x0002)
    * MINOR_VERSION = 300 (0x012C)
    * These two numbers are packed into versionNum.
    */
    if (versionNum < 0x0002012C)
    {
        TS_PRINTF_DEBUG(("iType Version is invalid\n"));
    }

#ifdef TS_ITYPE_SUPPORTS_FS_VERSION_STRING
    {
        TS_STRNCPY(info->version, FS_VERSION_STRING, TS_FONT_ENGINE_VERSION_MAX_LENGTH);
        info->version[TS_FONT_ENGINE_VERSION_MAX_LENGTH] = '\0';
        result = TS_OK;
    }
#else
    {
        int numChars;
        numChars = TS_SNPRINTF((info->version, TS_FONT_ENGINE_VERSION_MAX_LENGTH, "%ld.%ld",versionNum >> 16, versionNum & 0x0000FFFF));

        if (numChars <= 0)
        {
            info->version[0] = '\0';
            result = TS_ERR_RETURNED_STRING_WAS_TRUNCATED;
        }
        else if (numChars >= TS_FONT_ENGINE_VERSION_MAX_LENGTH)
        {
            info->version[TS_FONT_ENGINE_VERSION_MAX_LENGTH] = '\0';
            result = TS_ERR_RETURNED_STRING_WAS_TRUNCATED;
        }
        else
        {
            info->version[numChars] = '\0';
            result = TS_OK;
        }
    }
#endif
    return(result);
}

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
void initEngineFuncs(TsFontEngineFuncs *pf)
{
    pf->createFont = iType_initFont;
    pf->deleteIt = iType_doneEngine;
    pf->getEngineInfo = iTypeFontEngine_getEngineInfo;
}
#else
TS_CONST TsFontEngineFuncs itype_engine_func =
{
    iType_initFont,
    iType_doneEngine,
    iTypeFontEngine_getEngineInfo
};
#endif /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES  */


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsFontEngine *
iTypeFontEngine_newex(TsMemMgr *memMgr, /*FS_STATE */ void *state, TsUInt32 heapSize, TsByte *heap)
{
    FS_LONG err;
    ItFontEngData *itypeEngineData;
    TS_CONST TsFontEngineFuncs *funcs;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsFontEngineFuncs funcTable;    /* function pointer table */
    initEngineFuncs(&funcTable);
    funcs = &funcTable;
#else
    funcs = &itype_engine_func;
#endif

    TS_SET_MEMSTR(memMgr, "iTypeFontEngine_newex");

    itypeEngineData = TsMemMgr_malloc(memMgr, sizeof(ItFontEngData));
    TS_RETURN_NULL_IF_NULL(itypeEngineData);

    itypeEngineData->memMgr = TsMemMgr_copyHandle(memMgr);

    if (state == NULL)
    {
    
        /* Construct a new iType instance */
        itypeEngineData->pstate = &itypeEngineData->state;
        itypeEngineData->isAttached = FALSE;

#ifdef TS_ITYPE_SUPPORTS_CLIENT_HEAP
 
        if (heap != NULL)
            err = FS_init_ex(itypeEngineData->pstate, (FS_VOID *)heap, (FS_ULONG)heapSize);
        else
            err = FS_init(itypeEngineData->pstate, (FS_ULONG)heapSize);
#else

        if (heap != NULL)
        {
            TS_PRINTF_DEBUG(("Error: iType version does not support client heap.\n"));
			
            TsMemMgr_releaseHandle(itypeEngineData->memMgr);
            TsMemMgr_free(memMgr, itypeEngineData);
            return(NULL);
        }
 
        err = FS_init(itypeEngineData->pstate, (FS_ULONG)heapSize);
#endif

        if (IS_ITYPE_ERROR(err))
        {
         
            TsMemMgr_releaseHandle(itypeEngineData->memMgr);
            TsMemMgr_free(memMgr, itypeEngineData);
            return(NULL);
        }
    }
    else
    {
     
        /* Add a client to an existing iType instance */
#ifdef TS_ITYPE_INT_MEM
        if (heapSize != 0)
        {
        
            TS_PRINTF_DEBUG(("WARNING: Cannot resize the iType heap because INT_MEM is defined, heapSize ignored\n"));
            heapSize = 0;
        }
        if (heap != NULL)
        {
            /* not supported */
			
            TsMemMgr_releaseHandle(itypeEngineData->memMgr);
            TsMemMgr_free(memMgr, itypeEngineData);
            return (NULL);
        }
#else
        TS_UNUSED_PARAMETER(heap);
#endif /* TS_ITYPE_INT_MEM */

        itypeEngineData->pstate = FS_new_client(state, (FS_ULONG)heapSize);
        if (itypeEngineData->pstate == NULL)
        {
            err = FS_error(state);
            TS_ITYPE_ERROR_MSG("iTypeFontEngine_construct", "FS_new_client", (long)err);
			

            TsMemMgr_releaseHandle(itypeEngineData->memMgr);
            TsMemMgr_free(memMgr, itypeEngineData);
            TS_CLEAR_MEMSTR(memMgr);
            return(NULL);
        }
		
        itypeEngineData->isAttached = TRUE;
    }

    TS_CLEAR_MEMSTR(memMgr);

    itypeEngineData->refCount = 1;

    /* Now construct and return the font engine base class */
    return(TsFontEngine_newex(memMgr, funcs, itypeEngineData));
}

TsFontEngine *
iTypeFontEngine_new(/*FS_STATE */ void *state, TsUInt32 heapSize)
{
    return (iTypeFontEngine_newex(NULL, state, heapSize, NULL));
}

void *
iTypeFontEngine_getFS_STATE(TS_CONST TsFontEngine *fontEngine)
{
    ItFontEngData *itypeEngineData;
    TsFontEngineInfo info;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fontEngine);

    if (TsFontEngine_getEngineInfo(fontEngine, &info) != TS_OK)
        return(NULL);

    if (TS_STRCMP(ITYPE_FONT_ENGINE_NAME, info.name) != 0)
    {
        TS_PRINTF_DEBUG(("iTypeFontEngine_getFS_STATE called with TsFontEngine that does not use iType\n"));
        return(NULL);
    }

    itypeEngineData = (ItFontEngData *)fontEngine->data;

    return(itypeEngineData->pstate);
}

TsUInt32
iTypeFontEngine_getHeapBytesAllocated(TS_CONST TsFontEngine *fontEngine)
{
    ItFontEngData *itypeEngineData;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(fontEngine, 0)

    itypeEngineData = (ItFontEngData *)fontEngine->data;

#ifdef TS_ITYPE_SUPPORTS_FS_GET_HEAP_USED
    return(FS_get_heap_used(itypeEngineData->pstate));
#else
    return((TsUInt32)itypeEngineData->pstate->server->allocated);
#endif
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
