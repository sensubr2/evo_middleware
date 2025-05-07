/*****************************************************************************
 *
 *  otgsub.c - OpenType layout GSUB table header implementation.
 *
 *  Copyright (C) 2002, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otclassd.h"
#include "otcommon.h"
#include "otcoverg.h"
#include "otgsub.h"
#include "otutil.h"

/* ========================================================================= */

typedef struct
{
    TsInt16 deltaGlyphID;
} TsOtGSUBSingleFmt1;

typedef struct
{
    TsUInt16 glyphCount;
    TsOtArrayOf(TsOtGlyphID) substitute;
} TsOtGSUBSingleFmt2;

struct TsOtGSUBSingle_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) coverage;
    union
    {
        TsOtGSUBSingleFmt1 f1;
        TsOtGSUBSingleFmt2 f2;
    } u;
};

typedef struct TsOtGSUBSingle_ TsOtGSUBSingle;

TsOtSubTableDescDecl(TsOtGSUBSingle);

/* ========================================================================= */

struct TsOtSequence_
{
    TsUInt16 glyphCount;
    TsOtArrayOf(TsOtGlyphID) substitute;
};

TsOtTypedef(TsOtSequence);

/* ========================================================================= */

struct TsOtGSUBMultiple_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 sequenceCount;
    TsOtOffsetP(TsOtSequence) sequence;
};

TsOtTypedef(TsOtGSUBMultiple);

TsOtSubTableDescDecl(TsOtGSUBMultiple);

/* ========================================================================= */

struct TsOtAlternateSet_
{
    TsUInt16 glyphCount;
    TsOtArrayOf(TsOtGlyphID) alternate;
};

TsOtTypedef(TsOtAlternateSet);

/* ========================================================================= */

struct TsOtGSUBAlternate_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 alternateSetCount;
    TsOtOffsetP(TsOtAlternateSet) alternateSet;
};

TsOtTypedef(TsOtGSUBAlternate);

TsOtSubTableDescDecl(TsOtGSUBAlternate);

/* ========================================================================= */

struct TsOtLigature_
{
    TsOtGlyphID ligGlyph;
    TsUInt16 compCount;
    TsOtArrayOf(TsOtGlyphID) component;
};

TsOtTypedef(TsOtLigature);

/* ========================================================================= */

struct TsOtLigatureSet_
{
    TsUInt16 ligatureCount;
    TsOtOffsetP(TsOtLigature) ligature;
};

TsOtTypedef(TsOtLigatureSet);

/* ========================================================================= */

struct TsOtGSUBLigature_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 ligSetCount;
    TsOtOffsetP(TsOtLigatureSet) ligatureSet;
};

TsOtTypedef(TsOtGSUBLigature);

TsOtSubTableDescDecl(TsOtGSUBLigature);

/* ========================================================================= */

struct TsOtSubstLookupRecord_
{
    TsUInt16 sequenceIndex;
    TsUInt16 lookupToApply;
};

TsOtTypedef(TsOtSubstLookupRecord);

#define TsOtSubstLookupRecord_OTLsize 4

/* ========================================================================= */

struct TsOtSubRule_
{
    TsUInt16 glyphCount;
    TsUInt16 substCount;
    TsOtArrayOf(TsOtGlyphID) input;
    TsOtArrayOf(TsOtSubstLookupRecord) substLookupRecord;
};

TsOtTypedef(TsOtSubRule);

/* ========================================================================= */

struct TsOtSubRuleSet_
{
    TsUInt16 subRuleCount;
    TsOtOffsetP(TsOtSubRule) subRule;
};

TsOtTypedef(TsOtSubRuleSet);

/* ========================================================================= */

struct TsOtSubClassRule_
{
    TsUInt16 glyphCount;
    TsUInt16 substCount;
    TsOtArrayOf(TsUInt16) theClass;
    TsOtArrayOf(TsOtSubstLookupRecord) substLookupRecord;
};

TsOtTypedef(TsOtSubClassRule);

/* ========================================================================= */

struct TsOtSubClassSet_
{
    TsUInt16 subClassRuleCnt;
    TsOtOffsetP(TsOtSubClassRule) subClassRule;
};

TsOtTypedef(TsOtSubClassSet);

/* ========================================================================= */

typedef struct
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 subRuleSetCount;
    TsOtOffsetP(TsOtSubRuleSet) subRuleSet;
} TsOtGSUBContextFmt1;

typedef struct
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsOtOffsetS(TsOtClassDef) classDef;
    TsUInt16 subClassSetCnt;
    TsOtOffsetM(TsOtSubClassSet) subClassSet;   /* offsets may be NULL */
} TsOtGSUBContextFmt2;

typedef struct
{
    TsUInt16 glyphCount;
    TsUInt16 substCount;
    TsOtOffsetP(TsOtCoverage) coverage;
    TsOtArrayOf(TsOtSubstLookupRecord) substLookupRecord;
} TsOtGSUBContextFmt3;

struct TsOtGSUBContext_
{
    TsUInt16 format;
    union
    {
        TsOtGSUBContextFmt1 f1;
        TsOtGSUBContextFmt2 f2;
        TsOtGSUBContextFmt3 f3;
    } u;
};

TsOtTypedef(TsOtGSUBContext);

TsOtSubTableDescDecl(TsOtGSUBContext);

/* ========================================================================= */

struct TsOtChainSubRule_
{
    TsUInt16 backtrackGlyphCount;
    TsOtArrayOf(TsOtGlyphID) backtrack;
    TsUInt16 inputGlyphCount;
    TsOtArrayOf(TsOtGlyphID) input;
    TsUInt16 lookaheadGlyphCount;
    TsOtArrayOf(TsOtGlyphID) lookAhead;
    TsUInt16 substCount;
    TsOtArrayOf(TsOtSubstLookupRecord) substLookupRecord;
};

TsOtTypedef(TsOtChainSubRule);

/* ========================================================================= */

struct TsOtChainSubRuleSet_
{
    TsUInt16 chainSubRuleCount;
    TsOtOffsetP(TsOtChainSubRule) chainSubRule;
};

TsOtTypedef(TsOtChainSubRuleSet);

/* ========================================================================= */

struct TsOtChainSubClassRule_
{
    TsUInt16 backtrackGlyphCount;
    TsOtArrayOf(TsUInt16) backtrack;
    TsUInt16 inputGlyphCount;
    TsOtArrayOf(TsUInt16) input;
    TsUInt16 lookaheadGlyphCount;
    TsOtArrayOf(TsUInt16) lookAhead;
    TsUInt16 substCount;
    TsOtArrayOf(TsOtSubstLookupRecord) substLookupRecord;
};

TsOtTypedef(TsOtChainSubClassRule);

/* ========================================================================= */

struct TsOtChainSubClassSet_
{
    TsUInt16 chainSubClassRuleCnt;
    TsOtOffsetP(TsOtChainSubClassRule) chainSubClassRule;
};

TsOtTypedef(TsOtChainSubClassSet);

/* ========================================================================= */

typedef struct
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 chainSubRuleSetCount;
    TsOtOffsetP(TsOtChainSubRuleSet) chainSubRuleSet;
} TsOtGSUBChainingFmt1;

typedef struct
{
    TsOtOffsetS(TsOtCoverage) coverage;
    TsOtOffsetS(TsOtClassDef) backtrackClassDef;
    TsOtOffsetS(TsOtClassDef) inputClassDef;
    TsOtOffsetS(TsOtClassDef) lookaheadClassDef;
    TsUInt16 chainSubClassSetCnt;
    TsOtOffsetM(TsOtChainSubClassSet) chainSubClassSet; /* offset mayBe NULL */
} TsOtGSUBChainingFmt2;

typedef struct
{
    TsUInt16 backtrackGlyphCount;
    TsOtOffsetP(TsOtCoverage) backtrackCoverage;
    TsUInt16 inputGlyphCount;
    TsOtOffsetP(TsOtCoverage) inputCoverage;
    TsUInt16 lookaheadGlyphCount;
    TsOtOffsetP(TsOtCoverage) lookaheadCoverage;
    TsUInt16 substCount;
    TsOtArrayOf(TsOtSubstLookupRecord) substLookupRecord;
} TsOtGSUBChainingFmt3;

struct TsOtGSUBChaining_
{
    TsUInt16 format;
    union
    {
        TsOtGSUBChainingFmt1 f1;
        TsOtGSUBChainingFmt2 f2;
        TsOtGSUBChainingFmt3 f3;
    } u;
};

TsOtTypedef(TsOtGSUBChaining);

TsOtSubTableDescDecl(TsOtGSUBChaining);

/* ========================================================================= */

struct TsOtGSUBExtension_
{
    TsUInt16 format;                        /* documented as a USHORT */
    TsUInt16 extensionLookupType;           /* documented as a USHORT */
#ifdef OT_MALLOC_TABLE_MODEL
    void *extensionOffset;                /* documented as a ULONG  */
#else
    TsUInt32 extensionOffset;
#endif
};

TsOtTypedef(TsOtGSUBExtension);

TsOtSubTableDescDecl(TsOtGSUBExtension);

/* ========================================================================= */

struct TsOtGSUBReverse_
{
    TsUInt16 format;
    TsOtOffsetS(TsOtCoverage) coverage;
    TsUInt16 backtrackGlyphCount;
    TsOtOffsetP(TsOtCoverage) backtrackCoverage;
    TsUInt16 lookaheadGlyphCount;
    TsOtOffsetP(TsOtCoverage) lookaheadCoverage;
    TsUInt16 glyphCount;
    TsOtArrayOf(TsOtGlyphID) substitute;
};

TsOtTypedef(TsOtGSUBReverse);

TsOtSubTableDescDecl(TsOtGSUBReverse);

/* ========================================================================= */

/* const TsOtSubTableDesc gsubSTDmap[9]; */

static TsOtSubTableDesc *
TsOtGSUB_initGSUBstd(TsOtSubTableDesc *gsubSTDmap, int index)
{
    switch (index)
    {
    default:
    case 0:
        TsOtSubTableDescInitNull(gsubSTDmap);
        break;
    case 1:
        TsOtSubTableDescInit(gsubSTDmap,TsOtGSUBSingle);
        break;
    case 2:
        TsOtSubTableDescInit(gsubSTDmap,TsOtGSUBMultiple);
        break;
    case 3:
        TsOtSubTableDescInit(gsubSTDmap,TsOtGSUBAlternate);
        break;
    case 4:
        TsOtSubTableDescInit(gsubSTDmap,TsOtGSUBLigature);
        break;
    case 5:
        TsOtSubTableDescInit(gsubSTDmap,TsOtGSUBContext);
        break;
    case 6:
        TsOtSubTableDescInit(gsubSTDmap,TsOtGSUBChaining);
        break;
    case 7:
        TsOtSubTableDescInit(gsubSTDmap,TsOtGSUBExtension);
        break;
    case 8:
        TsOtSubTableDescInit(gsubSTDmap,TsOtGSUBReverse);
        break;
    }
    return gsubSTDmap;
}

static TsOtSubTableDesc *
TsOtGSUB_initGSUBstdMap(TsOtSubTableDesc gsubSTDmap[])
{
    TsOtSubTableDescInitNull((&gsubSTDmap[0]));

    TsOtSubTableDescInit((&gsubSTDmap[1]),TsOtGSUBSingle);
    TsOtSubTableDescInit((&gsubSTDmap[2]),TsOtGSUBMultiple);
    TsOtSubTableDescInit((&gsubSTDmap[3]),TsOtGSUBAlternate);
    TsOtSubTableDescInit((&gsubSTDmap[4]),TsOtGSUBLigature);
    TsOtSubTableDescInit((&gsubSTDmap[5]),TsOtGSUBContext);
    TsOtSubTableDescInit((&gsubSTDmap[6]),TsOtGSUBChaining);
    TsOtSubTableDescInit((&gsubSTDmap[7]),TsOtGSUBExtension);
    TsOtSubTableDescInit((&gsubSTDmap[8]),TsOtGSUBReverse);

    return gsubSTDmap;
}

/* ========================================================================= */

TsOtHeader(TsOtGSUBHeader) *
TsOtGSUBHeader_new(TsOtGSUBTable *b, TsMemMgr *memMgr)
{
    TsOtSubTableDesc gsubSTDmap[9];

    return(TsOtGTYPHeader_new(b, memMgr, TsOtGSUB_initGSUBstdMap(gsubSTDmap), 9));
}

static TsUInt8 *
TsOtGSUBSingle_init(TsOtGSUBSingle *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;
    begin = b;
    h->format = TS_COPYW(b);
    coverage = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, coverage);
    switch (h->format)
    {
    case 1:
        h->u.f1.deltaGlyphID = (TsInt16)TS_COPYW(b);
        break;
    case 2:
        h->u.f2.glyphCount = TS_COPYW(b);
        h->u.f2.substitute = TsOtNewArray(TsOtGlyphID, begin, b, h->u.f2.glyphCount);
        break;
    default:
        TS_OT_MALFORMED_TABLE("TsOtGSUBSingle_init", "Unknown single format");
        break;
    }
    return(b);
}

static TsOtSubTableResult
TsOtGSUBSingle_apply(TsOtTableRef(TsOtGSUBSingle),
                     TsOtWordBlockIter *iter, TsOtTable(TsOtLookupList) *llist)
{
    TsUInt16 covIndex;
    TsOtGlyphID gid;

    TsOtBeInitialize(TsOtGSUBSingle);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */
    gid = TsOtWordBlockIter_getGlyphID(iter);

#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("TsOtGSUBSingle_apply (gid %5d)\n", gid));
#endif

    if (!TsOtCoverage_contains(TsOtOffsetSRef(h->coverage), gid, &covIndex))
    {
        return(TsOtSTR_NOMATCH);
    }

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
#endif

    switch (h->format)
    {
    case 1:
        TS_OT_TRACE(("Rule matched:%d (glyph-based)  %d  ->  %d\n",covIndex, gid, gid + h->u.f1.deltaGlyphID));
        /* delta could be negative...normal conversion is to unsigned */
        TsOtWordBlockIter_setGlyphID(iter,
                           (TsOtGlyphID)((TsInt32)gid + h->u.f1.deltaGlyphID));

#ifdef TS_OT_DEBUG
        print_word(iter);
#endif
        break;
    case 2:
        TS_OT_TRACE(("Rule matched:%d (glyph-based)  %d  ->  %d\n",covIndex, gid, TsOtArrayOfVal(h->u.f2.substitute,covIndex,TsOtSizeOf(TsOtGlyphID))));
        TsOtWordBlockIter_setGlyphID(iter,
                         (TsOtGlyphID)TsOtArrayOfVal(h->u.f2.substitute,
                                                     covIndex,
                                                     TsOtSizeOf(TsOtGlyphID)));
#ifdef TS_OT_DEBUG
        print_word(iter);
#endif
        break;
    default:
        break;
    }
    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGSUBSingle_done(TsOtGSUBSingle *h)
{
    TsOtCoverage_done(&h->coverage);
    switch (h->format)
    {
    case 1:
        break;
    case 2:
        TsOtDeleteArray(h->u.f2.substitute, TsOtGlyphID, h->u.f2.glyphCount);
        break;
    default:
        break;
    }
}
#endif

static TsUInt8 *
TsOtSequence_init(TsOtSequence *h, TsUInt8 *begin, TsUInt8 *b)
{
    if (b == NULL)
    {
        TS_MEMSET(h, 0, sizeof(*h));
        return NULL;
    }
    h->glyphCount = TS_COPYW(b);

    /* NOTE -- IMPORTANT -- versions of OpenType prior to 1.3 did not
        specify that "zero" was an illegal value here.  glyphCount equals
        "zero" was made "not allowed" in version 1.3 and beyond.
    */
    if (h->glyphCount == 0)
    {
        h->substitute = NULL;
    }
    else
    {
        h->substitute = TsOtNewArray(TsOtGlyphID, begin, b, h->glyphCount);
    }
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtSequence_done(TsOtSequence *h)
{
    if (h->substitute != NULL)
    {
        TsOtDeleteArray(h->substitute, TsOtGlyphID, h->glyphCount);
    }
}
#endif

static TsResult
TsOtSequence_apply(TsOtTableRef(TsOtSequence), TsOtWordBlockIter *iter)
{
#ifdef TS_OT_DEBUG
    TsUInt8 i;
#endif
    TsOtInitialize(TsOtSequence);

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Rule matched:  %d  -->  ",iter->currGID));
    if(h->glyphCount == 0)
    {
        TS_OT_TRACE(("%d\n", TsGlyphID_NOP));
    }
    else if(h->glyphCount > 0)
    {
        for(i=0; i<h->glyphCount-1; i++)
        {
            TS_OT_TRACE(("%d, ",(TsOtGlyphID)TsOtArrayOfVal(h->substitute, i, TsOtSizeOf(TsOtGlyphID))));
        }
        TS_OT_TRACE(("%d\n",(TsOtGlyphID)TsOtArrayOfVal(h->substitute, i, TsOtSizeOf(TsOtGlyphID))));
    }
#endif

    /* NOTE -- IMPORTANT -- versions of OpenType prior to 1.3 did not
        specify that "zero" was an illegal value here.  glyphCount equals
        "zero" was made "not allowed" in version 1.3 and beyond.
    */
    if (h->glyphCount == 0)
    {
        TsOtWordBlockIter_setGlyphID(iter, TsGlyphID_NOP);
        return(TS_OK);
    }
    /* NOTE -- IMPORTANT -- above code is to catch pre-1.3 "zero" case */

    TsOtWordBlockIter_setGlyphID(iter,
                         (TsOtGlyphID)TsOtArrayOfVal(h->substitute, 0,
                                                     TsOtSizeOf(TsOtGlyphID)));
    if (h->glyphCount > 1)
    {
        TsOtWordBlockIter_append(iter, (TsUInt16)(h->glyphCount - 1),
                                 TsOtArrayOfRef(h->substitute, 1,
                                                TsOtSizeOf(TsOtGlyphID)));
    }
#ifdef TS_OT_DEBUG
    print_word(iter);
#endif
    return(TS_OK);
}

static TsUInt8 *
TsOtGSUBMultiple_init(TsOtGSUBMultiple *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;
    begin = b;
    h->format = TS_COPYW(b);
    coverage = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, coverage);
    h->sequenceCount = TS_COPYW(b);
    h->sequence = TsOtNewOffsetArray(TsOtSequence, begin, b, h->sequenceCount);
    return(b);
}

static TsOtSubTableResult
TsOtGSUBMultiple_apply(TsOtTableRef(TsOtGSUBMultiple),
                       TsOtWordBlockIter *iter, TsOtTable(TsOtLookupList) *llist)
{
    TsUInt16 covIndex;
    TsOtGlyphID gid;

    TsOtBeInitialize(TsOtGSUBMultiple);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */
    gid = TsOtWordBlockIter_getGlyphID(iter);

    if (!TsOtCoverage_contains(TsOtOffsetSRef(h->coverage), gid, &covIndex))
    {
        return(TsOtSTR_NOMATCH);
    }
    TsOtSequence_apply(TsOtOffsetPRef(h->sequence, covIndex), iter);

    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGSUBMultiple_done(TsOtGSUBMultiple *h)
{
    TsOtCoverage_done(&h->coverage);
    TsOtDeleteArray(h->sequence, TsOtSequence, h->sequenceCount);
}
#endif

static TsUInt8 *
TsOtAlternateSet_init(TsOtAlternateSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->glyphCount = TS_COPYW(b);
    h->alternate = TsOtNewArray(TsOtGlyphID, begin, b, h->glyphCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtAlternateSet_done(TsOtAlternateSet *h)
{
    if (h->alternate != NULL)
    {
        TsOtDeleteArray(h->alternate, TsOtGlyphID, h->glyphCount);
    }
}
#endif

static TsResult
TsOtAlternateSet_apply(TsOtTableRef(TsOtAlternateSet),
                       TsOtWordBlockIter *iter,
                       TsIndex desiredIndex)
{
    TsOtInitialize(TsOtAlternateSet);

    if (desiredIndex < h->glyphCount)
    {
#ifdef TS_OT_DEBUG
        if(iter->tabCount == 0)
            print_word(iter);
        print_tabs(iter->tabCount);
        TS_OT_TRACE(("Rule matched:  %d  -->  %d\n", iter->currGID, (TsOtGlyphID)TsOtArrayOfVal(h->alternate, desiredIndex, TsOtSizeOf(TsOtGlyphID))));
#endif
        TsOtWordBlockIter_setGlyphID(iter,
                         (TsOtGlyphID)TsOtArrayOfVal(h->alternate,
                                                     desiredIndex,
                                                     TsOtSizeOf(TsOtGlyphID)));
#ifdef TS_OT_DEBUG
        print_word(iter);
#endif
        return(TS_OK);
    }
    else
    {
        return(TS_ERR);
    }
}

static TsUInt8 *
TsOtGSUBAlternate_init(TsOtGSUBAlternate *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;
    begin = b;
    h->format = TS_COPYW(b);
    coverage = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, coverage);
    h->alternateSetCount = TS_COPYW(b);
    h->alternateSet = TsOtNewOffsetArray(TsOtAlternateSet,
                                         begin, b, h->alternateSetCount);
    return(b);
}

static TsOtSubTableResult
TsOtGSUBAlternate_apply(TsOtTableRef(TsOtGSUBAlternate),
                        TsOtWordBlockIter *iter,
                        TsOtTable(TsOtLookupList) *llist)
{
    TsUInt16 covIndex;
    TsOtGlyphID gid;

    TsOtBeInitialize(TsOtGSUBAlternate);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */
    gid = TsOtWordBlockIter_getGlyphID(iter);

#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("TsOtGSUBAlternate_apply (gid %5d)\n", gid));
#endif

    if (!TsOtCoverage_contains(TsOtOffsetSRef(h->coverage), gid, &covIndex))
    {
        return(TsOtSTR_NOMATCH);
    }
    TsOtAlternateSet_apply(TsOtOffsetPRef(h->alternateSet, covIndex), iter, 0);

    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGSUBAlternate_done(TsOtGSUBAlternate *h)
{
    TsOtCoverage_done(&h->coverage);
    TsOtDeleteArray(h->alternateSet, TsOtAlternateSet, h->alternateSetCount);
}
#endif

static TsUInt8 *
TsOtLigature_init(TsOtLigature *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->ligGlyph = TS_COPYW(b);
    h->compCount = TS_COPYW(b);
    h->component = TsOtNewArray(TsOtGlyphID, begin, b, (h->compCount - 1));
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLigature_done(TsOtLigature *h)
{
    TsOtDeleteArray(h->component, TsOtGlyphID, (h->compCount - 1));
}
#endif

static TsBool
TsOtLigature_match(TsOtTableRef(TsOtLigature), TsOtWordBlockIter *iter)
{
    TsOtWordBlockIterState saveState;
    TsBool retVal;

    TsOtInitialize(TsOtLigature);

    saveState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_matchNext(iter, h->component,
                                         (TsUInt16)(h->compCount - 1));

    TsOtWordBlockIter_setState(iter, saveState);

    return(retVal);
}

static void
TsOtLigature_substitute(TsOtTableRef(TsOtLigature), TsOtWordBlockIter *iter)
{
#define TSOTLIGATURE_NUMSTACKPOINTS 2
    TsIndex i;
    TsPoint *points, stackpoints[TSOTLIGATURE_NUMSTACKPOINTS], *p, *q;
    TsInt32 numPoints;
    TsOtWordBlockIterState state;
    TsMemMgr *memMgr;

    TsOtInitialize(TsOtLigature);

    memMgr = NULL;

    points = NULL;

    numPoints = 0;

    state = TsOtWordBlockIter_getState(iter);

    if (iter->gdef != NULL)
    {
        TsUInt16 capPoints;

        numPoints = TsOtGDEFHeader_getLigCaretPoints(iter->gdef,
                                                     h->ligGlyph,
                                                     &iter->scaledFont,
                                                     0, NULL);

        if (numPoints != 0)
        {
            numPoints = -numPoints;

            if (numPoints > TSOTLIGATURE_NUMSTACKPOINTS)
            {
                TS_SET_MEMSTR(memMgr, "TsOtLigature_substitute");
                points = TsMemMgr_malloc(memMgr, sizeof(TsPoint) * numPoints);
                TS_CLEAR_MEMSTR(memMgr);
                if (points == NULL)
                {
                    TS_OT_ERROR(("Could not allocate numPoints!\n"));
                    numPoints = 0;
                }
                capPoints = (TsUInt16)numPoints;
            }
            else
            {
                points = stackpoints;
                capPoints = TSOTLIGATURE_NUMSTACKPOINTS;
            }
            if (points != NULL)
            {
                numPoints = TsOtGDEFHeader_getLigCaretPoints(iter->gdef,
                                                             h->ligGlyph,
                                                             &iter->scaledFont,
                                                             capPoints, points);
            }
            if ((numPoints < 0) || (numPoints > capPoints))
            {
                TS_OT_ERROR(("GSUB ligature: invalid numPoints!\n"));
                numPoints = 0;
            }
            else if (numPoints != (h->compCount - 1))
            {
                TS_OT_ERROR(("GSUB ligature: numPoints != (h->compCount - 1)!\n"));
            }
        }
    }

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Rule matched:  "));
    for(i=0; i < h->compCount;i++)
    {
        TS_OT_TRACE(("%d",TsOtWordBlock_getGlyphID(iter->word,iter->index+i)));
        if(i<h->compCount-1)
        {
            TS_OT_TRACE((", "));
        }
        else
        {
            TS_OT_TRACE(("  ->  "));
        }
    }
    TS_OT_TRACE(("%d\n",h->ligGlyph));
#endif /* TS_OT_DEBUG */

    TsOtWordBlockIter_setGlyphID(iter, h->ligGlyph);

    if((points != NULL) && (numPoints!=0))
    {
        q = points + (numPoints-1);

        for (p = points, i = 1; i < h->compCount; i++)
        {
            TsOtWordBlockIter_next(iter);
            TsOtWordBlockIter_setGlyphID(iter, TsGlyphID_NOP);

            if (numPoints != 0)
            {
                TsOtWordBlockIterState newState;

                newState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setLigaCaret(iter, state.i - newState.i);

                TsOtWordBlockIter_setCaret(iter, p++, q--);
            }
        }
    }
    else
    {
        for (i = 1; i < h->compCount; i++)
        {
            TsOtWordBlockIter_next(iter);
            TsOtWordBlockIter_setGlyphID(iter, TsGlyphID_NOP);
        }
    }
#ifdef TS_OT_DEBUG
    print_word(iter);
#endif
    if ((points != NULL) && (points != stackpoints))
    {
        TS_SET_MEMSTR(memMgr, "TsOtLigature_substitute");
        TsMemMgr_free(memMgr, points);
        TS_CLEAR_MEMSTR(memMgr);
    }
}

static TsUInt8 *
TsOtLigatureSet_init(TsOtLigatureSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->ligatureCount = TS_COPYW(b);
    h->ligature = TsOtNewOffsetArray(TsOtLigature, begin, b, h->ligatureCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLigatureSet_done(TsOtLigatureSet *h)
{
    TsOtDeleteArray(h->ligature, TsOtLigature, h->ligatureCount);
}
#endif

static TsOtTable(TsOtLigature) *
TsOtLigatureSet_getLigature(TsOtTableRef(TsOtLigatureSet),
                            TsOtWordBlockIter *iter)
{
    TsIndex i;

    TsOtBeInitialize(TsOtLigatureSet);

    for (i = 0; i < h->ligatureCount; i++)
    {
        if (TsOtLigature_match(TsOtOffsetPRef(h->ligature, i), iter))
        {
            return(TsOtOffsetPRef(h->ligature, i));
        }
    }
    return(NULL);
}

static TsUInt8 *
TsOtGSUBLigature_init(TsOtGSUBLigature *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;
    begin = b;
    h->format = TS_COPYW(b);
    coverage = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, coverage);
    h->ligSetCount = TS_COPYW(b);
    h->ligatureSet = TsOtNewOffsetArray(TsOtLigatureSet, begin, b, h->ligSetCount);
    return(b);
}

static TsOtSubTableResult
TsOtGSUBLigature_apply(TsOtTableRef(TsOtGSUBLigature),
                       TsOtWordBlockIter *iter, TsOtTable(TsOtLookupList) *llist)
{
    TsUInt16 covIndex;
    TsOtGlyphID gid;
    TsOtTable(TsOtLigature) *lig;

    TsOtBeInitialize(TsOtGSUBLigature);

    TS_UNUSED_PARAMETER(llist);  /* silence warning */

    gid = TsOtWordBlockIter_getGlyphID(iter);


#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("TsOtGSUBLigature_apply (gid %5d)\n", gid));
#endif


    if (!TsOtCoverage_contains(TsOtOffsetSRef(h->coverage), gid, &covIndex))
    {
        return(TsOtSTR_NOMATCH);
    }
    lig = TsOtLigatureSet_getLigature(TsOtOffsetPRef(h->ligatureSet, covIndex),
                                      iter);
    if (lig != NULL)
    {
        TsOtLigature_substitute(lig, iter);

        return(TsOtSTR_LOCATED);
    }
    else
    {
#ifdef TS_OT_DEBUG_VERBOSE
        TS_OT_TRACE(("\tno ligature\n"));
#endif

        return(TsOtSTR_NOMATCH);
    }
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGSUBLigature_done(TsOtGSUBLigature *h)
{
    TsOtCoverage_done(&h->coverage);
    TsOtDeleteArray(h->ligatureSet, TsOtLigatureSet, h->ligSetCount);
}
#endif

static TsUInt8 *
TsOtSubstLookupRecord_init(TsOtSubstLookupRecord *h,
                           TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
    h->sequenceIndex = TS_COPYW(b);
    h->lookupToApply = TS_COPYW(b);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtSubstLookupRecord_done(TsOtSubstLookupRecord *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
}
#endif

static TsResult
TsOtSubstLookupRecord_apply(TsOtTableRef(TsOtSubstLookupRecord),
                            TsOtWordBlockIter *iter,
                            TsOtTable(TsOtLookupList) *llist)
{
    TsOtTable(TsOtLookup) *lookup;
    TsOtWordBlockIterState saveState;
    TsIndex i;
    TsUInt16 saveFlags;
    TsResult res;
#ifndef OT_MALLOC_TABLE_MODEL
    TsOtSubTableDesc gsubSTDmap[9];
#endif

#ifdef TS_OT_DEBUG
    TS_CONST TsChar *lookupTypeNames[] = { "Single Substitution", "Multiple Substitution", "Alternate Substitution", "Ligature Substitution", "Context Substitution", "Chaining Substitution", "Extension Substitution", "Reverse Substitution" };
#endif

    TsOtInitialize(TsOtSubstLookupRecord);

#ifdef TS_OT_DEBUG_VERBOSE
    TS_OT_TRACE(("SubstLookupRecord_apply\n"));
#endif

#ifdef TS_OT_DEBUG
    iter->tabCount++;
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Applying lookup %d at glyph %d\n",h->lookupToApply,h->sequenceIndex));
#endif

    lookup = TsOtLookupList_get(llist, h->lookupToApply);
    if (lookup == NULL) return(TS_ERR);

    saveState = TsOtWordBlockIter_getState(iter);
    for (i = 0; i < h->sequenceIndex; i++)
    {
        TsOtWordBlockIter_next(iter);
    }

    saveFlags = TsOtWordBlockIter_getFlags(iter);
    TsOtWordBlockIter_setFlags(iter, TsOtLookup_flags(lookup));

#ifdef TS_OT_DEBUG

    print_tabs(iter->tabCount);
    if(TsOtLookup_type(lookup) == 7)
    {
        TS_OT_TRACE(("Lookup %d (%s) ", h->lookupToApply, lookupTypeNames[TsOtLookup_type(lookup)-1]));
    }
    else
    {
        TS_OT_TRACE(("Lookup %d (%s) entry\n", h->lookupToApply, lookupTypeNames[TsOtLookup_type(lookup)-1]));
    }

#endif

    res = TsOtLookup_apply(lookup, iter, llist
                           TsOtOptArg(TsOtGSUB_initGSUBstdMap(gsubSTDmap)));

#ifdef TS_OT_DEBUG
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Lookup %d exit\n", h->lookupToApply));
    iter->tabCount--;
#endif

    TsOtWordBlockIter_setState(iter, saveState);
    TsOtWordBlockIter_setFlags(iter, saveFlags);

    return(res);
}

static TsUInt8 *
TsOtSubRule_init(TsOtSubRule *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->glyphCount = TS_COPYW(b);
    h->substCount = TS_COPYW(b);
    h->input = TsOtNewArray(TsOtGlyphID, begin, b, (h->glyphCount - 1));
    h->substLookupRecord = TsOtNewArray(TsOtSubstLookupRecord,
                                        begin, b, h->substCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtSubRule_done(TsOtSubRule *h)
{
    TsOtDeleteArray(h->input, TsOtGlyphID, (h->glyphCount - 1));
    TsOtDeleteArray(h->substLookupRecord, TsOtSubstLookupRecord,
                    h->substCount);
}
#endif

static TsBool
TsOtSubRule_match(TsOtTableRef(TsOtSubRule), TsOtWordBlockIter *iter)
{
    TsOtInitialize(TsOtSubRule);

    return(TsOtWordBlockIter_matchNext(iter, h->input,
                                       (TsUInt16)(h->glyphCount - 1)));
}

static void
TsOtSubRule_substitute(TsOtTableRef(TsOtSubRule), TsOtWordBlockIter *iter,
                       TsOtTable(TsOtLookupList) *llist)
{
    TsIndex i;

    TsOtInitialize(TsOtSubRule);

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Rule matched: (glyph-based) LookupCount: %d Context: %d",h->substCount, iter->currGID));
    for(i=0; i < h->glyphCount-1; i++)
    {
        TS_OT_TRACE((", %d",TsOtArrayOfVal(h->input, i, TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_TRACE(("\n"));
#endif

    for (i = 0; i < h->substCount; i++)
    {
        TsOtSubstLookupRecord_apply(
                             TsOtArrayOfRef(h->substLookupRecord, i,
                                            TsOtSizeOf(TsOtSubstLookupRecord)),
                                    iter, llist);
    }
}

static TsUInt8 *
TsOtSubRuleSet_init(TsOtSubRuleSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->subRuleCount = TS_COPYW(b);
    h->subRule = TsOtNewOffsetArray(TsOtSubRule, begin, b, h->subRuleCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtSubRuleSet_done(TsOtSubRuleSet *h)
{
    TsOtDeleteArray(h->subRule, TsOtSubRule, h->subRuleCount);
}
#endif

static TsOtTable(TsOtSubRule) *
TsOtSubRuleSet_getSubRule(TsOtTableRef(TsOtSubRuleSet),
                          TsOtWordBlockIter *iter)
{
    TsIndex i;
    TsOtWordBlockIterState saveState;

    TsOtBeInitialize(TsOtSubRuleSet);

    saveState = TsOtWordBlockIter_getState(iter);

    for (i = 0; i < h->subRuleCount; i++)
    {
        if (TsOtSubRule_match(TsOtOffsetPRef(h->subRule, i), iter))
        {
            return(TsOtOffsetPRef(h->subRule, i));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    return(NULL);
}

static TsUInt8 *
TsOtSubClassRule_init(TsOtSubClassRule *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->glyphCount = TS_COPYW(b);
    h->substCount = TS_COPYW(b);
    h->theClass = TsOtNewArray(TsUInt16, begin, b, (h->glyphCount - 1));
    h->substLookupRecord = TsOtNewArray(TsOtSubstLookupRecord,
                                      begin, b, h->substCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtSubClassRule_done(TsOtSubClassRule *h)
{
    TsOtDeleteArray(h->theClass, TsUInt16, (h->glyphCount - 1));
    TsOtDeleteArray(h->substLookupRecord, TsOtSubstLookupRecord,
                    h->substCount);
}
#endif

static TsBool
TsOtSubClassRule_match(TsOtTableRef(TsOtSubClassRule),
                       TsOtTable(TsOtClassDef) *classDef,
                       TsOtWordBlockIter *iter)
{
    TsOtInitialize(TsOtSubClassRule);

    return(TsOtWordBlockIter_classMatchNext(iter, h->theClass,
                                            (TsUInt16)(h->glyphCount - 1),
                                            classDef));
}

static void
TsOtSubClassRule_substitute(TsOtTableRef(TsOtSubClassRule),
                            TsOtWordBlockIter *iter,
                            TsOtTable(TsOtLookupList) *llist)
{
    TsIndex i;
#ifdef TS_OT_DEBUG
            TsOtWordBlockIterState saveState;
#endif
    TsOtInitialize(TsOtSubClassRule);
#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    saveState = TsOtWordBlockIter_getState(iter);
    TS_OT_TRACE(("Rule matched: (class-based) LookupCount: %d Context:  c%d(g%d)",h->substCount, iter->theClass, iter->currGID));
    for(i=0; i<h->glyphCount-1; i++)
    {
        TsOtWordBlockIter_next(iter);
        TS_OT_TRACE((", c%d(g%d)",TsOtArrayOfVal(h->theClass, i, TsOtSizeOf(TsUInt16)),iter->currGID));
    }
    TsOtWordBlockIter_setState(iter, saveState);
    TS_OT_TRACE(("\n"));
#endif

    for (i = 0; i < h->substCount; i++)
    {
        TsOtSubstLookupRecord_apply(
                             TsOtArrayOfRef(h->substLookupRecord, i,
                                            TsOtSizeOf(TsOtSubstLookupRecord)),
                                    iter, llist);
    }
}

static TsUInt8 *
TsOtSubClassSet_init(TsOtSubClassSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->subClassRuleCnt = TS_COPYW(b);
    h->subClassRule = TsOtNewOffsetArray(TsOtSubClassRule,
                                       begin, b, h->subClassRuleCnt);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtSubClassSet_done(TsOtSubClassSet *h)
{
    TsOtDeleteArray(h->subClassRule, TsOtSubClassRule, h->subClassRuleCnt);
}
#endif

static TsOtTable(TsOtSubClassRule) *
TsOtSubClassSet_getSubClassRule(TsOtTableRef(TsOtSubClassSet),
                                TsOtTable(TsOtClassDef) *classDef,
                                TsOtWordBlockIter *iter)
{
    TsIndex i;
    TsOtWordBlockIterState saveState;

    TsOtBeInitialize(TsOtSubClassSet);

    saveState = TsOtWordBlockIter_getState(iter);

    for (i = 0; i < h->subClassRuleCnt; i++)
    {
        if (TsOtSubClassRule_match(TsOtOffsetPRef(h->subClassRule, i),
                                   classDef, iter))
        {
            return(TsOtOffsetPRef(h->subClassRule, i));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    return(NULL);
}

static TsUInt8 *
TsOtGSUBContext_init(TsOtGSUBContext *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;
    TsOtOffset classDef;
    begin = b;
    h->format = TS_COPYW(b);
    switch (h->format)
    {
    case 1:
        coverage = TS_COPYW(b);
        TsOtOffsetObject(TsOtCoverage, h->u.f1.coverage, begin, coverage);
        h->u.f1.subRuleSetCount = TS_COPYW(b);
        h->u.f1.subRuleSet = TsOtNewOffsetArray(TsOtSubRuleSet,
                                            begin, b, h->u.f1.subRuleSetCount);
        break;
    case 2:
        coverage = TS_COPYW(b);
        TsOtOffsetObject(TsOtCoverage, h->u.f2.coverage, begin, coverage);
        classDef = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.classDef, begin, classDef);
        h->u.f2.subClassSetCnt = TS_COPYW(b);
        h->u.f2.subClassSet = TsOtNewOffsetVector(TsOtSubClassSet, begin, b,
                                                  h->u.f2.subClassSetCnt);
        break;
    case 3:
        h->u.f3.glyphCount = TS_COPYW(b);
        h->u.f3.substCount = TS_COPYW(b);
        h->u.f3.coverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                          h->u.f3.glyphCount);
        h->u.f3.substLookupRecord = TsOtNewArray(TsOtSubstLookupRecord,
                                                 begin, b,
                                                 h->u.f3.substCount);
        break;
    default:
        TS_OT_MALFORMED_TABLE("TsOtGSUBContex_init", "Unknown context format");
        break;
    }
    return(b);
}

static TsOtSubTableResult
TsOtGSUBContext_apply(TsOtTableRef(TsOtGSUBContext),
                      TsOtWordBlockIter *iter,
                      TsOtTable(TsOtLookupList) *llist)
{
    TsOtBeInitialize(TsOtGSUBContext);

    switch (h->format)
    {
    case 1:
        {
            TsUInt16 covIndex;
            TsOtGlyphID gid;
            TsOtTable(TsOtSubRule) *sr;
            TsOtWordBlockIterState saveState;

            gid = TsOtWordBlockIter_getGlyphID(iter);

#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGSUBContext_apply fmt 1 (gid %5d)\n", gid));
#endif

            if (!TsOtCoverage_contains(TsOtOffsetSRef(h->u.f1.coverage),
                                       gid, &covIndex))
            {
                return(TsOtSTR_NOMATCH);
            }
            saveState = TsOtWordBlockIter_getState(iter);

            sr = TsOtSubRuleSet_getSubRule(TsOtOffsetPRef(h->u.f1.subRuleSet,
                                                          covIndex),
                                           iter);
            if (sr != NULL)
            {
                TsOtWordBlockIterState nextState;
                TsLength len;

                len = TsOtWordBlockIter_length(iter);

                nextState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setState(iter, saveState);

                TsOtSubRule_substitute(sr, iter, llist);

                nextState.i += (TsOtWordBlockIter_length(iter) - len);

                TsOtWordBlockIter_setState(iter, nextState);
            }
            else
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no subRule\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
        }
        break;
    case 2:
        {
            TsUInt16 covIndex;
            TsOtGlyphID gid;
            TsUInt16 theClass;
            TsOtTable(TsOtSubClassRule) *sr;
            TsOtWordBlockIterState saveState;

            gid = TsOtWordBlockIter_getGlyphID(iter);

#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGSUBContext_apply fmt 2 (gid %5d)\n", gid));
#endif

            if (!TsOtCoverage_contains(TsOtOffsetSRef(h->u.f2.coverage),
                                       gid, &covIndex))
            {
                return(TsOtSTR_NOMATCH);
            }
            theClass = TsOtClassDef_get(TsOtOffsetSRef(h->u.f2.classDef), gid);

            if (TsOtOffsetMVal(h->u.f2.subClassSet, theClass) == 0)
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no subClassSet\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
            saveState = TsOtWordBlockIter_getState(iter);

            sr = TsOtSubClassSet_getSubClassRule(
                                 TsOtOffsetMRef(h->u.f2.subClassSet, theClass),
                                              TsOtOffsetSRef(h->u.f2.classDef),
                                                 iter);
            if (sr != NULL)
            {
                TsOtWordBlockIterState nextState;
                TsLength len;

                len = TsOtWordBlockIter_length(iter);

                nextState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setState(iter, saveState);

#ifdef TS_OT_DEBUG
                iter->theClass = theClass;
#endif

                TsOtSubClassRule_substitute(sr, iter, llist);

                nextState.i += (TsOtWordBlockIter_length(iter) - len);

                TsOtWordBlockIter_setState(iter, nextState);
            }
            else
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no subClassRule\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
        }
        break;
    case 3:
        {
            TsOtWordBlockIterState saveState;
#ifdef TS_OT_DEBUG
            TsOtWordBlockIterState saveState2;
#endif
            TsIndex i;
            TsBool isAnext;

#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGSUBContext_apply fmt 3\n"));
#endif

            saveState = TsOtWordBlockIter_getState(iter);
            isAnext = TRUE;
            for (i = 0; i < h->u.f3.glyphCount; i++)
            {
                TsOtGlyphID  gid;
                TsUInt16 covInd;
                gid = TsOtWordBlockIter_getGlyphID(iter);
                if (!isAnext ||
                    !TsOtCoverage_contains(TsOtOffsetPRef(h->u.f3.coverage, i),
                                           gid, &covInd))
                {
                    TsOtWordBlockIter_setState(iter, saveState);
                    return(TsOtSTR_NOMATCH);
                }
                isAnext = TsOtWordBlockIter_next(iter);
            }
            TsOtWordBlockIter_setState(iter, saveState);

#ifdef TS_OT_DEBUG
            if(iter->tabCount == 0)
                print_word(iter);
            print_tabs(iter->tabCount);

            saveState2 = TsOtWordBlockIter_getState(iter);
            TS_OT_TRACE(("Rule matched: (coverage-based) LookupCount: %d Context: %d",h->u.f3.substCount, iter->currGID));
            if(h->u.f3.glyphCount > 1)
            {
                for(i=1; i<h->u.f3.glyphCount; i++)
                {
                    TsOtWordBlockIter_next(iter);
                    TS_OT_TRACE((", %d",iter->currGID));
                }
            }
            TS_OT_TRACE(("\n"));
            TsOtWordBlockIter_setState(iter, saveState2);
#endif
            for (i = 0; i < h->u.f3.substCount; i++)
            {
                TsOtSubstLookupRecord_apply(
                             TsOtArrayOfRef(h->u.f3.substLookupRecord,
                                            i,
                                            TsOtSizeOf(TsOtSubstLookupRecord)),
                                            iter, llist);
            }
#ifdef TS_OT_DEBUG
            print_word(iter);
#endif
        }
        break;
    default:
        TS_MEMSET(&h->u, 0,
                  sizeof(TsOtGSUBContext) - offsetof(TsOtGSUBContext, u));
        break;
    }
    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGSUBContext_done(TsOtGSUBContext *h)
{
    switch (h->format)
    {
    case 1:
        TsOtCoverage_done(&h->u.f1.coverage);
        TsOtDeleteArray(h->u.f1.subRuleSet, TsOtSubRuleSet,
                        h->u.f1.subRuleSetCount);
        break;
    case 2:
        TsOtCoverage_done(&h->u.f2.coverage);
        TsOtClassDef_done(&h->u.f2.classDef);
        TsOtDeleteVector(h->u.f2.subClassSet, TsOtSubClassSet,
                         h->u.f2.subClassSetCnt);
        break;
    case 3:
        TsOtDeleteArray(h->u.f3.coverage, TsOtCoverage,
                        h->u.f3.glyphCount);
        TsOtDeleteArray(h->u.f3.substLookupRecord, TsOtSubstLookupRecord,
                        h->u.f3.substCount);
        break;
    default:
        break;
    }
}
#endif

static TsUInt8 *
TsOtChainSubRule_init(TsOtChainSubRule *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->backtrackGlyphCount = TS_COPYW(b);
    h->backtrack = TsOtNewArray(TsOtGlyphID, begin, b, h->backtrackGlyphCount);
    h->inputGlyphCount = TS_COPYW(b);
    h->input = TsOtNewArray(TsOtGlyphID, begin, b, (h->inputGlyphCount - 1));
    h->lookaheadGlyphCount = TS_COPYW(b);
    h->lookAhead = TsOtNewArray(TsOtGlyphID, begin, b, h->lookaheadGlyphCount);
    h->substCount = TS_COPYW(b);
    h->substLookupRecord = TsOtNewArray(TsOtSubstLookupRecord, begin,
                                        b, h->substCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtChainSubRule_done(TsOtChainSubRule *h)
{
    TsOtDeleteArray(h->backtrack, TsOtGlyphID, h->backtrackGlyphCount);
    TsOtDeleteArray(h->input, TsOtGlyphID, (h->inputGlyphCount - 1));
    TsOtDeleteArray(h->lookAhead, TsOtGlyphID, h->lookaheadGlyphCount);
    TsOtDeleteArray(h->substLookupRecord, TsOtSubstLookupRecord,
                    h->substCount);
}
#endif

static TsBool
TsOtChainSubRule_match(TsOtTableRef(TsOtChainSubRule), TsOtWordBlockIter *iter)
{
    TsOtWordBlockIterState saveState, nextState;
    TsBool retVal;

    TsOtInitialize(TsOtChainSubRule);

    saveState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_matchNext(iter, h->input,
                                         (TsUInt16)(h->inputGlyphCount - 1));
    if (!retVal) return(FALSE);

    nextState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_matchNext(iter, h->lookAhead,
                                         (TsUInt16)(h->lookaheadGlyphCount));
    if (!retVal) return(FALSE);

    TsOtWordBlockIter_setState(iter, saveState);

    retVal = TsOtWordBlockIter_matchPrev(iter, h->backtrack,
                                         (TsUInt16)(h->backtrackGlyphCount));

    if (retVal) TsOtWordBlockIter_setState(iter, nextState);

    return(retVal);
}

static void
TsOtChainSubRule_substitute(TsOtTableRef(TsOtChainSubRule),
                            TsOtWordBlockIter *iter,
                            TsOtTable(TsOtLookupList) *llist)
{
    TsIndex i;

    TsOtInitialize(TsOtChainSubRule);

#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Rule matched: (glyph based) LookupCount : %d",h->substCount));
    if(h->backtrackGlyphCount > 0)
    {
        TS_OT_TRACE((" Back track: %d",TsOtArrayOfVal(h->backtrack, h->backtrackGlyphCount-1, TsOtSizeOf(TsOtGlyphID))));
        for(i = h->backtrackGlyphCount-2; i >= 0; i--)
        {
            TS_OT_TRACE((", %d",TsOtArrayOfVal(h->backtrack, i, TsOtSizeOf(TsOtGlyphID))));
        }
    }
    if(h->inputGlyphCount > 0)
    {
        TS_OT_TRACE((" Input: %d",iter->currGID));
        for(i = 0; i < h->inputGlyphCount-1; i++)
        {
            TS_OT_TRACE((", %d",TsOtArrayOfVal(h->input, i, TsOtSizeOf(TsOtGlyphID))));
        }
    }
    if(h->lookaheadGlyphCount > 0)
    {
        TS_OT_TRACE((" Look ahead: %d",TsOtArrayOfVal(h->lookAhead, 0, TsOtSizeOf(TsOtGlyphID))));
        for(i = 1; i < h->lookaheadGlyphCount; i++)
        {
            TS_OT_TRACE((", %d",TsOtArrayOfVal(h->lookAhead, i, TsOtSizeOf(TsOtGlyphID))));
        }
    }
    TS_OT_TRACE(("\n"));
#endif

    for (i = 0; i < h->substCount; i++)
    {
        TsOtSubstLookupRecord_apply(
                             TsOtArrayOfRef(h->substLookupRecord, i,
                                            TsOtSizeOf(TsOtSubstLookupRecord)),
                                    iter, llist);
    }
}

static TsUInt8 *
TsOtChainSubRuleSet_init(TsOtChainSubRuleSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->chainSubRuleCount = TS_COPYW(b);
    h->chainSubRule = TsOtNewOffsetArray(TsOtChainSubRule, begin, b,
                                         h->chainSubRuleCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtChainSubRuleSet_done(TsOtChainSubRuleSet *h)
{
    TsOtDeleteArray(h->chainSubRule, TsOtChainSubRule,
                    h->chainSubRuleCount);
}
#endif

static TsOtTable(TsOtChainSubRule) *
TsOtChainSubRuleSet_getChainSubRule(TsOtTableRef(TsOtChainSubRuleSet),
                                    TsOtWordBlockIter *iter)
{
    TsIndex i;
    TsOtWordBlockIterState saveState;

    TsOtBeInitialize(TsOtChainSubRuleSet);

    saveState = TsOtWordBlockIter_getState(iter);

    for (i = 0; i < h->chainSubRuleCount; i++)
    {
        if (TsOtChainSubRule_match(TsOtOffsetPRef(h->chainSubRule, i), iter))
        {
            return(TsOtOffsetPRef(h->chainSubRule, i));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    return(NULL);
}

static TsUInt8 *
TsOtChainSubClassRule_init(TsOtChainSubClassRule *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->backtrackGlyphCount = TS_COPYW(b);
    h->backtrack = TsOtNewArray(TsUInt16, begin, b, h->backtrackGlyphCount);
    h->inputGlyphCount = TS_COPYW(b);
    h->input = TsOtNewArray(TsUInt16, begin, b, (h->inputGlyphCount - 1));
    h->lookaheadGlyphCount = TS_COPYW(b);
    h->lookAhead = TsOtNewArray(TsUInt16, begin, b, h->lookaheadGlyphCount);
    h->substCount = TS_COPYW(b);
    h->substLookupRecord = TsOtNewArray(TsOtSubstLookupRecord, begin,
                                      b, h->substCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtChainSubClassRule_done(TsOtChainSubClassRule *h)
{
    TsOtDeleteArray(h->backtrack, TsUInt16, h->backtrackGlyphCount);
    TsOtDeleteArray(h->input, TsUInt16, (h->inputGlyphCount - 1));
    TsOtDeleteArray(h->lookAhead, TsUInt16, h->lookaheadGlyphCount);
    TsOtDeleteArray(h->substLookupRecord, TsOtSubstLookupRecord,
                    h->substCount);
}
#endif

static TsBool
TsOtChainSubClassRule_match(TsOtTableRef(TsOtChainSubClassRule),
                            TsOtTable(TsOtClassDef) *backtrackClassDef,
                            TsOtTable(TsOtClassDef) *inputClassDef,
                            TsOtTable(TsOtClassDef) *lookaheadClassDef,
                            TsOtWordBlockIter *iter)
{
    TsOtWordBlockIterState saveState, nextState;
    TsBool retVal;

    TsOtInitialize(TsOtChainSubClassRule);

    saveState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_classMatchNext(iter, h->input,
                                              (TsUInt16)(h->inputGlyphCount - 1),
                                              inputClassDef);
    if (!retVal) return(FALSE);

    nextState = TsOtWordBlockIter_getState(iter);

    retVal = TsOtWordBlockIter_classMatchNext(iter, h->lookAhead,
                                              (TsUInt16)(h->lookaheadGlyphCount),
                                              lookaheadClassDef);
    if (!retVal) return(FALSE);

    TsOtWordBlockIter_setState(iter, saveState);

    retVal = TsOtWordBlockIter_classMatchPrev(iter, h->backtrack,
                                              (TsUInt16)(h->backtrackGlyphCount),
                                              backtrackClassDef);

    if (retVal) TsOtWordBlockIter_setState(iter, nextState);

    return(retVal);
}

static void
TsOtChainSubClassRule_substitute(TsOtTableRef(TsOtChainSubClassRule),
                                 TsOtWordBlockIter *iter,
                                 TsOtTable(TsOtLookupList) *llist)
{
    TsIndex i;
#ifdef TS_OT_DEBUG
    TsOtWordBlockIterState saveState;
#endif
    TsOtInitialize(TsOtChainSubClassRule);
#ifdef TS_OT_DEBUG
    if(iter->tabCount == 0)
        print_word(iter);
    print_tabs(iter->tabCount);
    TS_OT_TRACE(("Rule matched: (class based) LookupCount: %d",h->substCount));
    if(h->backtrackGlyphCount > 0)
    {
        TS_OT_TRACE((" Back track: c%d",TsOtArrayOfVal(h->backtrack, h->backtrackGlyphCount-1, TsOtSizeOf(TsOtGlyphID))));
        for(i = h->backtrackGlyphCount-2; i >= 0; i--)
        {
            TS_OT_TRACE((", c%d",TsOtArrayOfVal(h->backtrack, i, TsOtSizeOf(TsOtGlyphID))));
        }
    }
    if(h->inputGlyphCount >0)
    {
        saveState = TsOtWordBlockIter_getState(iter);
        TS_OT_TRACE((" Input: c%d(g%d)",iter->theClass, iter->currGID));
        for(i = 0; i < h->inputGlyphCount-1; i++)
        {
            TsOtWordBlockIter_next(iter);
            TS_OT_TRACE((", c%d(g%d)",TsOtArrayOfVal(h->input, i, TsOtSizeOf(TsOtGlyphID)),iter->currGID));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    if(h->lookaheadGlyphCount > 0)
    {
        TS_OT_TRACE((" Look ahead: c%d",TsOtArrayOfVal(h->lookAhead, 0, TsOtSizeOf(TsOtGlyphID))));
        for(i = 1; i < h->lookaheadGlyphCount; i++)
        {
            TS_OT_TRACE((", c%d",TsOtArrayOfVal(h->lookAhead, i, TsOtSizeOf(TsOtGlyphID))));
        }
    }
    TS_OT_TRACE(("\n"));
#endif

    for (i = 0; i < h->substCount; i++)
    {
        TsOtSubstLookupRecord_apply(
                             TsOtArrayOfRef(h->substLookupRecord, i,
                                            TsOtSizeOf(TsOtSubstLookupRecord)),
                                    iter, llist);
    }
}

static TsUInt8 *
TsOtChainSubClassSet_init(TsOtChainSubClassSet *h, TsUInt8 *begin, TsUInt8 *b)
{
    begin = b;
    h->chainSubClassRuleCnt = TS_COPYW(b);
    h->chainSubClassRule = TsOtNewOffsetArray(TsOtChainSubClassRule, begin,
                                            b, h->chainSubClassRuleCnt);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtChainSubClassSet_done(TsOtChainSubClassSet *h)
{
    TsOtDeleteArray(h->chainSubClassRule, TsOtChainSubClassRule,
                    h->chainSubClassRuleCnt);
}
#endif

static TsOtTable(TsOtChainSubClassRule) *
TsOtChainSubClassSet_getChainSubClassRule(TsOtTableRef(TsOtChainSubClassSet),
                                          TsOtTable(TsOtClassDef) *backtrackClassDef,
                                          TsOtTable(TsOtClassDef) *inputClassDef,
                                          TsOtTable(TsOtClassDef) *lookaheadClassDef,
                                          TsOtWordBlockIter *iter)
{
    TsIndex i;
    TsOtWordBlockIterState saveState;

    TsOtBeInitialize(TsOtChainSubClassSet);

    saveState = TsOtWordBlockIter_getState(iter);

    for (i = 0; i < h->chainSubClassRuleCnt; i++)
    {
        if (TsOtChainSubClassRule_match(TsOtOffsetPRef(h->chainSubClassRule,
                                                       i),
                                        backtrackClassDef,
                                        inputClassDef,
                                        lookaheadClassDef, iter))
        {
            return(TsOtOffsetPRef(h->chainSubClassRule, i));
        }
        TsOtWordBlockIter_setState(iter, saveState);
    }
    return(NULL);
}

static TsUInt8 *
TsOtGSUBChaining_init(TsOtGSUBChaining *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset offset;
    begin = b;
    h->format = TS_COPYW(b);
    switch (h->format)
    {
    case 1:
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtCoverage, h->u.f1.coverage, begin, offset);
        h->u.f1.chainSubRuleSetCount = TS_COPYW(b);
        h->u.f1.chainSubRuleSet = TsOtNewOffsetArray(TsOtChainSubRuleSet, begin, b,
                                                 h->u.f1.chainSubRuleSetCount);
        break;
    case 2:
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtCoverage, h->u.f2.coverage, begin, offset);
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.backtrackClassDef, begin, offset);
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.inputClassDef, begin, offset);
        offset = TS_COPYW(b);
        TsOtOffsetObject(TsOtClassDef, h->u.f2.lookaheadClassDef, begin, offset);
        h->u.f2.chainSubClassSetCnt = TS_COPYW(b);
        h->u.f2.chainSubClassSet = TsOtNewOffsetVector(TsOtChainSubClassSet,
                                                  begin, b,
                                                  h->u.f2.chainSubClassSetCnt);
        break;
    case 3:
        h->u.f3.backtrackGlyphCount = TS_COPYW(b);
        h->u.f3.backtrackCoverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                                   h->u.f3.backtrackGlyphCount);
        h->u.f3.inputGlyphCount = TS_COPYW(b);
        h->u.f3.inputCoverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                               h->u.f3.inputGlyphCount);
        h->u.f3.lookaheadGlyphCount = TS_COPYW(b);
        h->u.f3.lookaheadCoverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                                   h->u.f3.lookaheadGlyphCount);
        h->u.f3.substCount = TS_COPYW(b);
        h->u.f3.substLookupRecord = TsOtNewArray(TsOtSubstLookupRecord, begin, b,
                                             h->u.f3.substCount);
        break;
    default:
        break;
    }
    return(b);
}

static TsOtSubTableResult
TsOtGSUBChaining_apply(TsOtTableRef(TsOtGSUBChaining),
                       TsOtWordBlockIter *iter,
                       TsOtTable(TsOtLookupList) *llist)
{
    TsOtBeInitialize(TsOtGSUBChaining);

    switch (h->format)
    {
    case 1:
        {
            TsUInt16 covIndex;
            TsOtGlyphID gid;
            TsOtTable(TsOtChainSubRule) *sr;
            TsOtWordBlockIterState saveState;

            gid = TsOtWordBlockIter_getGlyphID(iter);

#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGSUBChaining_apply fmt 1 (gid %5d)\n", gid));
#endif

            if (!TsOtCoverage_contains(TsOtOffsetSRef(h->u.f1.coverage),
                                       gid, &covIndex))
            {
                return(TsOtSTR_NOMATCH);
            }
            saveState = TsOtWordBlockIter_getState(iter);

            sr = TsOtChainSubRuleSet_getChainSubRule(
                                        TsOtOffsetPRef(h->u.f1.chainSubRuleSet,
                                                       covIndex),
                                                     iter);
            if (sr != NULL)
            {
                TsOtWordBlockIterState nextState;
                TsLength len;

                len = TsOtWordBlockIter_length(iter);

                nextState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setState(iter, saveState);

                TsOtChainSubRule_substitute(sr, iter, llist);

                nextState.i += (TsOtWordBlockIter_length(iter) - len);

                TsOtWordBlockIter_setState(iter, nextState);
            }
            else
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no chainSubRule\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
        }
        break;
    case 2:
        {
            TsUInt16 covIndex;
            TsOtGlyphID gid;
            TsUInt16 theClass;
            TsOtTable(TsOtChainSubClassRule) *sr;
            TsOtWordBlockIterState saveState;

            gid = TsOtWordBlockIter_getGlyphID(iter);

#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGSUBChaining_apply fmt 2 (gid %5d)\n", gid));
#endif

            if (!TsOtCoverage_contains(TsOtOffsetSRef(h->u.f2.coverage),
                                       gid, &covIndex))
            {
                return(TsOtSTR_NOMATCH);
            }
            theClass = TsOtClassDef_get(TsOtOffsetSRef(h->u.f2.inputClassDef),
                                        gid);
            if (TsOtOffsetMVal(h->u.f2.chainSubClassSet, theClass) == 0)
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no chainSubClassSet\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
            saveState = TsOtWordBlockIter_getState(iter);

            sr = TsOtChainSubClassSet_getChainSubClassRule(
                            TsOtOffsetMRef(h->u.f2.chainSubClassSet, theClass),
                                     TsOtOffsetSRef(h->u.f2.backtrackClassDef),
                                     TsOtOffsetSRef(h->u.f2.inputClassDef),
                                     TsOtOffsetSRef(h->u.f2.lookaheadClassDef),
                                                           iter);
            if (sr != NULL)
            {
                TsOtWordBlockIterState nextState;
                TsLength len;

                len = TsOtWordBlockIter_length(iter);

                nextState = TsOtWordBlockIter_getState(iter);

                TsOtWordBlockIter_setState(iter, saveState);

#ifdef TS_OT_DEBUG
                iter->theClass = theClass;
#endif

                TsOtChainSubClassRule_substitute(sr, iter, llist);

                nextState.i += (TsOtWordBlockIter_length(iter) - len);

                TsOtWordBlockIter_setState(iter, nextState);
            }
            else
            {
#ifdef TS_OT_DEBUG_VERBOSE
                TS_OT_TRACE(("found gid %5d, but no chainSubClassRule\n", gid));
#endif
                return(TsOtSTR_NOMATCH);
            }
        }
        break;
    case 3:
        {
            TsOtWordBlockIterState saveState;
            TsIndex i;
            TsBool isAnext;
#ifdef TS_OT_DEBUG
            TsOtWordBlockIterState saveState_2;
#endif

#ifdef TS_OT_DEBUG_VERBOSE
            TS_OT_TRACE(("TsOtGSUBChaining_apply fmt 3\n"));
#endif

            saveState = TsOtWordBlockIter_getState(iter);
            isAnext = TRUE;
            for (i = 0; i < h->u.f3.inputGlyphCount; i++)
            {
                TsOtGlyphID  gid;
                TsUInt16 covInd;
                gid = TsOtWordBlockIter_getGlyphID(iter);
                if (!isAnext ||
                    !TsOtCoverage_contains(
                                          TsOtOffsetPRef(h->u.f3.inputCoverage,
                                                         i),
                                           gid, &covInd))
                {
                    TsOtWordBlockIter_setState(iter, saveState);
                    return(TsOtSTR_NOMATCH);
                }
                isAnext = TsOtWordBlockIter_next(iter);
            }
            for (i = 0; i < h->u.f3.lookaheadGlyphCount; i++)
            {
                TsOtGlyphID  gid;
                TsUInt16 covInd;
                gid = TsOtWordBlockIter_getGlyphID(iter);
                if (!isAnext ||
                    !TsOtCoverage_contains(
                                      TsOtOffsetPRef(h->u.f3.lookaheadCoverage,
                                                     i),
                                           gid, &covInd))
                {
                    TsOtWordBlockIter_setState(iter, saveState);
                    return(TsOtSTR_NOMATCH);
                }
                isAnext = TsOtWordBlockIter_next(iter);
            }
            TsOtWordBlockIter_setState(iter, saveState);
            isAnext = TsOtWordBlockIter_prev(iter);
            for (i = 0; i < h->u.f3.backtrackGlyphCount; i++)
            {
                TsOtGlyphID  gid;
                TsUInt16 covInd;
                gid = TsOtWordBlockIter_getGlyphID(iter);
                if (!isAnext ||
                    !TsOtCoverage_contains(
                                      TsOtOffsetPRef(h->u.f3.backtrackCoverage,
                                                     i),
                                           gid, &covInd))
                {
                    TsOtWordBlockIter_setState(iter, saveState);
                    return(TsOtSTR_NOMATCH);
                }
                isAnext = TsOtWordBlockIter_prev(iter);
            }
            TsOtWordBlockIter_setState(iter, saveState);

#ifdef TS_OT_DEBUG
            if(iter->tabCount == 0)
                print_word(iter);
            print_tabs(iter->tabCount);
            TS_OT_TRACE(("Rule matched: (coverage-based) LookupCount: %d",h->u.f3.substCount));
            saveState_2 = TsOtWordBlockIter_getState(iter);
            if(h->u.f3.backtrackGlyphCount > 0)
            {
                for(i=0; i < h->u.f3.backtrackGlyphCount;i++)
                {
                    TsOtWordBlockIter_prev(iter);
                }
                TS_OT_TRACE((" Back track: %d",iter->currGID));
                for(i=1; i<h->u.f3.backtrackGlyphCount; i++)
                {
                    TsOtWordBlockIter_next(iter);
                    TS_OT_TRACE((", %d",iter->currGID));
                }
                TsOtWordBlockIter_next(iter);
            }
            if(h->u.f3.inputGlyphCount > 0)
            {
                TS_OT_TRACE((" Input: %d",iter->currGID));
                for(i=1; i<h->u.f3.inputGlyphCount; i++)
                {
                    TsOtWordBlockIter_next(iter);
                    TS_OT_TRACE((", %d",iter->currGID));
                }
            }
            if(h->u.f3.lookaheadGlyphCount > 0)
            {
                TsOtWordBlockIter_next(iter);
                TS_OT_TRACE((" Look ahead: %d",iter->currGID));
                for(i = 1; i < h->u.f3.lookaheadGlyphCount; i++)
                {
                    TsOtWordBlockIter_next(iter);
                    TS_OT_TRACE((", %d",iter->currGID));
                }
            }
            TS_OT_TRACE(("\n"));
            TsOtWordBlockIter_setState(iter, saveState_2);
#endif

            for (i = 0; i < h->u.f3.substCount; i++)
            {
                TsOtSubstLookupRecord_apply(
                             TsOtArrayOfRef(h->u.f3.substLookupRecord,
                                            i,
                                            TsOtSizeOf(TsOtSubstLookupRecord)),
                                            iter, llist);
            }
        }
        break;
    default:
        break;
    }
    return(TsOtSTR_LOCATED);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGSUBChaining_done(TsOtGSUBChaining *h)
{
    switch (h->format)
    {
    case 1:
        TsOtCoverage_done(&h->u.f1.coverage);
        TsOtDeleteArray(h->u.f1.chainSubRuleSet, TsOtChainSubRuleSet,
                        h->u.f1.chainSubRuleSetCount);
        break;
    case 2:
        TsOtCoverage_done(&h->u.f2.coverage);
        TsOtClassDef_done(&h->u.f2.backtrackClassDef);
        TsOtClassDef_done(&h->u.f2.inputClassDef);
        TsOtClassDef_done(&h->u.f2.lookaheadClassDef);
        TsOtDeleteVector(h->u.f2.chainSubClassSet, TsOtChainSubClassSet,
                         h->u.f2.chainSubClassSetCnt);
        break;
    case 3:
        TsOtDeleteArray(h->u.f3.backtrackCoverage, TsOtCoverage,
                        h->u.f3.backtrackGlyphCount);
        TsOtDeleteArray(h->u.f3.inputCoverage, TsOtCoverage,
                        h->u.f3.inputGlyphCount);
        TsOtDeleteArray(h->u.f3.lookaheadCoverage, TsOtCoverage,
                        h->u.f3.lookaheadGlyphCount);
        TsOtDeleteArray(h->u.f3.substLookupRecord, TsOtSubstLookupRecord,
                        h->u.f3.substCount);
        break;
    default:
        break;
    }
}
#endif

static TsUInt8 *
TsOtGSUBExtension_init(TsOtGSUBExtension *h, TsUInt8 *begin, TsUInt8 *b)
{
#ifdef OT_MALLOC_TABLE_MODEL
    TsOtSubTableDesc subTableDesc;
#endif
    TsUInt32 offset;

#ifdef OT_MALLOC_TABLE_MODEL
    begin = b;
#else
    TS_UNUSED_PARAMETER(begin);
#endif

    h->format = TS_COPYW(b);
    h->extensionLookupType = TS_COPYW(b);

#ifdef OT_MALLOC_TABLE_MODEL
    if ((h->extensionLookupType < 1) || (h->extensionLookupType > 8))
        return(b);
    TsOtGSUB_initGSUBstd(&subTableDesc, h->extensionLookupType);
#endif

    offset = TS_COPYL(b);

#ifdef OT_MALLOC_TABLE_MODEL
    TS_SET_MEMSTR(NULL, "TsOtGSUBExtension_init");
    h->extensionOffset = TsMemMgr_malloc(NULL, subTableDesc.classSize);
    TS_CLEAR_MEMSTR(NULL);
    if (h->extensionOffset != NULL)
    {
        subTableDesc.initFunc(h->extensionOffset,
                              begin + offset, begin + offset);
    }
#else
    h->extensionOffset = offset;
#endif
    return(b);
}

static TsOtSubTableResult
TsOtGSUBExtension_apply(TsOtTableRef(TsOtGSUBExtension),
                        TsOtWordBlockIter *iter,
                        TsOtTable(TsOtLookupList) *llist)
{
    TsOtSubTableDesc subTableDesc;
    TsOtSubTableDesc *subTableDescPtr;

#ifdef TS_OT_DEBUG
    TS_CONST TsChar *lookupTypeNames[] = { "Single Substitution", "Multiple Substitution", "Alternate Substitution", "Ligature Substitution", "Context Substitution", "Chaining Substitution", "Extension Substitution", "Reverse Substitution" };
#endif

    TsOtBeInitialize(TsOtGSUBExtension);

    if ((h->extensionLookupType < 1) || (h->extensionLookupType > 8))
    {
#ifdef TS_OT_DEBUG
        TS_OT_TRACE(("entry\n"));
#endif
        return (TsOtSTR_NOMATCH);
    }

#ifdef TS_OT_DEBUG
    if(iter->index == 0 || iter->tabCount > 0)
    {
        TS_OT_TRACE(("(%s) entry\n", lookupTypeNames[h->extensionLookupType-1]));
    }
#endif


    subTableDescPtr = TsOtGSUB_initGSUBstd(&subTableDesc, h->extensionLookupType);

#ifdef OT_MALLOC_TABLE_MODEL
    return(subTableDescPtr->applyFunc(h->extensionOffset, iter, llist));
#else
    return(subTableDescPtr->applyFunc(begin + h->extensionOffset, iter, llist));
#endif
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGSUBExtension_done(TsOtGSUBExtension *h)
{
    TsOtSubTableDesc subTableDesc;

    TsOtGSUB_initGSUBstd(&subTableDesc, h->extensionLookupType);

    subTableDesc.doneFunc(h->extensionOffset);

    TS_SET_MEMSTR(NULL, "TsOtGSUBExtension_done");
    TsMemMgr_free(NULL, h->extensionOffset);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

static TsUInt8 *
TsOtGSUBReverse_init(TsOtGSUBReverse *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset coverage;
    begin = b;
    h->format = TS_COPYW(b);
    coverage = TS_COPYW(b);
    TsOtOffsetObject(TsOtCoverage, h->coverage, begin, coverage);
    h->backtrackGlyphCount = TS_COPYW(b);
    h->backtrackCoverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                              h->backtrackGlyphCount);
    h->lookaheadGlyphCount = TS_COPYW(b);
    h->lookaheadCoverage = TsOtNewOffsetArray(TsOtCoverage, begin, b,
                                              h->lookaheadGlyphCount);
    h->glyphCount = TS_COPYW(b);
    h->substitute = TsOtNewArray(TsOtGlyphID, begin, b, h->glyphCount);
    return(b);
}

static TsOtSubTableResult
TsOtGSUBReverse_apply(TsOtTableRef(TsOtGSUBReverse), TsOtWordBlockIter *iter, TsOtTable(TsOtLookupList) *llist)
{
    TsOtBeInitialize(TsOtGSUBReverse);

#ifndef OT_MALLOC_TABLE_MODEL
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
#endif
    TS_UNUSED_PARAMETER(h);      /* silence warning */
    TS_UNUSED_PARAMETER(iter);   /* silence warning */
    TS_UNUSED_PARAMETER(llist);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtGSUBReverse_apply");
    return(TsOtSTR_NOMATCH);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtGSUBReverse_done(TsOtGSUBReverse *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtGSUBReverse_done");
}
#endif

#ifdef TS_OT_DUMP

static void
TsOtGSUBSingle_dump(TsOtTableRef(TsOtGSUBSingle))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGSUBSingle);

    TS_OT_PRINT(("Single Format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    switch (h->format)
    {
    case 1:
        TS_OT_PRINT(("DeltaGlyphID = %d\n", h->u.f1.deltaGlyphID));
        break;
    case 2:
        TS_OT_PRINT(("Glyph IDs, count = %u: ", h->u.f2.glyphCount));
        for (i = 0; i < h->u.f2.glyphCount; i++)
        {
            TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->u.f2.substitute, i,
                                               TsOtSizeOf(TsOtGlyphID))));
        }
        TS_OT_PRINT(("\n"));
        break;
    default:
        break;
    }
}

static void
TsOtSequence_dump(TsOtTableRef(TsOtSequence))
{
    TsIndex i;

    TsOtInitialize(TsOtSequence);

    TS_OT_PRINT(("Substitute glyph string, count = %u: ", h->glyphCount));
    for (i = 0; i < h->glyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->substitute, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
}

static void
TsOtGSUBMultiple_dump(TsOtTableRef(TsOtGSUBMultiple))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGSUBMultiple);

    TS_OT_PRINT(("Multiple format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    TS_OT_PRINT(("Sequence tables, count = %u\n", h->sequenceCount));
    for (i = 0; i < h->sequenceCount; i++)
    {
        TsOtSequence_dump(TsOtOffsetPRef(h->sequence, i));
    }
}

static void
TsOtAlternateSet_dump(TsOtTableRef(TsOtAlternateSet))
{
    TsIndex i;

    TsOtInitialize(TsOtAlternateSet);

    TS_OT_PRINT(("Alternate Set Glyph IDs, count = %u: ", h->glyphCount));
    for (i = 0; i < h->glyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->alternate, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
}

static void
TsOtGSUBAlternate_dump(TsOtTableRef(TsOtGSUBAlternate))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGSUBAlternate);

    TS_OT_PRINT(("Alternate format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    TS_OT_PRINT(("Alternate set, count = %u\n", h->alternateSetCount));
    for (i = 0; i < h->alternateSetCount; i++)
    {
        TsOtAlternateSet_dump(TsOtOffsetPRef(h->alternateSet, i));
    }
}

static void
TsOtLigature_dump(TsOtTableRef(TsOtLigature))
{
    TsIndex i;

    TsOtInitialize(TsOtLigature);

    TS_OT_PRINT(("Ligature glyph: %u\n", h->ligGlyph));
    TS_OT_PRINT(("Second and subsequent components, count = %u: ", (h->compCount - 1)));
    for (i = 0; i < (h->compCount - 1); i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->component, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
}

static void
TsOtLigatureSet_dump(TsOtTableRef(TsOtLigatureSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtLigatureSet);

    TS_OT_PRINT(("Ligature Set, count = %u\n", h->ligatureCount));
    for (i = 0; i < h->ligatureCount; i++)
    {
        TsOtLigature_dump(TsOtOffsetPRef(h->ligature, i));
    }
}

static void
TsOtGSUBLigature_dump(TsOtTableRef(TsOtGSUBLigature))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGSUBLigature);

    TS_OT_PRINT(("Ligature format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    TS_OT_PRINT(("Ligature Set, count = %u\n", h->ligSetCount));
    for (i = 0; i < h->ligSetCount; i++)
    {
        TsOtLigatureSet_dump(TsOtOffsetPRef(h->ligatureSet, i));
    }
}

static void
TsOtSubstLookupRecord_dump(TsOtTableRef(TsOtSubstLookupRecord))
{
    TsOtInitialize(TsOtSubstLookupRecord);

    TS_OT_PRINT(("SubstLookupRecord: sequence/lookup indices %u/%u\n",
           h->sequenceIndex, h->lookupToApply));
}

static void
TsOtSubRule_dump(TsOtTableRef(TsOtSubRule))
{
    TsIndex i;

    TsOtInitialize(TsOtSubRule);

    TS_OT_PRINT(("SubRule Second and subsequent input glyph IDs, count = %u: ",
           (h->glyphCount - 1)));
    for (i = 0; i < (h->glyphCount - 1); i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->input, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("SubstLookupRecords, count = %u\n", h->substCount));
    for (i = 0; i < h->substCount; i++)
    {
        TsOtSubstLookupRecord_dump(TsOtArrayOfRef(h->substLookupRecord, i, TsOtSizeOf(TsOtSubstLookupRecord)));
    }
}

static void
TsOtSubRuleSet_dump(TsOtTableRef(TsOtSubRuleSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtSubRuleSet);

    TS_OT_PRINT(("SubRuleSet, count = %u\n", h->subRuleCount));
    for (i = 0; i < h->subRuleCount; i++)
    {
        TsOtSubRule_dump(TsOtOffsetPRef(h->subRule, i));
    }
}

static void
TsOtSubClassRule_dump(TsOtTableRef(TsOtSubClassRule))
{
    TsIndex i;

    TsOtInitialize(TsOtSubClassRule);

    TS_OT_PRINT(("SubClassRule Second and subsequent classes, count = %u: ",
           (h->glyphCount - 1)));
    for (i = 0; i < (h->glyphCount - 1); i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->theClass, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("SubstLookupRecords count = %u\n", h->substCount));
    for (i = 0; i < h->substCount; i++)
    {
        TsOtSubstLookupRecord_dump(TsOtArrayOfRef(h->substLookupRecord, i, TsOtSizeOf(TsOtSubstLookupRecord)));
    }
}

static void
TsOtSubClassSet_dump(TsOtTableRef(TsOtSubClassSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtSubClassSet);

    TS_OT_PRINT(("SubClassSet count = %u\n", h->subClassRuleCnt));
    for (i = 0; i < h->subClassRuleCnt; i++)
    {
        TsOtSubClassRule_dump(TsOtOffsetPRef(h->subClassRule, i));
    }
}

static void
TsOtGSUBContext_dump(TsOtTableRef(TsOtGSUBContext))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGSUBContext);

    TS_OT_PRINT(("Context format %u\n", h->format));
    switch (h->format)
    {
    case 1:
        TsOtCoverage_dump(TsOtOffsetSRef(h->u.f1.coverage));
        TS_OT_PRINT(("Sub Rule set count = %u\n", h->u.f1.subRuleSetCount));
        for (i = 0; i < h->u.f1.subRuleSetCount; i++)
        {
            TsOtSubRuleSet_dump(TsOtOffsetPRef(h->u.f1.subRuleSet, i));
        }
        break;
    case 2:
        TsOtCoverage_dump(TsOtOffsetSRef(h->u.f2.coverage));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.classDef));
        TS_OT_PRINT(("Sub Class Set count = %u\n", h->u.f2.subClassSetCnt));
        for (i = 0; i < h->u.f2.subClassSetCnt; i++)
        {
            if (TsOtOffsetMVal(h->u.f2.subClassSet, i) != 0)
            {
                TsOtSubClassSet_dump(TsOtOffsetMRef(h->u.f2.subClassSet, i));
            }
            else TS_OT_PRINT(("SubClassSet is NULL\n"));
        }
        break;
    case 3:
        TS_OT_PRINT(("Coverage table count = %u\n", h->u.f3.glyphCount));
        for (i = 0; i < h->u.f3.glyphCount; i++)
        {
            TsOtCoverage_dump(TsOtOffsetPRef(h->u.f3.coverage, i));
        }
        TS_OT_PRINT(("Subst Lookup Records count = %u\n", h->u.f3.substCount));
        for (i = 0; i < h->u.f3.substCount; i++)
        {
            TsOtSubstLookupRecord_dump(TsOtArrayOfRef(h->u.f3.substLookupRecord, i, TsOtSizeOf(TsOtSubstLookupRecord)));
        }
        break;
    default:
        break;
    }
}

static void
TsOtChainSubRule_dump(TsOtTableRef(TsOtChainSubRule))
{
    TsIndex i;

    TsOtInitialize(TsOtChainSubRule);

    TS_OT_PRINT(("Backtracking glyph IDs, count = %u: ", h->backtrackGlyphCount));
    for (i = 0; i < h->backtrackGlyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->backtrack, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("Second and subsequent input glyph IDs, count = %u: ",
           (h->inputGlyphCount - 1)));
    for (i = 0; i < (h->inputGlyphCount - 1); i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->input, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("Look ahead glyph IDs, count = %u: ", h->lookaheadGlyphCount));
    for (i = 0; i < h->lookaheadGlyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->lookAhead, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("SubstLookupRecord count = %u\n", h->substCount));
    for (i = 0; i < h->substCount; i++)
    {
        TsOtSubstLookupRecord_dump(TsOtArrayOfRef(h->substLookupRecord, i, TsOtSizeOf(TsOtSubstLookupRecord)));
    }
}

static void
TsOtChainSubRuleSet_dump(TsOtTableRef(TsOtChainSubRuleSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtChainSubRuleSet);

    TS_OT_PRINT(("ChainSubRule count = %u\n", h->chainSubRuleCount));
    for (i = 0; i < h->chainSubRuleCount; i++)
    {
        TsOtChainSubRule_dump(TsOtOffsetPRef(h->chainSubRule, i));
    }
}

static void
TsOtChainSubClassRule_dump(TsOtTableRef(TsOtChainSubClassRule))
{
    TsIndex i;

    TsOtInitialize(TsOtChainSubClassRule);

    TS_OT_PRINT(("Backtrack classes, count = %u: ", h->backtrackGlyphCount));
    for (i = 0; i < h->backtrackGlyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->backtrack, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("Second and subsequent input classes, count = %u: ",
           (h->inputGlyphCount - 1)));
    for (i = 0; i < (h->inputGlyphCount - 1); i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->input, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("Look ahead classes, count = %u: ", h->lookaheadGlyphCount));
    for (i = 0; i < h->lookaheadGlyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->lookAhead, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
    TS_OT_PRINT(("SubstLookupRecord count = %u\n", h->substCount));
    for (i = 0; i < h->substCount; i++)
    {
        TsOtSubstLookupRecord_dump(TsOtArrayOfRef(h->substLookupRecord, i, TsOtSizeOf(TsOtSubstLookupRecord)));
    }
}

static void
TsOtChainSubClassSet_dump(TsOtTableRef(TsOtChainSubClassSet))
{
    TsIndex i;

    TsOtBeInitialize(TsOtChainSubClassSet);

    TS_OT_PRINT(("ChainSubClassSet, count = %u\n", h->chainSubClassRuleCnt));
    for (i = 0; i < h->chainSubClassRuleCnt; i++)
    {
        TsOtChainSubClassRule_dump(TsOtOffsetPRef(h->chainSubClassRule, i));
    }
}

static void
TsOtGSUBChaining_dump(TsOtTableRef(TsOtGSUBChaining))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGSUBChaining);

    TS_OT_PRINT(("Chaining format %u\n", h->format));
    switch (h->format)
    {
    case 1:
        TsOtCoverage_dump(TsOtOffsetSRef(h->u.f1.coverage));
        TS_OT_PRINT(("ChainSubRuleSet count = %u\n", h->u.f1.chainSubRuleSetCount));
        for (i = 0; i < h->u.f1.chainSubRuleSetCount; i++)
        {
            TsOtChainSubRuleSet_dump(TsOtOffsetPRef(h->u.f1.chainSubRuleSet, i));
        }
        break;
    case 2:
        TsOtCoverage_dump(TsOtOffsetSRef(h->u.f2.coverage));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.backtrackClassDef));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.inputClassDef));
        TsOtClassDef_dump(TsOtOffsetSRef(h->u.f2.lookaheadClassDef));
        TS_OT_PRINT(("ChainSubClassSet count = %u\n", h->u.f2.chainSubClassSetCnt));
        for (i = 0; i < h->u.f2.chainSubClassSetCnt; i++)
        {
            if (TsOtOffsetMVal(h->u.f2.chainSubClassSet, i) != 0)
            {
                TsOtChainSubClassSet_dump(
                                  TsOtOffsetMRef(h->u.f2.chainSubClassSet, i));
            }
            else TS_OT_PRINT(("ChainSubClassSet is NULL\n"));
        }
        break;
    case 3:
        TS_OT_PRINT(("BacktrackGlyph Coverage count = %u\n",
               h->u.f3.backtrackGlyphCount));
        for (i = 0; i < h->u.f3.backtrackGlyphCount; i++)
        {
            TsOtCoverage_dump(TsOtOffsetPRef(h->u.f3.backtrackCoverage, i));
        }
        TS_OT_PRINT(("InputGlyph Coverage count = %u\n", h->u.f3.inputGlyphCount));
        for (i = 0; i < h->u.f3.inputGlyphCount; i++)
        {
            TsOtCoverage_dump(TsOtOffsetPRef(h->u.f3.inputCoverage, i));
        }
        TS_OT_PRINT(("LookaheadGlyph Coverage count = %u\n",
               h->u.f3.lookaheadGlyphCount));
        for (i = 0; i < h->u.f3.lookaheadGlyphCount; i++)
        {
            TsOtCoverage_dump(TsOtOffsetPRef(h->u.f3.lookaheadCoverage, i));
        }
        TS_OT_PRINT(("SubstLookupRecord count = %u\n", h->u.f3.substCount));
        for (i = 0; i < h->u.f3.substCount; i++)
        {
            TsOtSubstLookupRecord_dump(TsOtArrayOfRef(h->u.f3.substLookupRecord, i, TsOtSizeOf(TsOtSubstLookupRecord)));
        }
        break;
    default:
        break;
    }
}

static void
TsOtGSUBExtension_dump(TsOtTableRef(TsOtGSUBExtension))
{
    TsOtSubTableDesc subTableDesc;

    TsOtBeInitialize(TsOtGSUBExtension);

    TS_OT_PRINT(("GSUB Extension Fmt %u\n", h->format));
    TS_OT_PRINT(("Extension lookup type: %u\n", h->extensionLookupType));
    TsOtGSUB_initGSUBstd(&subTableDesc, h->extensionLookupType);
#ifdef OT_MALLOC_TABLE_MODEL
    subTableDesc.dumpFunc(h->extensionOffset);
#else
    subTableDesc.dumpFunc(begin + h->extensionOffset);
#endif
}

static void
TsOtGSUBReverse_dump(TsOtTableRef(TsOtGSUBReverse))
{
    TsIndex i;

    TsOtBeInitialize(TsOtGSUBReverse);

    TS_OT_PRINT(("Reverse format %u\n", h->format));
    TsOtCoverage_dump(TsOtOffsetSRef(h->coverage));
    TS_OT_PRINT(("BacktrackGlyph Coverage count = %u\n", h->backtrackGlyphCount));
    for (i = 0; i < h->backtrackGlyphCount; i++)
    {
        TsOtCoverage_dump(TsOtOffsetPRef(h->backtrackCoverage, i));
    }
    TS_OT_PRINT(("LookaheadGlyph Coverage count = %u\n", h->lookaheadGlyphCount));
    for (i = 0; i < h->lookaheadGlyphCount; i++)
    {
        TsOtCoverage_dump(TsOtOffsetPRef(h->lookaheadCoverage, i));
    }
    TS_OT_PRINT(("Substitute glyph IDs, count = %u: ", h->glyphCount));
    for (i = 0; i < h->glyphCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->substitute, i,
                                           TsOtSizeOf(TsOtGlyphID))));
    }
    TS_OT_PRINT(("\n"));
}

#endif /* TS_OT_DUMP */
