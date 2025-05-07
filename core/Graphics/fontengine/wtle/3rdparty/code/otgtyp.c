/*****************************************************************************
 *
 *  otgtyp.c - OpenType layout Glyph TYPographical table header implementation.
 *
 *  Copyright (C) 2002, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"

#include "otcommon.h"
#include "otgtyp.h"
#include "otscript.h"
#include "otutil.h"

struct TsOtGTYPHeader_
{
#ifdef OT_MALLOC_TABLE_MODEL
    TsOtSubTableDesc *map;
#endif

    TsFixed version;
    TsOtOffsetS(TsOtScriptList) scriptList;
    TsOtOffsetS(TsOtFeatureList) featureList;
    TsOtOffsetS(TsOtLookupList) lookupList;
};

/* ========================================================================= */

/*lint -esym(715, m) */
static TsUInt8 *
TsOtGTYPHeader_init(TsOtGTYPHeader *h, TsUInt8 *begin, TsUInt8 *b,
                    TS_CONST TsOtSubTableDescMap m, int mapLen)
{
    TsOtOffset scriptList;
    TsOtOffset featureList;
    TsOtOffset lookupList;

    h->version = TS_COPYL(b);
    scriptList = TS_COPYW(b);
    featureList = TS_COPYW(b);
    lookupList = TS_COPYW(b);

    if ((scriptList == 0) || (featureList == 0) || (lookupList == 0))
    {
        TS_MEMSET(&h->scriptList, 0, sizeof(h->scriptList));
        TS_MEMSET(&h->featureList, 0, sizeof(h->featureList));
        TS_MEMSET(&h->lookupList, 0, sizeof(h->lookupList));
        return(NULL);
    }
#ifdef OT_MALLOC_TABLE_MODEL
    TS_SET_MEMSTR(NULL, "TsOtGTYPHeader_init");
    h->map = TsMemMgr_malloc(NULL, sizeof(TsOtSubTableDesc) * mapLen);
    TS_CLEAR_MEMSTR(NULL);
    if (h->map == NULL)
    {
        TS_MEMSET(&h->scriptList, 0, sizeof(h->scriptList));
        TS_MEMSET(&h->featureList, 0, sizeof(h->featureList));
        TS_MEMSET(&h->lookupList, 0, sizeof(h->lookupList));
        return(NULL);
    }
    TS_MEMCPY(h->map, m, sizeof(TsOtSubTableDesc) * mapLen);

    m = h->map;
#else
    TS_UNUSED_PARAMETER(mapLen); /* silence Lint warning */
    TS_UNUSED_PARAMETER(m);      /* silence gcc 4.3.2 warning */
#endif

    TsOtOffsetObject(TsOtScriptList, h->scriptList, begin, scriptList);
    TsOtOffsetObject(TsOtFeatureList, h->featureList, begin, featureList);
    TsOtOffsetObject1(TsOtLookupList, h->lookupList, begin, lookupList, m);

    return(b);
}
/*lint +esym(715, m) */

TsOtHeader(TsOtGTYPHeader) *
TsOtGTYPHeader_new(TsOtGTYPTable *b, TsMemMgr *memMgr, TS_CONST TsOtSubTableDescMap m, int mapLen)
{
#ifdef OT_MALLOC_TABLE_MODEL
    TsOtBeginNew2(TsOtGTYPHeader, m, mapLen);

    if (b == NULL)
    {
        TS_SET_MEMSTR(NULL, "TsOtGTYPHeader_new");
        TsMemMgr_free(NULL, h);
        TS_CLEAR_MEMSTR(NULL);
        return(NULL);
    }
    return(h);
#else
    TsOtGTYPBase *base;

    TsOtBeInitialize2(TsOtGTYPHeader, m, mapLen);

    if (b == NULL)
    {
        return(NULL);
    }
    TS_SET_MEMSTR(memMgr, "TsOtGTYPHeader_new");
    base = TsMemMgr_malloc(memMgr, sizeof(TsOtGTYPBase));
    TS_CLEAR_MEMSTR(memMgr);
    if (base == NULL)
    {
        return(NULL);
    }
    base->memMgr = TsMemMgr_copyHandle(memMgr);
    base->base = begin;
    TS_SET_MEMSTR(memMgr, "TsOtGTYPHeader_new");
    base->map = TsMemMgr_malloc(memMgr, sizeof(TsOtSubTableDesc) * mapLen);
    TS_CLEAR_MEMSTR(memMgr);
    if (base->map == NULL)
    {
        TsMemMgr_releaseHandle(base->memMgr);
        TS_SET_MEMSTR(memMgr, "TsOtGTYPHeader_new");
        TsMemMgr_free(memMgr, base);
        TS_CLEAR_MEMSTR(memMgr);
        return(NULL);
    }
    TS_MEMCPY(base->map, m, sizeof(TsOtSubTableDesc) * mapLen);

    return(base);
#endif
}

TsOtTable(TsOtScript) *
TsOtGTYPHeader_findScript(TsOtTableRef(TsOtGTYPHeader), TsOtTag *script)
{
    TsOtTable(TsOtScript) *s;
    TsOtTag otScript = 0;

    TsOtBeInitialize2(TsOtGTYPHeader, NULL, 0);

    switch(*script)
    {
        case TsTag_beng:
            otScript = TsTag_bng2;
            break;
        case TsTag_deva:
            otScript = TsTag_dev2;
            break;
        case TsTag_gujr:
            otScript = TsTag_gjr2;
            break;
        case TsTag_guru:
            otScript = TsTag_gur2;
            break;
        case TsTag_knda:
            otScript = TsTag_knd2;
            break;
        case TsTag_mlym:
            otScript = TsTag_mlm2;
            break;
        case TsTag_orya:
            otScript = TsTag_ory2;
            break;
        case TsTag_telu:
            otScript = TsTag_tel2;
            break;
        case TsTag_taml:
            otScript = TsTag_tml2;
            break;
        default:
            otScript = *script;
            break;
    }

    s = TsOtScriptList_find(TsOtOffsetSRef(h->scriptList), otScript);

    if(s != NULL)
    {
        *script = otScript;
    }
    else if(otScript != *script)
    {
        s = TsOtScriptList_find(TsOtOffsetSRef(h->scriptList), *script);
    }

    if (s == NULL)
    {
        s = TsOtScriptList_find(TsOtOffsetSRef(h->scriptList), TsTag_DFLT);
    }
    return(s);
}

TsOtTable(TsOtScript) *
TsOtGTYPHeader_firstScript(TsOtTableRef(TsOtGTYPHeader))
{
    TsOtBeInitialize2(TsOtGTYPHeader, NULL, 0);

    return(TsOtScriptList_first(TsOtOffsetSRef(h->scriptList)));
}

TsOtTable(TsOtFeatureList) *
TsOtGTYPHeader_getFeatureList(TsOtTableRef(TsOtGTYPHeader))
{
    TsOtBeInitialize2(TsOtGTYPHeader, NULL, 0);

    return(TsOtOffsetSRef(h->featureList));
}

TsOtTable(TsOtFeatureRecord) *
TsOtGTYPHeader_getFeatureRecord(TsOtTableRef(TsOtGTYPHeader), TsUInt16 index)
{
    TsOtBeInitialize2(TsOtGTYPHeader, NULL, 0);

    return(TsOtFeatureList_getRecord(TsOtOffsetSRef(h->featureList), index));
}

TsOtTable(TsOtLookupList) *
TsOtGTYPHeader_getLookupList(TsOtTableRef(TsOtGTYPHeader))
{
    TsOtBeInitialize2(TsOtGTYPHeader, NULL, 0);

    return(TsOtOffsetSRef(h->lookupList));
}

void
TsOtGTYPHeader_delete(TsOtHeaderRef(TsOtGTYPHeader))
{
#ifdef OT_MALLOC_TABLE_MODEL
    TsOtScriptList_done(&h->scriptList);

    TsOtFeatureList_done(&h->featureList);

    TsOtLookupList_done(&h->lookupList);

    TS_SET_MEMSTR(NULL, "TsOtGTYPHeader_delete");
    TsMemMgr_free(NULL, h->map);
    TsMemMgr_free(NULL, h);
    TS_CLEAR_MEMSTR(NULL);
#else
    TsMemMgr *memMgr;
    memMgr = b->memMgr;
    TS_SET_MEMSTR(memMgr, "TsOtGTYPHeader_delete");
    TsMemMgr_free(memMgr, b->map);
    TsMemMgr_free(memMgr, b);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
#endif
}

#ifdef TS_OT_DUMP

void
TsOtGTYPHeader_dump(TsOtTableRef(TsOtGTYPHeader)
                    TsOtOptArg(TS_CONST TsOtSubTableDescMap m))
{
    TsOtBeInitialize2(TsOtGTYPHeader, NULL, 0);

    TS_OT_PRINT_VERSION(h->version);

    TsOtScriptList_dump(TsOtOffsetSRef(h->scriptList));

    TsOtFeatureList_dump(TsOtOffsetSRef(h->featureList));

    TsOtLookupList_dump(TsOtOffsetSRef(h->lookupList) TsOtOptArg(m));
}

#endif /* TS_OT_DUMP */
