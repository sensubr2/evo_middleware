/*****************************************************************************
 *
 *  tsfe_mgr.c - Implementation of TsFontEngineMgr class.
 *
 *  Copyright (C) 2005, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "pvfe_mgr.h"
#include "tsfe_mgr.h"


static void
TsFontEngineRef_done(void *object)
{
    TsFontEngine **pp;
    pp = (TsFontEngine **)object;
    if (pp != NULL)
        TsFontEngine_releaseHandle(*pp);
}

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsFontEngineMgr *
TsFontEngineMgr_newex(TsMemMgr *memMgr)
{
    TsResult result;
    TsFontEngineMgr *fontEngMgr;

    TS_SET_MEMSTR(memMgr, "TsFontEngineMgr_newex");
    fontEngMgr = TsMemMgr_malloc(memMgr, sizeof(TsFontEngineMgr));
    TS_CLEAR_MEMSTR(memMgr);

    TS_RETURN_NULL_IF_NULL(fontEngMgr);

    fontEngMgr->memMgr = TsMemMgr_copyHandle(memMgr);
    fontEngMgr->refCount = 0;

    result = TsDynamicArray_initex(&fontEngMgr->engines, memMgr, sizeof(TsFontEngine *),
                                    NULL,
                                    NULL,
                                    NULL,
                                    TsFontEngineRef_done);

    if (result == TS_OK)
    {
        result = TsDynamicArray_setGrowthElemCount(&fontEngMgr->engines, 1);
    }

#ifdef TS_USE_EXTERNAL_USERDATA
    fontEngMgr->externalUserData.deleteIt = NULL;
    fontEngMgr->externalUserData.pRefCount = NULL;

    if (result == TS_OK)
    {
        result = TsExternalUserData_init(TsObjectId_TsFontEngineMgr, (void*)fontEngMgr,
                                         &fontEngMgr->externalUserData);
    }
#endif

    if (TS_IS_ERROR(result))
    {
        TsFontEngineMgr_delete(fontEngMgr); /* Klocwork note: Klocwork reports unreachable here */
        return(NULL);                       /* since preceding call always returns TS_OK. */
    }

    return(TsFontEngineMgr_copyHandle(fontEngMgr));
}

TsFontEngineMgr *
TsFontEngineMgr_new(void)
{
    return(TsFontEngineMgr_newex(NULL));
}

void
TsFontEngineMgr_delete(TsFontEngineMgr *fontEngMgr)
{
    if (fontEngMgr == NULL)
        return;

    if (fontEngMgr->refCount <= 1)
    {
        TsMemMgr *memMgr;
        memMgr = fontEngMgr->memMgr;

        TS_DELETE_EXTERNAL_USERDATA(fontEngMgr);

        TS_SET_MEMSTR(memMgr, "TsFontEngineMgr_delete (engine array)");
        TsDynamicArray_done(&fontEngMgr->engines);
        TS_SET_MEMSTR(memMgr, "TsFontEngineMgr_delete");
        TsMemMgr_free(memMgr, fontEngMgr);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
    else
    {
        fontEngMgr->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(fontEngMgr);
    }
}


TsFontEngineMgr *
TsFontEngineMgr_copyHandle(TsFontEngineMgr *fontEngMgr)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fontEngMgr);

    fontEngMgr->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(fontEngMgr);

    return(fontEngMgr);
}

void
TsFontEngineMgr_releaseHandle(TsFontEngineMgr *fontEngMgr)
{
    TsFontEngineMgr_delete(fontEngMgr);
}

TsResult
TsFontEngineMgr_addEngine(TsFontEngineMgr *fontEngMgr, TsFontEngine *fontEng)
{
    TsFontEngine *eng;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontEngMgr);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontEng);

    TS_SET_MEMSTR(fontEngMgr->memMgr, "TsFontEngineMgr_addEngine");

    eng = TsFontEngine_copyHandle(fontEng);
    if (TsDynamicArray_append(&fontEngMgr->engines, &eng) < 0)
    {
        /* An append error means that couldn't realloc */
        TsFontEngine_releaseHandle(fontEng);
        return(TS_ERR_REALLOC_FAIL);
    }

    TS_CLEAR_MEMSTR(fontEngMgr->memMgr);

    return(TS_OK);
}

TsLength
TsFontEngineMgr_numEngines(TS_CONST TsFontEngineMgr *fontEngMgr)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(fontEngMgr, 0);

    return(TsDynamicArray_length(&fontEngMgr->engines));
}

TsFontEngine *
TsFontEngineMgr_engine(TS_CONST TsFontEngineMgr *fontEngMgr, TsIndex i)
{
    TsFontEngine **pp;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fontEngMgr);

    pp = TsDynamicArray_element(&fontEngMgr->engines, i);
    if (pp == NULL)
        return(NULL);
    else
        return *pp;
}


TsExternalUserData *
TsFontEngineMgr_getExternalUserdata(TsFontEngineMgr *fontEngMgr)
{
    TS_RETURN_EXTERNAL_USERDATA(fontEngMgr);
}


/*****************************************************************************/
/* Convenience functions that call iType - only available if iType is used */

#ifdef ITYPE_FENG


TsResult
TsFontEngineMgr_addNew_iTypeEx(TsFontEngineMgr *fontEngMgr, TsUInt32 heapSize, TsByte *heap)
{
    TsResult result;
    TsFontEngine *newEngine;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontEngMgr);

    newEngine = iTypeFontEngine_newex(fontEngMgr->memMgr, NULL, heapSize, heap);
    TS_RETURN_ERROR_IF_NULL(newEngine,TS_ERR_FM_INIT_FONT_ENGINE_FAILED);

    result = TsFontEngineMgr_addEngine(fontEngMgr, newEngine);
    TsFontEngine_releaseHandle(newEngine);    /* decrement refCount */

    return(result);
}

TsResult
TsFontEngineMgr_addNew_iType(TsFontEngineMgr *fontEngMgr, TsUInt32 heapSize)
{
    return (TsFontEngineMgr_addNew_iTypeEx(fontEngMgr, heapSize, NULL));

#if 0
    TsResult result;
    TsFontEngine *newEngine;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontEngMgr);

    newEngine = iTypeFontEngine_newex(fontEngMgr->memMgr, NULL, heapSize);
    TS_RETURN_ERROR_IF_NULL(newEngine,TS_ERR_FM_INIT_FONT_ENGINE_FAILED);

    result = TsFontEngineMgr_addEngine(fontEngMgr, newEngine);
    TsFontEngine_releaseHandle(newEngine);    /* decrement refCount */

    return(result);
#endif
}



TsResult
TsFontEngineMgr_addAttached_iType(TsFontEngineMgr *fontEngMgr, /* (FS_STATE*) */void *state, TsUInt32 heapSizeIncrease)
{
    TsResult result;
    TsFontEngine *newEngine;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontEngMgr);

    newEngine = iTypeFontEngine_newex(fontEngMgr->memMgr, state, heapSizeIncrease, NULL);
    TS_RETURN_ERROR_IF_NULL(newEngine,TS_ERR_FM_INIT_FONT_ENGINE_FAILED);

    result = TsFontEngineMgr_addEngine(fontEngMgr, newEngine);
    TsFontEngine_releaseHandle(newEngine);    /* decrement refCount */

    return(result);
}

#endif


/*****************************************************************************/
/* Convenience functions that call FF - only available if FF is used */

#ifdef FF_FENG

TsResult
TsFontEngineMgr_addNew_ffEx(TsFontEngineMgr *fontEngMgr)
{
    TsResult result;
    TsFontEngine *newEngine;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontEngMgr);

    newEngine = ffFontEngine_newex(fontEngMgr->memMgr);
    TS_RETURN_ERROR_IF_NULL(newEngine,TS_ERR_FM_INIT_FONT_ENGINE_FAILED);

    result = TsFontEngineMgr_addEngine(fontEngMgr, newEngine);
    TsFontEngine_releaseHandle(newEngine);    /* decrement refCount */

    return(result);
}

TsResult
TsFontEngineMgr_addNew_ff(TsFontEngineMgr *fontEngMgr)
{
    return (TsFontEngineMgr_addNew_ffEx(fontEngMgr));
}

#endif

/*****************************************************************************/
/* Convenience function that calls iType and/or UFST if available */


TsResult
TsFontEngineMgr_addDefaultList(TsFontEngineMgr *fontEngMgr)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontEngMgr);

#ifdef ITYPE_FENG
    /* Create the iType font engine */
    {
        TsFontEngine *newEngine;
	
        newEngine = iTypeFontEngine_newex(fontEngMgr->memMgr, NULL, ITYPE_HEAP_SIZE, NULL);
        TS_RETURN_ERROR_IF_NULL(newEngine,TS_ERR_FM_INIT_FONT_ENGINE_FAILED);
	    result = TsFontEngineMgr_addEngine(fontEngMgr, newEngine);
		printf("Smitha debug:TsFontEngineMgr_addDefaultList after TsFontEngineMgr_addEngine line no %d  \n",__LINE__);
        TsFontEngine_releaseHandle(newEngine);    /* decrement refCount */
        TS_CHECK_RESULT(result);
    }
#endif
#ifdef UFST_FENG
    /* Create the UFST font engine */
    {
        TsFontEngine *newEngine;
        newEngine = UFSTFontEngine_newex(fontEngMgr->memMgr);
        TS_RETURN_ERROR_IF_NULL(newEngine,TS_ERR_FM_INIT_FONT_ENGINE_FAILED);

        result = TsFontEngineMgr_addEngine(fontEngMgr, newEngine);
        TsFontEngine_releaseHandle(newEngine);    /* decrement refCount */
        TS_CHECK_RESULT(result);
    }
#endif
#ifdef FF_FENG
    /* Create the FF font engine */
    {
        TsFontEngine *newEngine;
        newEngine = ffFontEngine_newex(fontEngMgr->memMgr);
        TS_RETURN_ERROR_IF_NULL(newEngine,TS_ERR_FM_INIT_FONT_ENGINE_FAILED);

        result = TsFontEngineMgr_addEngine(fontEngMgr, newEngine);
        TsFontEngine_releaseHandle(newEngine);    /* decrement refCount */
        TS_CHECK_RESULT(result);
    }
#endif

    return result;
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
