/*
 * Copyright (c) Synamedia Limited 2026
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * appcatalog.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 18-06-2026
 *
 * @brief Mock function implementations for appcatalog.c L1 test cases.
 *        Delegates all external C function calls to
 *        MHC_ACM_appcatalogMock singleton via GetInstance<>.
 *
 *        PR delta covered (EVOLUTION-80):
 *          - ENGAPIAppBaseConvertAnsiTimeToAnsiTM() — new call to convert
 *            last_updated_time to DDMMYYYY,HHMMSS string format
 *          - CLIENT_GetTPListAppInfo() guard before transponder list query
 */

#include "appcatalogMock.h"

/* All definitions wrapped in extern "C" to guarantee C linkage, preventing
 * C++ name mangling from breaking resolution by the C translation units. */
extern "C" {

/* -------------------------------------------------------------------------
 * STORAGE_API mocks
 * ------------------------------------------------------------------------- */

STATUS STORAGE_API_GetPAITTransponderListVersionInfo(
    _out_ STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO *info)
{
    return GetInstance<MHC_ACM_appcatalogMock>()
        .STORAGE_API_GetPAITTransponderListVersionInfo(info);
}

/* -------------------------------------------------------------------------
 * Local datasource mock
 * ------------------------------------------------------------------------- */

STATUS LocalDatasource_GetAppInfos(
    ApplicationInfo ***aInfolist, ULONG *napps)
{
    return GetInstance<MHC_ACM_appcatalogMock>()
        .LocalDatasource_GetAppInfos(aInfolist, napps);
}

/* -------------------------------------------------------------------------
 * AppEngine client / system mocks
 * ------------------------------------------------------------------------- */

BOOLEAN ENGAPIClientIsStoreFailedAppInfoEnabled(void)
{
    return GetInstance<MHC_ACM_appcatalogMock>()
        .ENGAPIClientIsStoreFailedAppInfoEnabled();
}

STATUS CLIENT_GetTPListAppInfo(_out_ TPLIST_PAIT_APP_INFO *app_info)
{
    return GetInstance<MHC_ACM_appcatalogMock>()
        .CLIENT_GetTPListAppInfo(app_info);
}

/* -------------------------------------------------------------------------
 * AppBase time conversion mock — PR-added function
 * ------------------------------------------------------------------------- */

STATUS ENGAPIAppBaseConvertAnsiTimeToAnsiTM(
    _in_ ULONG ansi_time, _out_ ANSI_TIME *ansi_tm)
{
    return GetInstance<MHC_ACM_appcatalogMock>()
        .ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ansi_time, ansi_tm);
}

STATUS AppInfo_Destroy(ApplicationInfo *appInfo)
{
    return GetInstance<MHC_ACM_appcatalogMock>().AppInfo_Destroy(appInfo);
}

/* -------------------------------------------------------------------------
 * APPMGRInvokeOperation stub
 * ------------------------------------------------------------------------- */

STATUS APPMGRInvokeOperation(ULONG opId, void *data)
{
    (void)opId;
    (void)data;
    return ERROR;
}

/* -------------------------------------------------------------------------
 * AppInfoList stubs
 * ------------------------------------------------------------------------- */

ListError AppInfoList_GetElementAtIndex(AppInfoList *list, LONG indx,
    ApplicationInfo **appInfo)
{
    (void)list;
    (void)indx;
    (void)appInfo;
    return LIST_OK;
}

/* -------------------------------------------------------------------------
 * DownloadManager stubs
 * ------------------------------------------------------------------------- */

STATUS DownloadManager_DownloadApps(ApplicationInfo **appInfoList,
    ULONG numberOfAppInfos, BOOLEAN transanctionMode)
{
    (void)appInfoList;
    (void)numberOfAppInfos;
    (void)transanctionMode;
    return ERROR;
}

/* -------------------------------------------------------------------------
 * DSMCCDataSource stubs
 * ------------------------------------------------------------------------- */

STATUS DSMCCDataSource_Create(DSMCCDataSource **ds, UBYTE *uri)
{
    (void)ds;
    (void)uri;
    return ERROR;
}

STATUS DSMCCDataSource_Read(DSMCCDataSource *ds, LONG startRecordIndex,
    ULONG numRecords)
{
    (void)ds;
    (void)startRecordIndex;
    (void)numRecords;
    return ERROR;
}

/* -------------------------------------------------------------------------
 * HTTPDataSource stubs
 * ------------------------------------------------------------------------- */

STATUS HTTPDataSource_Create(HTTPDataSource **ds, UBYTE *uri)
{
    (void)ds;
    (void)uri;
    return ERROR;
}

STATUS HTTPDataSource_Open(HTTPDataSource *ds, ULONG numRecordsToReturn,
    ULONG requestID)
{
    (void)ds;
    (void)numRecordsToReturn;
    (void)requestID;
    return ERROR;
}

STATUS HTTPDataSource_Destroy(HTTPDataSource *ds)
{
    (void)ds;
    return ERROR;
}

/* -------------------------------------------------------------------------
 * LocalDataSource stubs
 * ------------------------------------------------------------------------- */

STATUS LocalDataSource_Read(struct _appCatalog *catalog,
    LONG startRecordIndex, ULONG numRecords, ULONG *numInvalidApps)
{
    (void)catalog;
    (void)startRecordIndex;
    (void)numRecords;
    (void)numInvalidApps;
    return ERROR;
}

STATUS LocalDataSource_DestroyFilteredCache(LocalDataSource *source)
{
    (void)source;
    return ERROR;
}

STATUS DSMCCDataSource_Destroy(DSMCCDataSource *ds)
{
    (void)ds;
    return ERROR;
}

STATUS DSMCCDataSource_Open(DSMCCDataSource *ds, ULONG numRecordsToReturn)
{
    (void)ds;
    (void)numRecordsToReturn;
    return ERROR;
}

STATUS DSMCCDataSource_DestroyFilteredCache(DSMCCDataSource *ds)
{
    (void)ds;
    return ERROR;
}

} /* extern "C" */
