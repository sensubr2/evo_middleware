/*****************************************************************************
 *
 *  otcommon.c - OpenType layout common table implementations.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otcommon.h"
#include "otutil.h"

/*lint -esym(754, TsOtLookupOrder_::filler) */
/*lint -esym(754, TsOtFeatureParams_::filler) */

/* ========================================================================= */


#if defined(OT_MALLOC_TABLE_MODEL) || defined(TS_OT_DUMP)
/* Currently, `size' is the only feature documented with parameters! */
struct TsOtFeatureParams_
{
    TsUInt8 filler;
};


TsOtTypedef(TsOtFeatureParams);

struct TsOtLookupOrder_
{
    TsUInt8 filler;
};

TsOtTypedef(TsOtLookupOrder);

#endif


#ifdef OT_MALLOC_TABLE_MODEL
static TsOtLookupOrder *
TsOtLookupOrder_new(TsUInt8 *);

static void
TsOtLookupOrder_delete(TsOtLookupOrder *);
#endif

#ifndef OT_MALLOC_TABLE_MODEL
#ifdef TS_OT_DUMP
static TsUInt8 *
TsOtLookupOrder_init(TsOtLookupOrder *, TsUInt8 *, TsUInt8 *);
#endif
#endif

/* ========================================================================= */

struct TsOtLangSys_
{
    TsOtOffsetV(TsOtLookupOrder) lookupOrder;
    TsUInt16 reqFeatureIndex;
    TsUInt16 featureCount;
    TsOtArrayOf(TsUInt16) featureIndex;
};

#ifdef OT_MALLOC_TABLE_MODEL
static TsOtLangSys *
TsOtLangSys_new(TsUInt8 *);

static void
TsOtLangSys_delete(TsOtLangSys *);
#endif

/* ========================================================================= */

struct TsOtLangSysRecord_
{
    TsByte /*TsTag*/ langSysTag[4];
    TsOtOffsetS(TsOtLangSys) langSys;
};

TsOtTypedef(TsOtLangSysRecord);

#define TsOtLangSysRecord_OTLsize 6

static TsUInt8 *
TsOtLangSysRecord_init(TsOtLangSysRecord *, TsUInt8 *, TsUInt8 *);

/* ========================================================================= */

struct TsOtScript_
{
    TsOtOffsetV(TsOtLangSys) defaultLangSys;
    TsUInt16 langSysCount;
    TsOtArrayOf(TsOtLangSysRecord) langSysRecord;
};

#ifdef OT_NOT_USED
static TsOtScript *
TsOtScript_new(TsUInt8 *);
#endif

/* ========================================================================= */



#ifdef OT_MALLOC_TABLE_MODEL
static TsOtFeatureParams *
TsOtFeatureParams_new(TsUInt8 *);
#endif

#ifndef OT_MALLOC_TABLE_MODEL
#ifdef TS_OT_DUMP
static TsUInt8 *
TsOtFeatureParams_init(TsOtFeatureParams *, TsUInt8 *, TsUInt8 *);
#endif
#endif

/* ========================================================================= */

struct TsOtFeature_
{
    TsOtOffsetV(TsOtFeatureParams) featureParams;
    TsUInt16 lookupCount;
    TsOtArrayOf(TsUInt16) lookupListIndex;
};

#ifdef OT_NOT_USED
static TsOtFeature *
TsOtFeature_new(TsUInt8 *);
#endif

/* ========================================================================= */

struct TsOtLookup_
{
    TsUInt16 lookupType;
    TsOtSubTableDesc *subTableDesc; /* not in spec - GSUB vs GPOS func table */
    TsUInt16 lookupFlag;
    TsUInt16 subTableCount;
    TsOtOffsetP(void) subTable;
};

static TsUInt8 *
TsOtLookup_init(TsOtLookup *, TsUInt8 *, TsUInt8 *, TsOtSubTableDescMap);

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLookup_done(TsOtLookup *);
#endif

/* ========================================================================= */

struct TsOtScriptRecord_
{
    TsByte /*TsTag*/ scriptTag[4];
    TsOtOffsetS(TsOtScript) script;
};

#define TsOtScriptRecord_OTLsize 6

static TsUInt8 *
TsOtScriptRecord_init(TsOtScriptRecord *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtScriptRecord_done(TsOtScriptRecord *);
#endif

/* ========================================================================= */

struct TsOtFeatureRecord_
{
    TsByte /*TsTag*/ featureTag[4];
    TsOtOffsetS(TsOtFeature) feature;
};

#define TsOtFeatureRecord_OTLsize 6

static TsUInt8 *
TsOtFeatureRecord_init(TsOtFeatureRecord *, TsUInt8 *, TsUInt8 *);

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtFeatureRecord_done(TsOtFeatureRecord *);
#endif

/* ========================================================================= */

#ifdef OT_MALLOC_TABLE_MODEL
static TsOtLookupOrder *
TsOtLookupOrder_new(TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(b);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtLookupOrder_new");
    return(NULL);
}

static void
TsOtLookupOrder_delete(TsOtLookupOrder *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtLookupOrder_delete");
}
#endif

#ifndef OT_MALLOC_TABLE_MODEL
#ifdef TS_OT_DUMP
static TsUInt8 *
TsOtLookupOrder_init(TsOtLookupOrder *h, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(h);          /* silence warning */
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtLookupOrder_init");
    return(b);
}
#endif
#endif

static TsUInt8 *
TsOtLangSys_init(TsOtLangSys *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset lookupOrder;

    lookupOrder = TS_COPYW(b);
    h->lookupOrder = TsOtNewOffsetObject(TsOtLookupOrder, begin, lookupOrder);

    h->reqFeatureIndex = TS_COPYW(b);
    h->featureCount = TS_COPYW(b);
    h->featureIndex = TsOtNewArray(TsUInt16, begin, b, h->featureCount);

    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static TsOtLangSys *
TsOtLangSys_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtLangSys);

    return(h);
}

static void
TsOtLangSys_done(TsOtLangSys *h)
{
    if (h->lookupOrder != NULL)
    {
        TsOtLookupOrder_delete(h->lookupOrder);
    }

    TsOtDeleteArray(h->featureIndex, TsUInt16, h->featureCount);
}

static void
TsOtLangSys_delete(TsOtLangSys *h)
{
    TsOtLangSys_done(h);
    TS_SET_MEMSTR(NULL, "TsOtLangSys_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

TsUInt16
TsOtLangSys_reqFeatureIndex(TsOtTableRef(TsOtLangSys))
{
    TsOtInitialize(TsOtLangSys);

    return(h->reqFeatureIndex);
}

TsUInt16
TsOtLangSys_featureCount(TsOtTableRef(TsOtLangSys))
{
    TsOtInitialize(TsOtLangSys);

    return(h->featureCount);
}

TsUInt16
TsOtLangSys_featureIndex(TsOtTableRef(TsOtLangSys), TsUInt16 index)
{
    TsOtInitialize(TsOtLangSys);

    if (index < h->featureCount) return(TsOtArrayOfVal(h->featureIndex,
                                                       index,
                                                       TsOtSizeOf(TsUInt16)));
    else return(TsOt_noReqFeatureIndex);
}

static TsUInt8 *
TsOtLangSysRecord_init(TsOtLangSysRecord *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset langSys;
    TS_COPYT(h->langSysTag, b);
    langSys = TS_COPYW(b);
    TsOtOffsetObject(TsOtLangSys, h->langSys, begin, langSys);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLangSysRecord_done(TsOtLangSysRecord *h)
{
    TsOtLangSys_done(&h->langSys);
}
#endif

static TsBool
TsOtLangSysRecord_is(TsOtTableRef(TsOtLangSysRecord), TsTag lang)
{
    TsOtInitialize(TsOtLangSysRecord);

    return((TsBool)(TS_MAKET(h->langSysTag) == lang));
}

static TsOtTable(TsOtLangSys) *
TsOtLangSysRecord_langSys(TsOtBTableRef(TsOtLangSysRecord))
{
    TsOtInitialize(TsOtLangSysRecord);

    return(TsOtOffsetSRef(h->langSys));
}

static TsUInt8 *
TsOtScript_init(TsOtScript *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset defaultLangSys;

    defaultLangSys = TS_COPYW(b);
    h->defaultLangSys = TsOtNewOffsetObject(TsOtLangSys, begin, defaultLangSys);

    h->langSysCount = TS_COPYW(b);

    if (h->langSysCount == 0)
    {
        h->langSysRecord = NULL;
    }
    else
    {
        h->langSysRecord = TsOtNewArray(TsOtLangSysRecord,
                                        begin, b, h->langSysCount);
    }
    return(b);
}

#ifdef OT_NOT_USED
static TsOtScript *
TsOtScript_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtScript);

    return(h);
}
#endif

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtScript_done(TsOtScript *h)
{
    if (h->defaultLangSys != NULL)
    {
        TsOtLangSys_delete(h->defaultLangSys);
    }
    if (h->langSysRecord != NULL)
    {
        TsOtDeleteArray(h->langSysRecord,
                        TsOtLangSysRecord, h->langSysCount);
    }
}
#endif

#ifdef OT_NOT_USED
static void
TsOtScript_delete(TsOtScript *h)
{
    TsOtScript_done(h);
    TS_SET_MEMSTR(NULL, "TsOtScript_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

TsOtTable(TsOtLangSys) *
TsOtScript_findLangSys(TsOtTableRef(TsOtScript), TsTag lang)
{
    TsIndex i;

    TsOtBeInitialize(TsOtScript);

    for (i = 0; i < h->langSysCount; i++)
    {
        if (TsOtLangSysRecord_is(TsOtArrayOfRef(h->langSysRecord, i, TsOtSizeOf(TsOtLangSysRecord)), lang))
        {
            return(TsOtLangSysRecord_langSys(TsOtArrayOfRef(h->langSysRecord, i, TsOtSizeOf(TsOtLangSysRecord)) TsOtOptArg(begin)));
        }
    }
    if (h->defaultLangSys != 0)
    {
        return(TsOtOffsetVRef(h->defaultLangSys));
    }
    else
    {
        return(NULL);
    }
}

TsOtTable(TsOtLangSys) *
TsOtScript_firstLangSys(TsOtTableRef(TsOtScript))
{
    TsOtBeInitialize(TsOtScript);

    if (h->langSysRecord != 0)
    {
        return(TsOtLangSysRecord_langSys(TsOtArrayOfRef(h->langSysRecord, 0, TsOtSizeOf(TsOtLangSysRecord)) TsOtOptArg(begin)));
    }
    else return(NULL);
}

static TsUInt8 *
TsOtScriptRecord_init(TsOtScriptRecord *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset script;

    TS_COPYT(h->scriptTag, b);
    script = TS_COPYW(b);
    TsOtOffsetObject(TsOtScript, h->script, begin, script);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtScriptRecord_done(TsOtScriptRecord *h)
{
    TsOtScript_done(&h->script);
}
#endif

static TsBool
TsOtScriptRecord_is(TsOtTableRef(TsOtScriptRecord), TsTag script)
{
    TsOtInitialize(TsOtScriptRecord);

    return((TsBool)(TS_MAKET(h->scriptTag) == script));
}

static TsOtTable(TsOtScript) *
TsOtScriptRecord_script(TsOtBTableRef(TsOtScriptRecord))
{
    TsOtInitialize(TsOtScriptRecord);

    return(TsOtOffsetSRef(h->script));
}

TsUInt8 *
TsOtScriptList_init(TsOtScriptList *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->scriptCount = TS_COPYW(b);
    h->scriptRecord = TsOtNewArray(TsOtScriptRecord, begin, b, h->scriptCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
TsOtScriptList *
TsOtScriptList_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtScriptList);

    return(h);
}

void
TsOtScriptList_done(TsOtScriptList *h)
{
    TsOtDeleteArray(h->scriptRecord, TsOtScriptRecord, h->scriptCount);
}

void
TsOtScriptList_delete(TsOtScriptList *h)
{
    TsOtScriptList_done(h);
    TS_SET_MEMSTR(NULL, "TsOtScriptList_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

TsOtTable(TsOtScript) *
TsOtScriptList_find(TsOtTableRef(TsOtScriptList), TsTag script)
{
    TsIndex i;

    TsOtBeInitialize(TsOtScriptList);

    for (i = 0; i < h->scriptCount; i++)
    {
        if (TsOtScriptRecord_is(TsOtArrayOfRef(h->scriptRecord, i, TsOtSizeOf(TsOtScriptRecord)), script))
        {
            return(TsOtScriptRecord_script(TsOtArrayOfRef(h->scriptRecord, i, TsOtSizeOf(TsOtScriptRecord)) TsOtOptArg(begin)));
        }
    }
    return(NULL);
}

TsOtTable(TsOtScript) *
TsOtScriptList_first(TsOtTableRef(TsOtScriptList))
{
    TsOtBeInitialize(TsOtScriptList);

    return(TsOtScriptRecord_script(TsOtArrayOfRef(h->scriptRecord, 0, TsOtSizeOf(TsOtScriptRecord)) TsOtOptArg(begin)));
}

#ifdef OT_MALLOC_TABLE_MODEL
static TsOtFeatureParams *
TsOtFeatureParams_new(TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(b);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtFeatureParams_new");
    return(NULL);
}

static void
TsOtFeatureParams_delete(TsOtFeatureParams *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtFeatureParams_delete");
}
#endif

#ifndef OT_MALLOC_TABLE_MODEL
#ifdef TS_OT_DUMP
static TsUInt8 *
TsOtFeatureParams_init(TsOtFeatureParams *h, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(h);      /* silence warning */
    TS_UNUSED_PARAMETER(begin);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtFeatureParams_init");
    return(b);
}
#endif
#endif

static TsUInt8 *
TsOtFeature_init(TsOtFeature *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset featureParams;

    featureParams = TS_COPYW(b);
    h->featureParams = TsOtNewOffsetObject(TsOtFeatureParams, begin, featureParams);

    h->lookupCount = TS_COPYW(b);
    if (h->lookupCount == 0)
    {
        h->lookupListIndex = NULL;
    }
    else
    {
        h->lookupListIndex = TsOtNewArray(TsUInt16, begin, b, h->lookupCount);
    }
    return(b);
}

#ifdef OT_NOT_USED
static TsOtFeature *
TsOtFeature_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtFeature);

    return(h);
}
#endif

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtFeature_done(TsOtFeature *h)
{
    if (h->featureParams != NULL)
    {
        TsOtFeatureParams_delete(h->featureParams);
    }
    if (h->lookupListIndex != NULL)
    {
        TsOtDeleteArray(h->lookupListIndex, TsUInt16, h->lookupCount);
    }
}
#endif

#ifdef OT_NOT_USED
static void
TsOtFeature_delete(TsOtFeature *h)
{
    TsOtFeature_done(h);
    TS_SET_MEMSTR(NULL, "TsOtFeature_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

TsUInt16
TsOtFeature_lookupCount(TsOtTableRef(TsOtFeature))
{
    TsOtInitialize(TsOtFeature);

    return(h->lookupCount);
}

TsUInt16
TsOtFeature_lookupListIndex(TsOtTableRef(TsOtFeature), TsUInt16 index)
{
    TsOtInitialize(TsOtFeature);

    if (index < h->lookupCount) return(TsOtArrayOfVal(h->lookupListIndex,
                                                      index,
                                                      TsOtSizeOf(TsUInt16)));
    else return(0xffff);
}

static TsUInt8 *
TsOtFeatureRecord_init(TsOtFeatureRecord *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsOtOffset feature;
    TS_COPYT(h->featureTag, b);
    feature = TS_COPYW(b);
    TsOtOffsetObject(TsOtFeature, h->feature, begin, feature);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtFeatureRecord_done(TsOtFeatureRecord *h)
{
    TsOtFeature_done(&h->feature);
}
#endif

TsTag
TsOtFeatureRecord_tag(TsOtTableRef(TsOtFeatureRecord))
{
    TsOtInitialize(TsOtFeatureRecord);

    return(TS_MAKET(h->featureTag));
}

TsOtTable(TsOtFeature) *
TsOtFeatureRecord_feature(TsOtBTableRef(TsOtFeatureRecord))
{
    TsOtInitialize(TsOtFeatureRecord);

    return(TsOtOffsetSRef(h->feature));
}

TsUInt8 *
TsOtFeatureList_init(TsOtFeatureList *h, TsUInt8 *begin, TsUInt8 *b)
{
    h->featureCount = TS_COPYW(b);
    h->featureRecord = TsOtNewArray(TsOtFeatureRecord,
                                    begin, b, h->featureCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
TsOtFeatureList *
TsOtFeatureList_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtFeatureList);

    return(h);
}

void
TsOtFeatureList_done(TsOtFeatureList *h)
{
    TsOtDeleteArray(h->featureRecord, TsOtFeatureRecord, h->featureCount);
}

void
TsOtFeatureList_delete(TsOtFeatureList *h)
{
    TsOtFeatureList_done(h);
    TS_SET_MEMSTR(NULL, "TsOtFeatureList_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

TsOtTable(TsOtFeatureRecord) *
TsOtFeatureList_getRecord(TsOtTableRef(TsOtFeatureList), TsUInt16 index)
{
    TsOtInitialize(TsOtFeatureList);

    if (index < h->featureCount) return(TsOtArrayOfRef(h->featureRecord, index, TsOtSizeOf(TsOtFeatureRecord)));
    else return(NULL);
}

/*lint -esym(715, m) */
TsUInt8 *
TsOtLookupList_init(TsOtLookupList *h, TsUInt8 *begin, TsUInt8 *b,
                    TS_CONST TsOtSubTableDescMap m)
{
    h->lookupCount = TS_COPYW(b);
    h->lookup = TsOtNewOffsetArray1(TsOtLookup, begin, b, h->lookupCount,
                                    (void *)m);
    return(b);
}
/*lint +esym(715, m) */

#ifdef OT_MALLOC_TABLE_MODEL
TsOtLookupList *
TsOtLookupList_new(TsUInt8 *b, TS_CONST TsOtSubTableDescMap m)
{
    TsOtBeginNew1(TsOtLookupList, m);

    return(h);
}

void
TsOtLookupList_done(TsOtLookupList *h)
{
    TsOtDeleteArray(h->lookup, TsOtLookup, h->lookupCount);
}

void
TsOtLookupList_delete(TsOtLookupList *h)
{
    TsOtLookupList_done(h);
    TS_SET_MEMSTR(NULL, "TsOtLookupList_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

TsOtTable(TsOtLookup) *
TsOtLookupList_get(TsOtTableRef(TsOtLookupList), TsUInt16 index)
{
    TsOtBeInitialize1(TsOtLookupList, NULL);

    if (index < h->lookupCount) return(TsOtOffsetPRef(h->lookup, index));
    else return(NULL);
}

static TsUInt8 *
TsOtLookup_init(TsOtLookup *h,
                TsUInt8 *begin, TsUInt8 *b, TsOtSubTableDescMap m)
{
    if (b == NULL)
    {
        TS_MEMSET(h, 0, sizeof(*h));
        return(NULL);
    }
    begin = b;
    h->lookupType = TS_COPYW(b);
    h->subTableDesc = &m[h->lookupType];
    h->lookupFlag = TS_COPYW(b);
    h->subTableCount = TS_COPYW(b);
    h->subTable = TsOtNewOffsetArrayI(h->subTableDesc->initFunc,
                                      h->subTableDesc->classSize,
                                      begin, b, h->subTableCount);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
static void
TsOtLookup_done(TsOtLookup *h)
{
    TsOtDeleteArrayI(h->subTable, h->subTableDesc->doneFunc,
                     h->subTableDesc->classSize, h->subTableCount);
}
#endif

TsUInt16
TsOtLookup_flags(TS_CONST TsOtTableRef(TsOtLookup))
{
#ifdef OT_MALLOC_TABLE_MODEL
    return(h->lookupFlag);
#else
    b += 2;
    return TS_GETW(b);
#endif
}

TsUInt16
TsOtLookup_type(TS_CONST TsOtTableRef(TsOtLookup))
{
#ifdef OT_MALLOC_TABLE_MODEL
    return(h->lookupType);
#else
    return TS_GETW(b);
#endif
}

TsResult
TsOtLookup_apply(TsOtTableRef(TsOtLookup),
                 TsOtWordBlockIter *iter, TsOtTable(TsOtLookupList) *llist
                 TsOtOptArg(TS_CONST TsOtSubTableDescMap m))
{
    TsByte *n;
    TsIndex i;
    TsSize size;

    TsOtBeInitialize1(TsOtLookup, (TsOtSubTableDesc *)m);

#ifdef OT_MALLOC_TABLE_MODEL
    size = h->subTableDesc->classSize;
#else
    size = TsOtSizeOf(TsOtOffset);
#endif
    for (i = 0, n = (TsByte *)h->subTable; i < h->subTableCount; i++, n += size)
    {
#ifdef OT_MALLOC_TABLE_MODEL
        if (h->subTableDesc->applyFunc(n, iter, llist) == TsOtSTR_LOCATED)
#else
        if (h->subTableDesc->applyFunc(begin + TS_GETW(n), iter, llist) == TsOtSTR_LOCATED)
#endif
        {
            break;
        }
    }
    return(TS_OK);
}

static TsUInt8
TsOtDeviceTable_valuesPerWord(TsUInt16 deltaFormat)
{
    TsUInt8 vpw;
    switch (deltaFormat)
    {
    case 1: vpw = 8; break;
    case 2: vpw = 4; break;
    case 3: vpw = 2; break;
    default:
        vpw = 1;    /* avoid a divide by zero */
        TS_OT_MALFORMED_TABLE("TsOtDeviceTable_valuesPerWord", "Unknown delta format");
        break;
    }
    return(vpw);
}

static TsUInt16
TsOtDeviceTable_arrayLength(TsUInt16 startSize,
                            TsUInt16 endSize, TsUInt16 deltaFormat)
{
    TsUInt8 vpw;
    vpw = TsOtDeviceTable_valuesPerWord(deltaFormat);
    return((endSize - startSize + vpw) / vpw);
}

TsUInt8 *
TsOtDeviceTable_init(TsOtDeviceTable *h, TsUInt8 *begin, TsUInt8 *b)
{
    TsUInt16 arrayLength;

    h->startSize = TS_COPYW(b);
    h->endSize = TS_COPYW(b);
    h->deltaFormat = TS_COPYW(b);
    arrayLength = TsOtDeviceTable_arrayLength(h->startSize, h->endSize,
                                              h->deltaFormat);
    h->deltaValue = TsOtNewArray(TsUInt16, begin, b, arrayLength);
    return(b);
}

#ifdef OT_MALLOC_TABLE_MODEL
TsOtDeviceTable *
TsOtDeviceTable_new(TsUInt8 *b)
{
    TsOtBeginNew(TsOtDeviceTable);

    return(h);
}

void
TsOtDeviceTable_done(TsOtDeviceTable *h)
{
    TsUInt16 arrayLength;
    arrayLength = TsOtDeviceTable_arrayLength(h->startSize, h->endSize,
                                              h->deltaFormat);
    TsOtDeleteArray(h->deltaValue, TsUInt16, arrayLength);
}

void
TsOtDeviceTable_delete(TsOtDeviceTable *h)
{
    TsOtDeviceTable_done(h);
    TS_SET_MEMSTR(NULL, "TsOtDeviceTable_delete");
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
}
#endif

static TsInt16
TsOtDeviceTable_getAdjust(TS_CONST TsOtDeviceTable *h, TsUInt16 ppem)
{
    TsInt16 adjust;
    adjust = 0;

    if ((h->startSize <= ppem) && (ppem <= h->endSize))
    {
        TsUInt8 vpw;
        TsUInt16 offset;
        TsIndex index;
        TsIndex position;
        TsUInt16 delVal;

        vpw = TsOtDeviceTable_valuesPerWord(h->deltaFormat);

        offset = ppem - h->startSize;

        index = offset / vpw;

        position = offset % vpw;

        delVal = TsOtArrayOfVal(h->deltaValue, index, TsOtSizeOf(TsUInt16));

        switch (h->deltaFormat)
        {
        case 1:
            {
                static TS_CONST TsInt8 val2[4] = { 0, 1, -2, -1 };
                adjust = val2[(delVal >> (14 - (position * 2))) & 0x3];
                break;
            }
        case 2:
            {
                static TS_CONST TsInt8 val4[16] =
                    { 0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1 };
                adjust = val4[(delVal >> (12 - (position * 4))) & 0xf];
                break;
            }
        case 3:
            {
                adjust = (TsInt8)((delVal >> (8 - (position * 8))) & 0xff);
                break;
            }
        default:
            break;
        }
    }
    return(adjust);
}

TsInt16
TsOtDeviceTable_get(TsOtTableRef(TsOtDeviceTable), TsUInt16 ppem)
{
    TsOtInitialize(TsOtDeviceTable);

    return(TsOtDeviceTable_getAdjust(h, ppem));
}

#ifdef TS_OT_DUMP

static void
TsOtLookupOrder_dump(TsOtTableRef(TsOtLookupOrder));

static void
TsOtLangSys_dump(TsOtTableRef(TsOtLangSys));

static void
TsOtLangSysRecord_dump(TsOtBTableRef(TsOtLangSysRecord));

static void
TsOtScript_dump(TsOtTableRef(TsOtScript));

static void
TsOtFeatureParams_dump(TsOtTableRef(TsOtFeatureParams));

static void
TsOtFeature_dump(TsOtTableRef(TsOtFeature));

static void
TsOtLookup_dump(TsOtTableRef(TsOtLookup)
                TsOtOptArg(TS_CONST TsOtSubTableDescMap m));

static void
TsOtScriptRecord_dump(TsOtBTableRef(TsOtScriptRecord));

static void
TsOtFeatureRecord_dump(TsOtBTableRef(TsOtFeatureRecord));

static void
TsOtLookupOrder_dump(TsOtTableRef(TsOtLookupOrder))
{
    TsOtInitialize(TsOtLookupOrder);

    TS_UNUSED_PARAMETER(h);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtLookupOrder_dump");
}

static void
TsOtLangSys_dump(TsOtTableRef(TsOtLangSys))
{
    TsIndex i;

    TsOtBeInitialize(TsOtLangSys);

    if (h->lookupOrder != 0)
    {
        TS_OT_PRINT(("LangSys lookup order:\n"));
        TsOtLookupOrder_dump(TsOtOffsetVRef(h->lookupOrder));
    }
    if (h->reqFeatureIndex != TsOt_noReqFeatureIndex)
    {
        TS_OT_PRINT(("LangSys required feature index %u\n", h->reqFeatureIndex));
    }
    else
    {
        TS_OT_PRINT(("LangSys NO required feature\n"));
    }
    TS_OT_PRINT(("LangSys features (%u): ", h->featureCount));
    for (i = 0; i < h->featureCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->featureIndex,
                                           i, TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
}

static void
TsOtLangSysRecord_dump(TsOtBTableRef(TsOtLangSysRecord))
{
    TsChar tstr[5], *tstrp;
    TsOtInitialize(TsOtLangSysRecord);
    tstrp = TsTag_toString(TS_MAKET(h->langSysTag), tstr);
    TS_OT_PRINT(("\tLangSys %s\n", tstrp));
    TsOtLangSys_dump(TsOtOffsetSRef(h->langSys));
}

static void
TsOtScript_dump(TsOtTableRef(TsOtScript))
{
    TsIndex i;

    TsOtBeInitialize(TsOtScript);

    if (h->defaultLangSys != 0)
    {
        TS_OT_PRINT(("Default language system:\n"));
        TsOtLangSys_dump(TsOtOffsetVRef(h->defaultLangSys));
    }
    else
    {
        TS_OT_PRINT(("No default lang sys\n"));
    }
    TS_OT_PRINT(("Script lang sys records, count = %u\n", h->langSysCount));
    for (i = 0; i < h->langSysCount; i++)
    {
        TsOtLangSysRecord_dump(TsOtArrayOfRef(h->langSysRecord, i, TsOtSizeOf(TsOtLangSysRecord)) TsOtOptArg(begin));
    }
}

static void
TsOtScriptRecord_dump(TsOtBTableRef(TsOtScriptRecord))
{
    TsChar tstr[5], *tstrp;
    TsOtInitialize(TsOtScriptRecord);
    tstrp = TsTag_toString(TS_MAKET(h->scriptTag), tstr);
    TS_OT_PRINT(("\tScript %s\n", tstrp));
    TsOtScript_dump(TsOtOffsetSRef(h->script));
}

void
TsOtScriptList_dump(TsOtTableRef(TsOtScriptList))
{
    TsIndex i;
    TsOtBeInitialize(TsOtScriptList);
    TS_OT_PRINT(("ScriptList, script count = %u\n", h->scriptCount));
    for (i = 0; i < h->scriptCount; i++)
    {
        TsOtScriptRecord_dump(TsOtArrayOfRef(h->scriptRecord, i, TsOtSizeOf(TsOtScriptRecord)) TsOtOptArg(begin));
    }
}

static void
TsOtFeatureParams_dump(TsOtTableRef(TsOtFeatureParams))
{
    TsOtInitialize(TsOtFeatureParams);
    TS_UNUSED_PARAMETER(h);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtFeatureParams_dump");
}

static void
TsOtFeature_dump(TsOtTableRef(TsOtFeature))
{
    TsIndex i;

    TsOtBeInitialize(TsOtFeature);

    if (h->featureParams != 0)
    {
        TsOtFeatureParams_dump(TsOtOffsetVRef(h->featureParams));
    }
    else
    {
        TS_OT_PRINT(("No feature params\n"));
    }
    TS_OT_PRINT(("Lookup List Indices: "));
    for (i = 0; i < h->lookupCount; i++)
    {
        TS_OT_PRINT(("%u ", TsOtArrayOfVal(h->lookupListIndex, i,
                                           TsOtSizeOf(TsUInt16))));
    }
    TS_OT_PRINT(("\n"));
}

static void
TsOtFeatureRecord_dump(TsOtBTableRef(TsOtFeatureRecord))
{
    TsChar tstr[5], *tstrp;
    TsOtInitialize(TsOtFeatureRecord);
    tstrp = TsTag_toString(TS_MAKET(h->featureTag), tstr);
    TS_OT_PRINT(("\tFeature %s\n", tstrp));
    TsOtFeature_dump(TsOtOffsetSRef(h->feature));
}

void
TsOtFeatureList_dump(TsOtTableRef(TsOtFeatureList))
{
    TsIndex i;

    TsOtBeInitialize(TsOtFeatureList);

    TS_OT_PRINT(("FeatureList, feature count = %u\n", h->featureCount));
    for (i = 0; i < h->featureCount; i++)
    {
        TsOtFeatureRecord_dump(TsOtArrayOfRef(h->featureRecord, i, TsOtSizeOf(TsOtFeatureRecord)) TsOtOptArg(begin));
    }
}

void
TsOtLookupList_dump(TsOtTableRef(TsOtLookupList)
                    TsOtOptArg(TS_CONST TsOtSubTableDescMap m))
{
    TsIndex i;

    TsOtBeInitialize1(TsOtLookupList, NULL);

    TS_OT_PRINT(("Lookup List, lookup count = %u\n", h->lookupCount));
    for (i = 0; i < h->lookupCount; i++)
    {
        TsOtLookup_dump(TsOtOffsetPRef(h->lookup, i) TsOtOptArg(m));
    }
}

static void
TsOtLookup_dump(TsOtTableRef(TsOtLookup)
                TsOtOptArg(TS_CONST TsOtSubTableDescMap m))
{
    TsByte *n;
    TsIndex i;

    TsOtBeInitialize1(TsOtLookup, (TsOtSubTableDesc *)m);
    TsOtCheckInitVoid

    TS_OT_PRINT(("Lookup Type %#8.8x\n", h->lookupType));
    TS_OT_PRINT(("Lookup Flag %#8.8x\n", h->lookupFlag));
    TS_OT_PRINT(("Lookup, subtable count = %u\n", h->subTableCount));
    for (i = 0, n = (TsByte *)h->subTable; i < h->subTableCount; i++)
    {
#ifdef OT_MALLOC_TABLE_MODEL
        h->subTableDesc->dumpFunc(n);
        n += h->subTableDesc->classSize;
#else
        h->subTableDesc->dumpFunc(begin + TS_GETW(n));
        n += TsOtSizeOf(TsOtOffset);
#endif
    }
}

void
TsOtDeviceTable_dump(TsOtTableRef(TsOtDeviceTable))
{
    TsUInt16 i;

    TsOtInitialize(TsOtDeviceTable);

    TS_OT_PRINT(("Device table:\n"));
    TS_OT_PRINT(("\tStart size; %u\n", h->startSize));
    TS_OT_PRINT(("\tEnd size: %u\n", h->endSize));
    TS_OT_PRINT(("\tDelta format: %u\n", h->deltaFormat));
    TS_OT_PRINT(("\tdeltas: "));
    for (i = h->startSize; i <= h->endSize; i++)
    {
        TsInt16 adj;
        adj = TsOtDeviceTable_getAdjust(h, i);
        TS_OT_PRINT(("%d ", adj));
    }
    TS_OT_PRINT(("\n"));
}

#endif /* TS_OT_DUMP */

#ifdef TS_OT_DEBUG

void
print_tabs(TsUInt16 count)
{
    while(count>0)
    {
        TS_OT_TRACE(("    "));
        count--;
    }
}

#endif /* TS_OT_DEBUG */
