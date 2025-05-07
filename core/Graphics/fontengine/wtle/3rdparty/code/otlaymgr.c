/*****************************************************************************
 *
 *  otlaymgr.c - OpenType layout manager implementation.
 *
 *  Copyright (C) 2002, 2008, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"
#include "tsdynarr.h"

#include "otlaymgr.h"
#include "pvotlayo.h"

typedef struct TsOtLayoutEntry_
{
    TsOtFont font;
    TsTag script;
    TsTag langSys;

    TsOtLayout *layout;
} TsOtLayoutEntry;

static TsInt32
TsOtLayoutEntry_compare(void *v1, void *v2)
{
    TsOtLayoutEntry *one, *two;
    one = (TsOtLayoutEntry *)v1;
    two = (TsOtLayoutEntry *)v2;
    if (one->font.compare(one->font.fontData, two->font.fontData) &&
        (one->script == two->script) && (one->langSys == two->langSys))
    {
        return(0);
    }
    else return(-1);
}

static void
TsOtLayoutEntry_done(void *v)
{
    TsOtLayoutEntry *entry;
    entry = (TsOtLayoutEntry *)v;
    if (entry->layout != NULL)
    {
        TsOtLayout_delete(entry->layout);
        entry->layout = NULL;
    }
    entry->font.releaseHandle(entry->font.fontData);
}

struct TsOtLayoutManager_
{
    TsMemMgr *memMgr;
    TsDynamicArray /* <TsOtLayoutEntry> */ layoutEntries;
};



/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */



TsOtLayoutManager *
TsOtLayoutManager_new(TsMemMgr *memMgr)
{
    TsResult result;
    TsOtLayoutManager *lm;

    TS_SET_MEMSTR(memMgr, "TsOtLayoutManager_new");
    lm = TsMemMgr_malloc(memMgr, sizeof(TsOtLayoutManager));
    TS_CLEAR_MEMSTR(memMgr);
    if (lm == NULL)
        return(NULL);

    lm->memMgr = TsMemMgr_copyHandle(memMgr);

    result = TsDynamicArray_initex(&lm->layoutEntries, memMgr, sizeof(TsOtLayoutEntry),
                        NULL, NULL,
                        TsOtLayoutEntry_compare,
                        TsOtLayoutEntry_done);
    if (TS_OK != result)
    {
        TsOtLayoutManager_delete(lm);  /* Note: Klocwork reports 'Unreachable code' here (since TsDynamicArray_initex currently always returns TS_OK) */
        return(NULL);
    }

    return(lm);
}


TsOtLayout *
TsOtLayoutManager_findOtLayout(TsOtLayoutManager *lm, TS_CONST TsOtFont *font,
                               TsTag script, TsTag langSys)
{
    TsOtLayoutEntry entry, *ptr;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(lm);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);

    entry.font = *font;
    entry.script = script;
    entry.langSys = langSys;

    ptr = TsDynamicArray_find(&lm->layoutEntries, &entry);
    if (ptr == NULL)
    {
        TsIndex i;

        /* remember: this could be NULL -- we want to allow that */
        entry.layout = TsOtLayout_new(lm->memMgr, font, script, langSys);

        TS_SET_MEMSTR(lm->memMgr, "TsOtLayoutManager_findOtLayout (grow layoutEntries array)");
        i = TsDynamicArray_append(&lm->layoutEntries, &entry);
        TS_CLEAR_MEMSTR(lm->memMgr);
        if (i < 0)
        {
            if (entry.layout != NULL)
                TsOtLayout_delete(entry.layout);
            return(NULL);
        }
        else
        {
            font->holdHandle(font->fontData);
            return(entry.layout);
        }
    }
    return(ptr->layout);
}


void
TsOtLayoutManager_deleteOtLayout(TsOtLayoutManager *lm, TS_CONST TsOtFont *font,
                                 TsTag script, TsTag langSys)
{
    TsIndex i;
    TsOtLayoutEntry entry;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(lm);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(font);

    entry.font = *font;
    entry.script = script;
    entry.langSys = langSys;

    i = TsDynamicArray_findIndex(&lm->layoutEntries, &entry);
    if (i >= 0)
    {
        TsDynamicArray_remove(&lm->layoutEntries, i);
    }
}


void
TsOtLayoutManager_deleteAllForFont(TsOtLayoutManager *lm, TS_CONST TsOtFont *font)
{
    TsIndex i;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(lm);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(font);

    i = 0;
    while (i < TsDynamicArray_length(&lm->layoutEntries))
    {
        TsOtLayoutEntry *p;
        p = TsDynamicArray_element(&lm->layoutEntries, i);
        if ((p != NULL) && (p->font.compare(p->font.fontData, font->fontData)))
        {
            TsDynamicArray_remove(&lm->layoutEntries, i);
        }
        else
            i++;
    }
}


void
TsOtLayoutManager_deleteAll(TsOtLayoutManager *lm)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(lm);

    TsDynamicArray_clear(&lm->layoutEntries);
    TS_SET_MEMSTR(lm->memMgr, "TsOtLayoutManager_deleteAll (layoutEntries)");
    TsDynamicArray_compact(&lm->layoutEntries);
}


void
TsOtLayoutManager_delete(TsOtLayoutManager *lm)
{
    TsMemMgr *memMgr;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(lm);

    memMgr = lm->memMgr;

    TsDynamicArray_done(&lm->layoutEntries);
    TS_SET_MEMSTR(memMgr, "TsOtLayoutManager_delete");
    TsMemMgr_free(memMgr, lm);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}

/*lint -fpn */ /* turn off checking for NULL pointer issues */
