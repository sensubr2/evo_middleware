/*****************************************************************************
 *
 *  otwbiter.c - WTLE OpenType internal Word Block Iterator implementation.
 *
 *  Copyright (C) 2002-2005, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otcommon.h"
#include "otwbiter.h"

void
TsOtWordBlockIter_init(TsOtWordBlockIter *h, TsOtWordBlock *w, TsUInt16 flags,
                       TsOtTable(TsOtGDEFHeader) *gdef,
                       TsOtScaledFont scaledFont)
{
#ifdef TS_OT_DEBUG
    h->tabCount = 0;
#endif

    h->word = w;
    h->scaledFont = scaledFont;
    h->lookupFlags = flags;
    h->gdef = gdef;

    h->index = -1;
    h->currGID = 0;
}

void
TsOtWordBlockIter_reset(TsOtWordBlockIter *h)
{
    h->index = -1;
    h->currGID = 0;
}

static TsBool
TsOtWordBlockIter_ignoreGlyph(TS_CONST TsOtWordBlockIter *h)
{
    if (h->gdef != NULL)
    {
        if (((h->lookupFlags & TsOtLF_IGNOREGLYPHMASK) != 0) ||
            ((h->lookupFlags & TsOtLF_MARKATTACHMENTTYPE) != 0))
        {
            TsOtGlyphClass gc;
            gc = TsOtGDEFHeader_getGlyphClass(h->gdef, h->currGID);

            switch (gc)
            {
            case TsOtGC_ZERO:
                break;
            case TsOtGC_BASE:
                if ((h->lookupFlags & TsOtLF_IGNOREBASEGLYPHS) != 0)
                {
                    /* If set, skips over base glyphs. */
                    return(TRUE);
                }
                break;
            case TsOtGC_LIGATURE:
                if ((h->lookupFlags & TsOtLF_IGNORELIGATURES) != 0)
                {
                    /* If set, skips over ligatures. */
                    return(TRUE);
                }
                break;
            case TsOtGC_MARK:
                if ((h->lookupFlags & TsOtLF_IGNOREMARKS) != 0)
                {
                    /* If set, skips over combining marks. */
                    return(TRUE);
                }
                if ((h->lookupFlags & TsOtLF_MARKATTACHMENTTYPE) != 0)
                {
                    TsUInt16 markAttachmentType;
                    TsUInt16 mc;

                    markAttachmentType =
                    (TsUInt16)((h->lookupFlags & TsOtLF_MARKATTACHMENTTYPE) >>
                           TsOtLF_MARKATTACHMENTSHIFT);

                    mc = TsOtGDEFHeader_getMarkAttachClass(h->gdef,
                                                           h->currGID);

                    if (mc != markAttachmentType)
                    {
                        /* If not zero, skips over all marks of attachment type
                           different from specified.
                        */
                        return(TRUE);
                    }
                }
                break;
            case TsOtGC_COMPONENT:
                break;
            default:
                /* should never get here */
                TS_ASSERT(0); /* Klocwork reports 'unreachable code' here. This default case will
                                 be left in, in case there is an error that causes it to be hit. */
                break;
            }
        }
    }
    return(FALSE);
}

TsBool
TsOtWordBlockIter_prev(TsOtWordBlockIter *h)
{
    return(TsOtWordBlockIter_prev_CountNOPs(h, NULL));
}

TsBool
TsOtWordBlockIter_prev_CountNOPs(TsOtWordBlockIter *h, TsUInt16 *numNOPs)
{
    TsUInt16 cntNOPs;
    cntNOPs = 0;
    for (--h->index; 0 <= h->index; --h->index)
    {
        h->currGID = TsOtWordBlock_getGlyphID(h->word, h->index);
        if (h->currGID != TsGlyphID_NOP)
        {
            if (!TsOtWordBlockIter_ignoreGlyph(h))
            {
                if (numNOPs != NULL)
                    *numNOPs = cntNOPs;
                return(TRUE);
            }
        }
        else cntNOPs++;
    }
    h->index++;
    return(FALSE);
}

TsBool
TsOtWordBlockIter_next(TsOtWordBlockIter *h)
{
    for (h->index++; h->index < TsOtWordBlock_length(h->word); h->index++)
    {
        h->currGID = TsOtWordBlock_getGlyphID(h->word, h->index);
        if (h->currGID != TsGlyphID_NOP)
        {
            if (!TsOtWordBlockIter_ignoreGlyph(h))
            {
                return(TRUE);
            }
        }
    }
    --h->index;
    return(FALSE);
}

TsOtWordBlockIterState
TsOtWordBlockIter_getState(TS_CONST TsOtWordBlockIter *h)
{
    TsOtWordBlockIterState state;
    state.i = h->index;
    /*
       This used to also save currGID which was found to be flawed logic.
       After saving state, the GID at index "i" can be replaced legitimately.
       Restoring state with the previous GID caused trouble.
    */
    return(state);
}

void
TsOtWordBlockIter_setState(TsOtWordBlockIter *h, TsOtWordBlockIterState state)
{
    h->index = state.i;
    h->currGID = TsOtWordBlock_getGlyphID(h->word, h->index);
}

TsUInt16
TsOtWordBlockIter_getFlags(TS_CONST TsOtWordBlockIter *h)
{
    return(h->lookupFlags);
}

void
TsOtWordBlockIter_setFlags(TsOtWordBlockIter *h, TsUInt16 flags)
{
    h->lookupFlags = flags;
}

TsBool
TsOtWordBlockIter_matchNext(TsOtWordBlockIter *h, TS_CONST TsOtTable(TsOtGlyphID) *g,
                            TsUInt16 cnt)
{
    TsIndex i;

    for (i = 0; i < cnt; i++)
    {
        if (!TsOtWordBlockIter_next(h) ||
            (TsOtArrayOfVal(g, i, TsOtSizeOf(TsOtGlyphID)) != h->currGID))
        {
            return(FALSE);
        }
    }
    return(TRUE);
}

TsBool
TsOtWordBlockIter_classMatchNext(TsOtWordBlockIter *h,
                                 TS_CONST TsOtTable(TsUInt16) *cls,
                                 TsUInt16 cnt,
                                 TsOtTable(TsOtClassDef) *classDef)
{
    TsIndex i;

    for (i = 0; i < cnt; i++)
    {
        if (!TsOtWordBlockIter_next(h) ||
            (TsOtArrayOfVal(cls, i, TsOtSizeOf(TsUInt16)) !=
             TsOtClassDef_get(classDef, h->currGID)))
        {
            return(FALSE);
        }
    }
    return(TRUE);
}

TsBool
TsOtWordBlockIter_matchPrev(TsOtWordBlockIter *h, TS_CONST TsOtTable(TsOtGlyphID) *g,
                            TsUInt16 cnt)
{
    TsIndex i;

    for (i = 0; i < cnt; i++)
    {
        if (!TsOtWordBlockIter_prev(h) ||
            (TsOtArrayOfVal(g, i, TsOtSizeOf(TsOtGlyphID)) != h->currGID))
        {
            return(FALSE);
        }
    }
    return(TRUE);
}

TsBool
TsOtWordBlockIter_classMatchPrev(TsOtWordBlockIter *h,
                                 TS_CONST TsOtTable(TsUInt16) *cls,
                                 TsUInt16 cnt,
                                 TsOtTable(TsOtClassDef) *classDef)
{
    TsIndex i;

    for (i = 0; i < cnt; i++)
    {
        if (!TsOtWordBlockIter_prev(h) ||
            (TsOtArrayOfVal(cls, i, TsOtSizeOf(TsUInt16)) !=
             TsOtClassDef_get(classDef, h->currGID)))
        {
            return(FALSE);
        }
    }
    return(TRUE);
}

/*  this is defined via inline macro in header file
TsOtGlyphID
TsOtWordBlockIter_getGlyphID(TsOtWordBlockIter *h)
{
    return(h->currGID);
}
*/

TsLength
TsOtWordBlockIter_length(TS_CONST TsOtWordBlockIter *h)
{
    return(TsOtWordBlock_length(h->word));
}

#ifdef TS_OT_DEBUG_VERBOSE
static void
dump_buffer(TsOtWordBlockIter *h)
{
    int j;

    TS_OT_TRACE(("\nWORD: glyph i:"));
    for (j = 0; j < TsOtWordBlock_length(h->word); j++)
    {
        TS_OT_TRACE(("%5d ", TsOtWordBlock_getGlyphID(h->word, j)));
    }
    TS_OT_TRACE(("\n\n"));
}
#endif

#ifdef TS_OT_DEBUG
void
print_word(TS_CONST TsOtWordBlockIter *iter)
{
    int j;

    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Text run:\n"));
    for (j = 0; j < TsOtWordBlock_length(iter->word); j++)
    {
        print_tabs(iter->tabCount);
        if(TsOtWordBlock_getGlyphID(iter->word, j)== TsGlyphID_NOP)
        {
            TS_OT_TRACE(("     NOP\n"));
        }
        else
        {
            TS_OT_TRACE(("   %5d\n", TsOtWordBlock_getGlyphID(iter->word, j)));
        }
    }
}
#endif

void
TsOtWordBlockIter_setGlyphID(TsOtWordBlockIter *h, TsOtGlyphID g)
{
#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("change glyphID %5d (at index %d) to %5d\n",
                 h->currGID, h->index, g));
#endif

    TsOtWordBlock_setGlyphID(h->word, h->index, g);
    h->currGID = g;

#ifdef TS_OT_DEBUG_VERBOSE
    dump_buffer(h);
#endif
}

TsResult
TsOtWordBlockIter_append(TsOtWordBlockIter *h, TsUInt16 c,
                         TS_CONST TsOtTable(TsOtGlyphID) *gid)
{
    TsIndex i;
    TsOtGlyphID g;

#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("append %d glyphID(s) (after index %d):\n", c, h->index));
#endif

    if (TsOtWordBlock_append(h->word, h->index, c) != TS_OK)
    {
        return TS_ERR;
    }
    g = h->currGID;

    for (i = 0; i < c; i++)
    {
        TsPositionAdjust *pa;
        g = TsOtArrayOfVal(gid, i, TsOtSizeOf(TsOtGlyphID));

        h->index++;

#ifdef TS_OT_DEBUG_VERBOSE
        TS_OT_TRACE(("\tglyphID appended %5d (%d)\n", g, i));
#endif

        TsOtWordBlock_setGlyphID(h->word, h->index, g);
        TsOtWordBlock_setContext(h->word, h->index, TS_CONTEXT_NONE);
        pa = TsOtWordBlock_positionAdjust(h->word, h->index);
        if (pa != NULL)
        {
            TsPositionAdjust_defaultPos(pa);
        }
    }
    h->currGID = g;

#ifdef TS_OT_DEBUG_VERBOSE
    dump_buffer(h);
#endif

    return TS_OK;
}

TsContextPosition
TsOtWordBlockIter_getContext(TS_CONST TsOtWordBlockIter *h)
{
    return(TsOtWordBlock_getContext(h->word, h->index));
}

static void
TsOtWordBlockIter_setPosAdjIndex(TS_CONST TsOtWordBlockIter *h,
                                 TsPAType type, TsInt8 relIndex)
{
    TsPositionAdjust *posAdj;

    posAdj = TsOtWordBlock_positionAdjust(h->word, h->index);
    if (posAdj == NULL)
        return;

    posAdj->indexType = type;

    posAdj->index = relIndex;

    posAdj->u.place.xPlacement = 0;
    posAdj->u.place.yPlacement = 0;
}

void
TsOtWordBlockIter_setCombining(TS_CONST TsOtWordBlockIter *h, TsIndex relIndex)
{
#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("set combiningIndex at index %d to %d\n", h->index, relIndex));
#endif

    TsOtWordBlockIter_setPosAdjIndex(h, TS_POSADJ_COMBINING, (TsInt8)relIndex);
}

void
TsOtWordBlockIter_setConnected(TS_CONST TsOtWordBlockIter *h, TsIndex relIndex)
{
#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("set connectedIndex at index %d to %d\n", h->index, relIndex));
#endif

    TsOtWordBlockIter_setPosAdjIndex(h, TS_POSADJ_CONNECTED, (TsInt8)relIndex);
}

void
TsOtWordBlockIter_setLigaCaret(TS_CONST TsOtWordBlockIter *h, TsIndex relIndex)
{
#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("set ligaCaretIndex at index %d to %d\n", h->index, relIndex));
#endif

    TsOtWordBlockIter_setPosAdjIndex(h, TS_POSADJ_LIGACARET, (TsInt8)relIndex);
}

void
TsOtWordBlockIter_setPosition(TS_CONST TsOtWordBlockIter *h, TS_CONST TsPoint *p)
{
    TsPositionAdjust *posAdj;

#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("set position at index %d to %ld, %ld\n", h->index, p->x, p->y));
#endif

    posAdj = TsOtWordBlock_positionAdjust(h->word, h->index);
    if (posAdj == NULL)
        return;

    posAdj->u.place.xPlacement = (TsPACoord)(posAdj->u.place.xPlacement + p->x);
    posAdj->u.place.yPlacement = (TsPACoord)(posAdj->u.place.yPlacement + p->y);
}

void
TsOtWordBlockIter_setAdvance(TS_CONST TsOtWordBlockIter *h, TS_CONST TsPoint *p)
{
    TsPositionAdjust *posAdj;

#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("set advance at index %d to %ld, %ld\n", h->index, p->x, p->y));
#endif

    posAdj = TsOtWordBlock_positionAdjust(h->word, h->index);
    if (posAdj == NULL)
        return;

    posAdj->u.place.xAdvance = (TsPACoord)(posAdj->u.place.xAdvance + p->x);
    posAdj->u.place.yAdvance = (TsPACoord)(posAdj->u.place.yAdvance + p->y);
}

void
TsOtWordBlockIter_setCaret(TS_CONST TsOtWordBlockIter *h, TS_CONST TsPoint *p, TS_CONST TsPoint *q)
{
    TsPositionAdjust *posAdj;

    if((p == NULL) || (q == NULL))
        return;

#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("set caret at index %d to (LTR) %ld, %ld and (RTL) %ld, %ld\n", h->index, p->x, p->y, q->x, q->y));
#endif

    posAdj = TsOtWordBlock_positionAdjust(h->word, h->index);
    if (posAdj == NULL)
        return;

    posAdj->u.caret.xCaretLTR = (TsPACoord)p->x;
    posAdj->u.caret.yCaretLTR = (TsPACoord)p->y;

    posAdj->u.caret.xCaretRTL = (TsPACoord)q->x;
    posAdj->u.caret.yCaretRTL = (TsPACoord)q->y;
}
