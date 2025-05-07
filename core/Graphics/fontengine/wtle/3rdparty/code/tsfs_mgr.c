/*****************************************************************************
 *
 *  tsfs_mgr.c - Implementation of TsFontStyleMgr class.
 *
 *  Copyright (C) 2005, 2008, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsfs_mgr.h"
#include "pvfs_mgr.h"

static TsInt32
TsFontStyleRef_compare(void *v1, void *v2)
{
    TsFontStyle *fs1, **fs2;

    fs1 = (TsFontStyle *)v1;
    fs2 = (TsFontStyle **)v2;

    if (TsFontStyle_compare(fs1, *fs2))
        return(0);
    else
        return(-1);
}

static void
TsFontStyleRef_done(void *v)
{
    TsFontStyle **pp;
    pp = (TsFontStyle **)v;
    TsFontStyle_releaseHandle(*pp);
}

static void
TsFontStyleMgr_eventHandler(TS_CONST void *fsmObj, TS_CONST void *sender, TsEvent event, TS_CONST void *data)
{
    TsInt32 i;
    TsSize initSize, currSize, bytesFreed;
    TsMemMgrMessageData *md;
    TsFontStyleMgr *fsm;
    TsFontStyle **fsh;
    TsMemMgr *mgr;

    if ((NULL == fsmObj) || (NULL == sender))
        return;

    switch (event)
    {
    case TS_EVENT_MEMMGR_HEAP_FULL:
    case TS_EVENT_MEMMGR_HEAP_RESIZE:
    case TS_EVENT_MEMMGR_HEAP_REDUCE:
        break;
    default:
        TS_PRINTF_DEBUG(("TsFontStyleMgr_eventHandler got an unexpected event.\n"));
        return;
    }

    md = (TsMemMgrMessageData *)data;
    fsm = (TsFontStyleMgr *)fsmObj;
    mgr = (TsMemMgr *)sender;

    initSize = TsMemMgr_getHeapUsed(mgr);

    /* method of operation:
     *     Loop over the font styles in the list. For each one, if the reference
     *     count is 1 (i.e. no one is referencing it) then
     *     remove the fontstyle from the list. Stop if the amount of memory gained
     *     gets to the amount needed. */
    i = 0;
    while (i < TsDynamicArray_length(&fsm->fontStyles))
    {
        fsh = TsDynamicArray_element(&fsm->fontStyles, i);
        if ((fsh == NULL) || (*fsh == NULL))
            return;

        if ((*fsh)->refCount <= 1)
        {
            TsDynamicArray_remove(&fsm->fontStyles, i);
            currSize = TsMemMgr_getHeapUsed(mgr);
            bytesFreed = initSize - currSize;
            if ((!md->freeMaximumPossible) && (bytesFreed >= md->bytesNeeded))
                break;
        }
        else
            i++;
    }
}

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsFontStyleMgr *
TsFontStyleMgr_newex(TsMemMgr *memMgr)
{
    TsResult result;
    TsFontStyleMgr *fm;

    TS_SET_MEMSTR(memMgr, "TsFontStyleMgr_newex");
    fm = TsMemMgr_malloc(memMgr, sizeof(TsFontStyleMgr));
    TS_CLEAR_MEMSTR(memMgr);

    TS_RETURN_NULL_IF_NULL(fm);

    fm->memMgr = TsMemMgr_copyHandle(memMgr);
    fm->refCount = 0;

    result = TsDynamicArray_initex(&fm->fontStyles, memMgr, sizeof(TsFontStyle *),
                        NULL,
                        NULL,
                        TsFontStyleRef_compare,
                        TsFontStyleRef_done);

    if (TS_IS_ERROR(result))
    {
        TsFontStyleMgr_delete(fm); /* Note: Klocwork reports 'Unreachable code' here (since TsDynamicArray_initex
                                      currently always returns TS_OK) */
        return (NULL);
    }

    if (memMgr != NULL)
    {
        result = TsMemMgr_registerObserver(memMgr, (void *)fm, TS_OBSERVER_PRIORITY_FONTSTYLEMGR, TsFontStyleMgr_eventHandler);
        if (TS_OK != result)
        {
            TS_PRINTF_DEBUG(("Failed to register with mem mgr object.\n"));
        }
    }

    TS_MEMSET(&fm->matchFontStyle, 0, sizeof(TsFontStyle));

#ifdef TS_USE_EXTERNAL_USERDATA
    fm->externalUserData.deleteIt = NULL;
    fm->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsFontStyleMgr, (void*)fm, &fm->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsFontStyleMgr_delete(fm);
        return (NULL);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsFontStyleMgr_copyHandle(fm));
}


TsFontStyleMgr *
TsFontStyleMgr_new()
{
    return(TsFontStyleMgr_newex(NULL));
}


void
TsFontStyleMgr_delete(TsFontStyleMgr *fm)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(fm);

    if (fm->refCount <= 1)
    {
        TsMemMgr *memMgr;
        memMgr = fm->memMgr;

        TS_DELETE_EXTERNAL_USERDATA(fm);

        if (memMgr != NULL)
            TsMemMgr_unregisterObserver(memMgr, fm);

        TS_SET_MEMSTR(memMgr, "TsFontStyleMgr_delete (TsFontStyleMap array)");
        TsDynamicArray_done(&fm->fontStyles);
        TS_SET_MEMSTR(memMgr, "TsFontStyleMgr_delete");
        TsMemMgr_free(memMgr, fm);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
    else
    {
        fm->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(fm);
    }
}


TsFontStyleMgr *
TsFontStyleMgr_copyHandle(TsFontStyleMgr *fm)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fm);

    fm->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(fm);

    return (fm);
}


void
TsFontStyleMgr_releaseHandle(TsFontStyleMgr *fm)
{
    TsFontStyleMgr_delete(fm);
}


void
TsFontStyleMgr_removeAll(TsFontStyleMgr *fm)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(fm);

    TS_SET_MEMSTR(fm->memMgr, "TsFontStyleMgr_removeAll");
    TsDynamicArray_clear(&fm->fontStyles);
    /*
     * done_func called by clear(), remove(), removeLast(), done(), delete()
     */
    TsDynamicArray_compact(&fm->fontStyles);

    TS_CLEAR_MEMSTR(fm->memMgr);
}


TsResult
TsFontStyleMgr_addFontStyle(TsFontStyleMgr *fm, TsFontStyle *fontStyle)
{
    TsFontStyle *fs;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fm);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontStyle);

    fs = TsFontStyle_copyHandle(fontStyle);
    TS_SET_MEMSTR(fm->memMgr, "TsFontStyleMgr_addFontStyle");
    if (TsDynamicArray_append(&fm->fontStyles, &fs) < 0)
    {
        TS_CLEAR_MEMSTR(fm->memMgr);
        TsFontStyle_releaseHandle(fs);
        return (TS_ERR);
    }

    TS_CLEAR_MEMSTR(fm->memMgr);

    return (TS_OK);
}

/*lint -e{818} suppress "Pointer parameter 'Symbol' (Location) could be declared ptr to const" */
TsResult
TsFontStyleMgr_removeFontStyle(TsFontStyleMgr *fm, TsFontStyle *fontStyle)
{
    TsIndex i;
    TsFontStyle **fsh;
    TsLength l;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fm);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontStyle);

    l = TsDynamicArray_length(&fm->fontStyles);

    TS_SET_MEMSTR(fm->memMgr, "TsFontStyleMgr_removeFontStyle");

    for (i = 0; i < l; i++)
    {
        fsh = TsDynamicArray_element(&fm->fontStyles, i);
        if ((fsh != NULL) && (*fsh == fontStyle))
        {
            TsDynamicArray_remove(&fm->fontStyles, i);
            TS_CLEAR_MEMSTR(fm->memMgr);
            return (TS_OK);
        }
    }

    TS_CLEAR_MEMSTR(fm->memMgr);

    return (TS_ERR_FM_INVALID_FONTID);
}

/*lint -e{818} suppress "Pointer parameter 'Symbol' (Location) could be declared ptr to const" */
TsResult
TsFontStyleMgr_removeFont(TsFontStyleMgr *fm, TsFont *font)
{
    TsIndex i;
    TsFontStyle **fsh;
    TsFont *f;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fm);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(font);

    i = 0;
    while (i < TsDynamicArray_length(&fm->fontStyles))
    {
        fsh = TsDynamicArray_element(&fm->fontStyles, i);
        if ((fsh == NULL) || (*fsh == NULL))
            return (TS_ERR);

        f = TsFontStyle_getFont(*fsh);
        if (f == NULL)
            return (TS_ERR);
        else if (f == font)
            TsDynamicArray_remove(&fm->fontStyles, i);
        else
            i++;

        TsFont_releaseHandle(f);
    }

    return (TS_OK);
}


TsFontStyle *
TsFontStyleMgr_getFontStyle(TsFontStyleMgr *fm, TsFont *font, TS_CONST TsFontParam *param)
{
    TsFontStyle **fsh;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fm);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(param);

    /* Use the dummy fontstyle and set font and font parameters to be used in TsDynamicArray_find */
    fm->matchFontStyle.baseFont = font;
    fm->matchFontStyle.fontParam = *param;

    fsh = TsDynamicArray_find(&fm->fontStyles, &fm->matchFontStyle);

    /* Remove weak reference to the font. */
    fm->matchFontStyle.baseFont = NULL;

    if ((fsh != NULL) && (*fsh != NULL))
    {
        /* The fontstyle is in the managers list, return a handle to the fonstyle */
        return (TsFontStyle_copyHandle(*fsh));
    }
    else
    {
        TsFontStyle *fs;
        TsResult result;

        /* fontstyle is not in list - create a new fontstyle */
        fs = TsFont_createFontStyle(font, param);
        if (fs == NULL)
            return (NULL);

        /* add it to the manager's list */
        result = TsFontStyleMgr_addFontStyle(fm, fs);
        if (TS_IS_ERROR(result))
        {
            TsFontStyle_delete(fs);
            return (NULL);
        }

        return (fs);
    }
}


TsExternalUserData *
TsFontStyleMgr_getExternalUserdata(TsFontStyleMgr *fm)
{
    TS_RETURN_EXTERNAL_USERDATA(fm);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
