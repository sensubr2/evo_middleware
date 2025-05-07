/*****************************************************************************
 *
 *  tseudata.c -- Contains sample implementation of TsExternalUserData_init
 *
 *  Copyright (C) 2007, 2010, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsport.h"

#if defined TS_USE_EXTERNAL_USERDATA

#include "tsproj.h"
#include "tseudata.h"


/* This is a trivial TsExternalUSerData implementation for demonstration and testing.
 * All it does it initialize the data, set pRefCount, initialize *pRefCount and
 * print a message. A real implementation would likely use the external user data
 * as part of an object management framework.
 *
 * Most integrators won't need to implement this file. Just use the file found under _stubs
 * and make sure that TS_USE_EXTERNAL_USERDATA is not defined in tsport.h or anywhere else.
 *
 */

typedef struct
{
    TsObjectId id;
    TsRefCount refCount;
} TsPrivateExternalUserData;



void TsExternalUserData_deleteIt(TsExternalUserData* pData)
{
    if (pData != NULL)
    {
        TsPrivateExternalUserData *privData;

        privData = (TsPrivateExternalUserData*)pData->data;

        TS_PRINTF(("TsExternalUserData_deleteIt called with a "));

        switch(privData->id)
        {
        case TsObjectId_TsText:             TS_PRINTF(("TsText")); break;
        case TsObjectId_TsLayout:           TS_PRINTF(("TsLayout")); break;
        case TsObjectId_TsLayoutControl:    TS_PRINTF(("TsLayoutControl")); break;
        case TsObjectId_TsLayoutOptions:    TS_PRINTF(("TsLayoutOptions")); break;
        case TsObjectId_TsTextContainer:    TS_PRINTF(("TsTextContainer")); break;
        case TsObjectId_TsFontEngine:       TS_PRINTF(("TsFontEngine")); break;
        case TsObjectId_TsFontEngineMgr:    TS_PRINTF(("TsFontEngineMgr")); break;
        case TsObjectId_TsFont:             TS_PRINTF(("TsFont")); break;
        case TsObjectId_TsFontMgr:          TS_PRINTF(("TsFontMgr")); break;
        case TsObjectId_TsFontStyle:        TS_PRINTF(("TsFontStyle")); break;
        case TsObjectId_TsFontStyleMgr:     TS_PRINTF(("TsFontStyleMgr"));  break;
        case TsObjectId_TsPolygon:          TS_PRINTF(("TsPolygon")); break;
        case TsObjectId_TsMemMgr:           TS_PRINTF(("TsMemMgr")); break;
        case TsObjectId_TsShaper:           TS_PRINTF(("TsShaper")); break;
        case TsObjectId_TsShaperFont:       TS_PRINTF(("TsShaperFont")); break;
        default:
            TS_PRINTF(("invalid")); break;
        }

        TS_PRINTF((" object. RefCount = %d\n", privData->refCount));
    }
}


TsResult TsExternalUserData_init(TsObjectId id, void* pThis, TsExternalUserData* pData)
{
    TsResult result = TS_OK;
    TsPrivateExternalUserData *privData;

    privData = (TsPrivateExternalUserData*)pData->data;

    if (pThis != NULL && pData != NULL)
    {
        pData->deleteIt = TsExternalUserData_deleteIt;
        pData->pRefCount = (TsRefCount*)&privData->refCount;
        privData->id = id;
        privData->refCount = 1;

        switch(id)
        {
        case TsObjectId_TsText:
            TS_PRINTF(("TsExternalUserData_init called with a TsText object\n"));
            break;

        case TsObjectId_TsLayout:
            TS_PRINTF(("TsExternalUserData_init called with a TsLayout object\n"));
            break;

        case TsObjectId_TsLayoutControl:
            TS_PRINTF(("TsExternalUserData_init called with a TsLayoutControl object\n"));
            break;

        case TsObjectId_TsLayoutOptions:
            TS_PRINTF(("TsExternalUserData_init called with a TsLayoutOptions object\n"));
            break;

        case TsObjectId_TsTextContainer:
            TS_PRINTF(("TsExternalUserData_init called with a TsTextContainer object\n"));
            break;

        case TsObjectId_TsFontEngine:
            TS_PRINTF(("TsExternalUserData_init called with a TsFontEngine object\n"));
            break;

        case TsObjectId_TsFontEngineMgr:
            TS_PRINTF(("TsExternalUserData_init called with a TsFontEngineMgr object\n"));
            break;

        case TsObjectId_TsFont:
            TS_PRINTF(("TsExternalUserData_init called with a TsFont object\n"));
            break;

        case TsObjectId_TsFontMgr:
            TS_PRINTF(("TsExternalUserData_init called with a TsFontMgr object\n"));
            break;

        case TsObjectId_TsFontStyle:
            TS_PRINTF(("TsExternalUserData_init called with a TsFontStyle object\n"));
            break;

        case TsObjectId_TsFontStyleMgr:
            TS_PRINTF(("TsExternalUserData_init called with a TsFontStyleMgr object\n"));
            break;

        case TsObjectId_TsPolygon:
            TS_PRINTF(("TsExternalUserData_init called with a TsPolygon object\n"));
            break;

        default:
            result = TS_OK;
            break;
        }
    }

    return (result);
}

#else

/* Suppress the 'translation unit is empty' warning and the Lint 'header file unused' error */
TS_CONST int tseudata_stub = TS_UINT32_MIN;

#endif /* TS_USE_EXTERNAL_USERDATA */
