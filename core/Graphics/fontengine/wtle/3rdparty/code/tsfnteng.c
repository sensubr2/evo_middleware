/*****************************************************************************
 *
 *  tsfnteng.c  - Implements the font engine class.
 *
 *  Copyright (C) 2003-2005, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsfnteng.h"
#include "pvfnteng.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsFontEngine *
TsFontEngine_newex(TsMemMgr *memMgr, TS_CONST TsFontEngineFuncs *funcs, void *data)
{
    TsFontEngine *fontEngine;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(funcs);

    TS_SET_MEMSTR(memMgr, "TsFontEngine_newex");
    fontEngine = TsMemMgr_malloc(memMgr, sizeof(TsFontEngine));
    TS_CLEAR_MEMSTR(memMgr);

    if (fontEngine == NULL)
    {
        funcs->deleteIt(data);
        return(NULL);
    }

    fontEngine->memMgr = TsMemMgr_copyHandle(memMgr);
    fontEngine->refCount = 0;
    fontEngine->data = data;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    fontEngine->funcTable = *funcs;
    fontEngine->funcs = &fontEngine->funcTable;
#else
    fontEngine->funcs = funcs;
#endif

#ifdef TS_USE_EXTERNAL_USERDATA
    fontEngine->externalUserData.deleteIt = NULL;
    fontEngine->externalUserData.pRefCount = NULL;

    if (TS_OK != TsExternalUserData_init(TsObjectId_TsFontEngine, (void*)fontEngine, &fontEngine->externalUserData))
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsFontEngine_delete(fontEngine);
        return(NULL);
    }
#endif

    return(TsFontEngine_copyHandle(fontEngine));
}

TsFontEngine *
TsFontEngine_new(TS_CONST TsFontEngineFuncs *funcs, void *data)
{
    return(TsFontEngine_newex(NULL, funcs, data));
}

void
TsFontEngine_delete(TsFontEngine *fontEngine)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(fontEngine);

    if (fontEngine->refCount <= 1)
    {
        TsMemMgr *memMgr;

        memMgr = fontEngine->memMgr;

        TS_DELETE_EXTERNAL_USERDATA(fontEngine);
        TS_STORE_MEMSTR(memMgr);
        fontEngine->funcs->deleteIt(fontEngine->data);

        TS_SET_MEMSTR(memMgr, "TsFontEngine_delete");
        TsMemMgr_free(memMgr, fontEngine);
        TsMemMgr_releaseHandle(memMgr);

        TS_RESTORE_MEMSTR(memMgr);
    }
    else
    {
        fontEngine->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(fontEngine);
    }
}


TsFontEngine *
TsFontEngine_copyHandle(TsFontEngine *fontEngine)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fontEngine);

    fontEngine->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(fontEngine);

    return (fontEngine);
}

void
TsFontEngine_releaseHandle(TsFontEngine *fontEngine)
{
    TsFontEngine_delete(fontEngine);
}

TsExternalUserData *
TsFontEngine_getExternalUserdata(TsFontEngine *fontEngine)
{
    TS_RETURN_EXTERNAL_USERDATA(fontEngine);
}

TsFont *
TsFontEngine_createFont(TS_CONST TsFontEngine *fontEngine, TsFontSpec spec)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fontEngine);

    return(fontEngine->funcs->createFont(fontEngine->data, spec));
}

TsResult
TsFontEngine_getEngineInfo(TS_CONST TsFontEngine *fontEngine, TsFontEngineInfo *info)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontEngine);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(info);

    return(fontEngine->funcs->getEngineInfo(fontEngine->data, info));
}


/*lint -fpn*/ /* turn off checking for NULL pointer issues */
