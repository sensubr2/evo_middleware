/*****************************************************************************
 *
 *  tsfntmgr.c - Implementation of TsFontMgr class.
 *
 *  Copyright (C) 2003-2006, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsfntmgr.h"
#include "pvfntmgr.h"

typedef struct TsFontMap_
{
    TsFontSpec s;
    TsFont *f;
} TsFontMap;

static TsInt32
TsFontMap_compare(void *v1, void *v2)
{
    TsFontMap *m1, *m2;
    m1 = (TsFontMap *)v1;
    m2 = (TsFontMap *)v2;

    if (TsFontSpec_isEqual(&m1->s, &m2->s))
        return(0);

    return(-1);
}

static void
TsFontMap_done(void *v)
{
    TsFontMap *m;
    m = (TsFontMap *)v;
    if (m != NULL)
    {
        TS_STORE_MEMSTR(m->s.resource.memMgr);
        TS_SET_MEMSTR(m->s.resource.memMgr, "TsFontMap_done");
        TsResource_done(&m->s.resource);
        TS_RESTORE_MEMSTR(m->s.resource.memMgr)
        TsFont_releaseHandle(m->f);
    }
}

static void
TsFontMgr_eventHandler(TS_CONST void *fmObj, TS_CONST void *sender, TsEvent event, TS_CONST void *data)
{
    if ((NULL == fmObj) || (NULL == sender))
        return;

    switch (event)
    {
    case TS_EVENT_MEMMGR_HEAP_FULL:
    case TS_EVENT_MEMMGR_HEAP_RESIZE:
    case TS_EVENT_MEMMGR_HEAP_REDUCE:
        /*TS_PRINTF_DEBUG(("TsFontMgr_eventHandler got an event.\n"));*/
        break;
    default:
        TS_PRINTF_DEBUG(("TsFontMgr_eventHandler got an unexpected event.\n"));
        return;
    }

    /* This function does not yet attempt to recover memory.

       Idea: For each TsFont in the TsFontMgr's list, see if the only
             this referencing the font is the font manager, if so
             release any opentype tables that are being held on to
             by the font.
    */

    TS_UNUSED_PARAMETER(data); /* lint */
}

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsFontMgr *
TsFontMgr_newex(TsMemMgr *memMgr, TsFontEngineMgr *mgr)
{
    TsResult result;
    TsFontMgr *fm;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(mgr)

    TS_SET_MEMSTR(memMgr, "TsFontMgr_newex");
    fm = TsMemMgr_malloc(memMgr, sizeof(TsFontMgr));
    TS_CLEAR_MEMSTR(memMgr);

    TS_RETURN_NULL_IF_NULL(fm);

    fm->memMgr = TsMemMgr_copyHandle(memMgr);
    fm->refCount = 0;
    fm->engines = TsFontEngineMgr_copyHandle(mgr);

    result = TsDynamicArray_initex(&fm->fonts, memMgr, sizeof(TsFontMap),
                                    NULL,
                                    NULL,
                                    TsFontMap_compare,
                                    TsFontMap_done);

    if (memMgr != NULL)
    {
        result = TsMemMgr_registerObserver(memMgr, (void *)fm, TS_OBSERVER_PRIORITY_FONTMGR, TsFontMgr_eventHandler);
        if (TS_OK != result)
        {
            TS_PRINTF_DEBUG(("Failed to register with mem mgr object.\n"));
        }
    }

#ifdef TS_USE_EXTERNAL_USERDATA
    fm->externalUserData.deleteIt = NULL;
    fm->externalUserData.pRefCount = NULL;

    if (result == TS_OK)
    {
        result = TsExternalUserData_init(TsObjectId_TsFontMgr, (void*)fm,
                                        &fm->externalUserData);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    if (TS_IS_ERROR(result))
    {
        TsFontMgr_delete(fm);
        return (NULL);
    }

    return(TsFontMgr_copyHandle(fm));
}


TsFontMgr *
TsFontMgr_new(TsFontEngineMgr *mgr)
{
    return(TsFontMgr_newex(NULL, mgr));
}

void
TsFontMgr_delete(TsFontMgr *fm)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(fm);

    if (fm->refCount <= 1)
    {
        TsMemMgr *memMgr;
        memMgr = fm->memMgr;

        TS_DELETE_EXTERNAL_USERDATA(fm);
        TS_SET_MEMSTR(memMgr, "TsFontMgr_delete (font array)");
        TsDynamicArray_done(&fm->fonts);
        TsFontEngineMgr_releaseHandle(fm->engines);
        TS_SET_MEMSTR(memMgr, "TsFontMgr_delete");
        TsMemMgr_free(memMgr, fm);
        TsMemMgr_releaseHandle(memMgr);
        TS_CLEAR_MEMSTR(memMgr);
    }
    else
    {
        fm->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(fm);
    }
}


TsFontMgr *
TsFontMgr_copyHandle(TsFontMgr *fm)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fm);

    fm->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(fm);

    return (fm);
}

void
TsFontMgr_releaseHandle(TsFontMgr *fm)
{
    TsFontMgr_delete(fm);
}

void
TsFontMgr_removeAll(TsFontMgr *fm)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(fm);

    TS_SET_MEMSTR(fm->memMgr, "TsFontMgr_removeAll");

    TsDynamicArray_clear(&fm->fonts);
    /*
     * done_func called by clear(), remove(), removeLast(), done(), delete()
     */
    TsDynamicArray_compact(&fm->fonts);

    TS_CLEAR_MEMSTR(fm->memMgr);
}


TsResult
TsFontMgr_addFont(TsFontMgr *fm, TsFontSpec spec, TsFont *font)
{
    TsResult result;
    TsFontMap m;
    m.s = spec;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fm);

    result = TsResource_copy(&m.s.resource, &spec.resource);
    if(result != TS_OK)
        return result;

    TS_SET_MEMSTR(fm->memMgr, "TsFontMgr_addFont");
    m.f = TsFont_copyHandle(font);
    if (TsDynamicArray_append(&fm->fonts, &m) < 0)
    {
        TsFontMap_done(&m);
        return(TS_ERR_MALLOC_FAIL);
    }

    TS_CLEAR_MEMSTR(fm->memMgr);

    return (TS_OK);
}

/*lint -e{818} suppress "Pointer parameter 'Symbol' (Location) could be declared ptr to const" */
TsResult
TsFontMgr_removeFont(TsFontMgr *fm, TsFont *font)
{
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fm);

    TS_SET_MEMSTR(fm->memMgr, "TsFontMgr_removeFont");

    for (i = 0; i < TsDynamicArray_length(&fm->fonts); i++)
    {
        TsFontMap *mp;

        mp = TsDynamicArray_element(&fm->fonts, i);
        if (mp == NULL)
        {
            TS_CLEAR_MEMSTR(fm->memMgr)
            return(TS_ERR);
        }
        if (mp->f == font)
        {
            TsDynamicArray_remove(&fm->fonts, i);
            TS_CLEAR_MEMSTR(fm->memMgr);
            return(TS_OK);
        }
    }

    TS_CLEAR_MEMSTR(fm->memMgr);

    return(TS_ERR_FM_INVALID_FONTID);
}

static TsFont *
TsFontMgr_createFont(TS_CONST TsFontMgr *fm, TsFontSpec spec)
{
    TsIndex i;
    TsLength num;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fm)

    num = TsFontEngineMgr_numEngines(fm->engines);

    for (i = 0; i < num; i++)
    {
        TsFontEngine *eng;
        TsFont *font;

        eng = TsFontEngineMgr_engine(fm->engines, i);

        font = TsFontEngine_createFont(eng, spec);
        if (font != NULL)
        {
            return font;
        }
    }
    return(NULL);
}

TsFont *
TsFontMgr_getFont(TsFontMgr *fm, TsFontSpec spec)
{
    TsFontMap m, *mp;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fm);

    m.s = spec;

    mp = TsDynamicArray_find(&fm->fonts, &m);
    if (mp != NULL)
    {
        return (TsFont_copyHandle(mp->f));
    }
    else
    {
        TsResult result;
        TsFont *fp;
        fp = TsFontMgr_createFont(fm, spec);
        if (fp == NULL)
        {
            return(NULL);
        }

        if(TsFont_isCFRFont(fp))
        {
            TsFont *fpR;
            TsSize len = TsFont_getNameLength(fp) + 1;
            TsChar *str = TsMemMgr_calloc(fm->memMgr, len, sizeof(TsChar));
            if (str == NULL)
            {
                TS_CLEAR_MEMSTR(fm->memMgr);
                return(NULL);
            }

            TsFont_getName(fp, len, str);
            fpR = TsFontMgr_getFontByName(fm, str);
            TsMemMgr_free(fm->memMgr, str);

            if(fpR != NULL)
            {
                TsFont_delete(fp);
                return fpR;
            }
        }

        result = TsFontMgr_addFont(fm, spec, fp);
        if (result != TS_OK)
        {
            TsFont_delete(fp);
            return(NULL);
        }

        return (fp);
    }
}

TsFont *
TsFontMgr_getFontByName(TS_CONST TsFontMgr *fm, TS_CONST TsChar *name)
{
    TsSize len;
    TsChar *str;
    TsIndex i;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fm);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(name);

    TS_SET_MEMSTR(fm->memMgr, "TsFontMgr_getFontByName");

    len = TS_STRLEN(name) + 1;
    str = TsMemMgr_calloc(fm->memMgr, len, sizeof(TsChar));
    if (str == NULL)
    {
        TS_CLEAR_MEMSTR(fm->memMgr);
        return(NULL);
    }

    for (i = 0; i < TsDynamicArray_length(&fm->fonts); i++)
    {
        TsFontMap *mp;
        TsSize len1;

        mp = TsDynamicArray_element(&fm->fonts, i);
        if (mp == NULL)
        {
            TsMemMgr_free(fm->memMgr, str);
            TS_CLEAR_MEMSTR(fm->memMgr);
            return(NULL);
        }

        len1 = TsFont_getName(mp->f, len, str);

        if ((TS_STRCMP(name, str) == 0) && ((len1 + 1) == len))
        {
            TsMemMgr_free(fm->memMgr, str);
            TS_CLEAR_MEMSTR(fm->memMgr);
            return(TsFont_copyHandle(mp->f));
        }
    }
    TsMemMgr_free(fm->memMgr, str);

    TS_CLEAR_MEMSTR(fm->memMgr);

    return(NULL);
}

TsExternalUserData *
TsFontMgr_getExternalUserdata(TsFontMgr *fm)
{
    TS_RETURN_EXTERNAL_USERDATA(fm);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
