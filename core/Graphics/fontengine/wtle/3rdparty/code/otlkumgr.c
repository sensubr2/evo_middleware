/*****************************************************************************
 *
 *  otlkumgr.c - OpenType Lookup manager implementation.
 *
 *  Copyright (C) 2002, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"
#include "tsdynarr.h"

#include "otlkumgr.h"
#include "otutil.h"

typedef struct TsOtLMData_
{
    TsOtTag  featureTag;
    TsUInt16 lookupIndex;
} TsOtLMData;

static TsInt32
TsOtLMData_compare(void *v1, void *v2)
{
    TsInt32 res;
    TsOtLMData *one, *two;
    one = (TsOtLMData *)v1;
    two = (TsOtLMData *)v2;
    res = (TsInt32)one->lookupIndex - (TsInt32)two->lookupIndex;
    if (res == 0)
    {
        if (one->featureTag >= two->featureTag)
        {
            return( (TsInt32)(one->featureTag - two->featureTag));
        }
        else
        {
            return(-(TsInt32)(two->featureTag - one->featureTag));
        }
    }
    else
    {
        return(res);
    }
}

struct TsOtLookupManager_
{
    TsDynamicArray /* <TsOtLMData> */  lmdata;
    TsMemMgr *memMgr;
};

TsOtLookupManager *
TsOtLookupManager_new(TsMemMgr *memMgr)
{
    TsOtLookupManager *lm;

    TS_SET_MEMSTR(memMgr, "TsOtLookupManager_new");
    lm = TsMemMgr_malloc(memMgr, sizeof(TsOtLookupManager));
    TS_CLEAR_MEMSTR(memMgr);
    if (lm == NULL)
        return(NULL);
    lm->memMgr = TsMemMgr_copyHandle(memMgr);

    if (TS_OK != TsDynamicArray_initex(&lm->lmdata, memMgr, sizeof(TsOtLMData), NULL, NULL,
                        TsOtLMData_compare, NULL))
    {
        TsMemMgr_releaseHandle(lm->memMgr); /* Note: Klocwork reports 'Unreachable code' here (since TsDynamicArray_initex currently always returns TS_OK) */
        TsMemMgr_free(memMgr, lm);
        lm = NULL;
    }

    return(lm);
}

TsResult
TsOtLookupManager_insert(TsOtLookupManager *lm, TsUInt16 index, TsOtTag feat)
{
    TsIndex i;
    TsOtLMData data;
    data.featureTag = feat;
    data.lookupIndex = index;
    TS_SET_MEMSTR(lm->memMgr, "TsOtLookupManager_insert (grow lmdata array)");
    i = TsDynamicArray_insert(&lm->lmdata, &data);
    TS_CLEAR_MEMSTR(lm->memMgr);
    if (i >= 0)
    {
        /* I don't know if this is necessary, but, if the lookup index
           might already be in the list and not set to REQD, and the one
           to be set in this call is flagged as REQD, then maybe I should
           set the one in the list to REQD ??  That's what this code does.
        */
#ifdef TS_OT_DEBUG_VERBOSE
        {
            TsOtLMData *d = TsDynamicArray_element(&lm->lmdata, i);
            if ((d != NULL) && (d->featureTag != feat))
            {
                TsChar tstr[5], tttr[5];
                TS_OT_TRACE(("****** setting %s -- lookup %d already set as %s\n", TsTag_toString(feat, tttr), index, TsTag_toString(d->featureTag, tstr)));
                /*d->featureTag = feat;*/
            }
        }
#endif
#ifdef NO_LONGER_NEEDED_QUESTION
        if (feat == TsTag_REQD)
        {
            TsOtLMData *d = TsDynamicArray_element(&lm->lmdata, i);
            if ((d != NULL) && (d->featureTag != TsTag_REQD))
            {
                d->featureTag = TsTag_REQD;
            }
        }
#endif
        return(TS_OK);
    }
    else return(TS_ERR);
}

TsLength
TsOtLookupManager_count(TS_CONST TsOtLookupManager *lm)
{
    return(TsDynamicArray_length(&lm->lmdata));
}

TsUInt16
TsOtLookupManager_lookup(TS_CONST TsOtLookupManager *lm, TsUInt16 i)
{
    TsOtLMData *d = TsDynamicArray_element(&lm->lmdata, i);
    if (d != NULL)
        return(d->lookupIndex);
    else
        return(0xffff);
}

TsOtTag
TsOtLookupManager_feature(TS_CONST TsOtLookupManager *lm, TsUInt16 i)
{
    TsOtLMData *d = TsDynamicArray_element(&lm->lmdata, i);
    if (d != NULL)
        return(d->featureTag);
    else
        return(TsTag_NONE);
}

void
TsOtLookupManager_clear(TsOtLookupManager *lm)
{
    TsDynamicArray_clear(&lm->lmdata);
}

void
TsOtLookupManager_delete(TsOtLookupManager *lm)
{
    TsMemMgr *memMgr;

    memMgr = lm->memMgr;

    TS_SET_MEMSTR(memMgr, "TsOtLookupManager_delete (lmdata array)");
    TsDynamicArray_done(&lm->lmdata);
    TS_SET_MEMSTR(memMgr, "TsOtLookupManager_delete");
    TsMemMgr_free(memMgr, lm);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}
