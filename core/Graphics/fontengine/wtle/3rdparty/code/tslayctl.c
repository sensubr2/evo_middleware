/*****************************************************************************
 *
 *  tslayctl.c  - Layout object interface implementation.
 *
 *  Copyright (C) 2005-2006, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "pvlayctl.h"
#include "tslayctl.h"
#include "tsmem.h"

static TsResult
addThaiDict(TsLayoutControl *control, TS_CONST TsResource *resource)
{
    if (control->thaiDict != NULL)
        return(TsThaiDict_init(control->thaiDict, resource));

    control->thaiDict = TsThaiDict_new(control->memMgr, resource);
    if (control->thaiDict == NULL)
        return(TS_ERR_MALLOC_FAIL);
    else
        return(TS_OK);
}

static TsResult
removeThaiDict(TsLayoutControl *control)
{
    TsThaiDict_delete(control->thaiDict);
    control->thaiDict = NULL;
    return(TS_OK);
}

static TsResult
removeSubstitutionDict1(TsLayoutControl *control)
{
    TsSubstitutionDict_delete(control->substDict1);
    control->substDict1 = NULL;
    return(TS_OK);
}

static TsResult
removeSubstitutionDict2(TsLayoutControl *control)
{
    TsSubstitutionDict_delete(control->substDict2);
    control->substDict2 = NULL;
    return(TS_OK);
}

static TsResult
addSubstitutionDict1(TsLayoutControl *control, TS_CONST TsResource *resource)
{
    TsResult result;
    TsSubstDict *newDict;

    result = TS_OK;
    newDict= TsSubstitutionDict_newex(control->memMgr, resource, &result);

    if (newDict != NULL)
    {
        removeSubstitutionDict1(control);
        control->substDict1 = newDict;
    }

    return(result);
}

static TsResult
addSubstitutionDict2(TsLayoutControl *control, TS_CONST TsResource *resource)
{
    TsResult result;
    TsSubstDict *newDict;

    result = TS_OK;
    newDict = TsSubstitutionDict_newex(control->memMgr, resource, &result);

    if (newDict != NULL)
    {
        removeSubstitutionDict2(control);
        control->substDict2 = newDict;
    }

    return(result);
}

static TsLayoutControl *
cleanupUponError(TsLayoutControl *control)
{
    TsLayoutControl_delete(control);
    return(NULL);
}


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsLayoutControl *
TsLayoutControl_newex(TsMemMgr *memMgr)
{
    TsLayoutControl *control;

    TS_SET_MEMSTR(memMgr, "TsLayoutControl_newex");
    control = TsMemMgr_malloc(memMgr, sizeof(TsLayoutControl));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(control);

    TS_MEMSET(control, 0, sizeof(TsLayoutControl));

    control->memMgr = TsMemMgr_copyHandle(memMgr);

    if (TsDynamicArray_initex(&control->observers, memMgr, sizeof(TsObserverInfo),
                                NULL, NULL, NULL, NULL) != TS_OK)
        return(cleanupUponError(control)); /* Note: Klocwork reports 'Unreachable code' here (since TsDynamicArray_initex currently always returns TS_OK) */

    if (TsDynamicArray_setGrowthElemCount(&control->observers, 10) != TS_OK)
        return(cleanupUponError(control)); /* Klocwork reports 'unreachable code' here since TsDynamicArray_setGrowthElemCount always returns TS_OK. */

#ifdef TS_USE_EXTERNAL_USERDATA
    control->externalUserData.deleteIt = NULL;
    control->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsLayoutControl, (void*)control, &control->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        return(cleanupUponError(control));
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsLayoutControl_copyHandle(control));
}


TsLayoutControl *
TsLayoutControl_new(void)
{
    return (TsLayoutControl_newex(NULL));
}


void
TsLayoutControl_delete(TsLayoutControl *control)
{
    if (control != NULL)
    {
        if (control->refCount <= 1)
        {
            TsMemMgr *memMgr;

            memMgr = control->memMgr;

            TS_DELETE_EXTERNAL_USERDATA(control);

            removeThaiDict(control);
            removeSubstitutionDict1(control);
            removeSubstitutionDict2(control);

            TS_SET_MEMSTR(memMgr, "TsLayoutControl_delete (observers)");
            TsDynamicArray_done(&control->observers);
            TS_SET_MEMSTR(memMgr, "TsLayoutControl_delete");
            TsMemMgr_free(memMgr, control);
            TS_CLEAR_MEMSTR(memMgr);
            TsMemMgr_releaseHandle(memMgr);
        }
        else
        {
            control->refCount--;
            TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(control);
        }
    }
}


TsLayoutControl *
TsLayoutControl_copyHandle(TsLayoutControl *control)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(control);

    control->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(control);

    return (control);
}


void
TsLayoutControl_releaseHandle(TsLayoutControl *control)
{
    TsLayoutControl_delete(control);
}


static void
TsLayoutControl_sendMessage(TS_CONST TsLayoutControl *control, TsEvent event)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(control);

    if (control->observerCount > 0)
    {
        TsLength len = TsDynamicArray_length(&control->observers);
        TsIndex i;

        for (i = 0; i < len; i++)
        {
            TsObserverInfo *oi;
            oi = TsDynamicArray_element(&control->observers, i);

            if ((oi != NULL) && (oi->callback != NULL))
            {
                oi->callback(oi->observer, control, event, NULL);
            }
        }
    }
}


TsResult
TsLayoutControl_registerObserver(TsLayoutControl *control, void *observer, TsEventCallback callback)
{
    TsObserverInfo oi;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(control);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(callback);

    oi.observer = observer;
    oi.callback = callback;

    control->observerCount++;

    TS_SET_MEMSTR(control->memMgr, "TsLayoutControl_registerObserver (growing observers array)");
    if (-1 == TsDynamicArray_append(&control->observers, &oi))
    {
        return (TS_ERR);
    }

    return (TS_OK);
}

TsResult
TsLayoutControl_unregisterObserver(TsLayoutControl *control, TS_CONST void *observer)
{
    TsLength len;
    TsIndex i;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(control);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(observer);

    len = TsDynamicArray_length(&control->observers);

    for (i = 0; i < len; i++)
    {
        TsObserverInfo *oi;

        oi = TsDynamicArray_element(&control->observers, i);

        if ((oi != NULL) && (oi->observer == observer))
        {
            control->observerCount--;

            TsDynamicArray_remove(&control->observers, i);

            return (TS_OK);
        }
    }

    /* Did not find matching observer */
    return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
}


TsResult
TsLayoutControl_addDictionary(TsLayoutControl *control, TsTag tag, TS_CONST TsResource *resource)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(control);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resource);

    if (tag == TsTag_Thai)
        result = addThaiDict(control, resource);
    else if(tag == TsTag_Wsd1)
        result = addSubstitutionDict1(control, resource);
    else if(tag == TsTag_Wsd2)
        result = addSubstitutionDict2(control, resource);
    else
        result = TS_ERR_INVALID_TAG_ARGUMENT;

    if (TS_OK == result)
    {
        TsLayoutControl_sendMessage(control, TS_EVENT_LAYOUT_CONTROL_RECOMPOSE_NEEDED);
    }

    return result;
}


TsResult
TsLayoutControl_removeDictionary(TsLayoutControl *control, TsTag tag)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(control);

    if (tag == TsTag_Thai)
        result = removeThaiDict(control);
    else if(tag == TsTag_Wsd1)
        result = removeSubstitutionDict1(control);
    else if(tag == TsTag_Wsd2)
        result = removeSubstitutionDict2(control);
    else
        result = TS_ERR_INVALID_TAG_ARGUMENT;

    if (TS_OK == result)
    {
        TsLayoutControl_sendMessage(control, TS_EVENT_LAYOUT_CONTROL_RECOMPOSE_NEEDED);
    }

    return result;
}


TsExternalUserData *
TsLayoutControl_getExternalUserdata(TsLayoutControl *control)
{
    TS_RETURN_EXTERNAL_USERDATA(control);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
