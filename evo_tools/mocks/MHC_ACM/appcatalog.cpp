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
 * PAIT version storage mock
 * ------------------------------------------------------------------------- */

STATUS GetStoredPAITVersion(UBYTE *version)
{
    return GetInstance<MHC_ACM_appcatalogMock>()
        .GetStoredPAITVersion(version);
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

/* -------------------------------------------------------------------------
 * Memory management stubs
 * Implemented as real malloc/free so AppCatalog_GetDiagnosticsInfo can
 * allocate the ApplicationInfo list without requiring mock setup for every
 * diagnostic path test case.
 * ------------------------------------------------------------------------- */

void *APIMalloc(size_t size)
{
    return GetInstance<MHC_ACM_appcatalogMock>()
        .APIMalloc((unsigned int)size);
}

void APIFree(void *ptr)
{
    GetInstance<MHC_ACM_appcatalogMock>().APIFree(ptr);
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
 * PAIT_updatePaitVersionCheckStatus stub
 * ------------------------------------------------------------------------- */

void PAIT_updatePaitVersionCheckStatus(PaitVersionCheckStatus status)
{
    (void)status;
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
 * PAIT stubs
 * ------------------------------------------------------------------------- */

int PAIT_getNumberOfAppsInPAIT(void)
{
    return 0;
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

STATUS LocalDataSource_Open(void)
{
    return ERROR;
}

STATUS LocalDataSource_Close(void)
{
    return ERROR;
}

STATUS LocalDataSource_Read(struct _appCatalog *catalog,
    LONG startRecordIndex, ULONG numRecords, ULONG *numInvalidApps)
{
    (void)catalog;
    (void)startRecordIndex;
    (void)numRecords;
    (void)numInvalidApps;
    return ERROR;
}

STATUS LocalDataSource_DeleteOrphanFiles(void)
{
    return ERROR;
}

STATUS LocalDataSource_DestroyFilteredCache(LocalDataSource *source)
{
    (void)source;
    return ERROR;
}

/* -------------------------------------------------------------------------
 * XML parsing stubs
 * ------------------------------------------------------------------------- */

void iengine_ixmlRelaxParser(char errorChar)
{
    (void)errorChar;
}

int iengine_ixmlParseBufferEx(const char *buffer, IXML_Document **doc)
{
    (void)buffer;
    (void)doc;
    return -1;
}

IXML_Node *iengine_ixmlNode_getFirstChild(IXML_Node *nodeptr)
{
    (void)nodeptr;
    return NULL;
}

void iengine_ixmlDocument_free(IXML_Document *doc)
{
    (void)doc;
}

/* -------------------------------------------------------------------------
 * XML app/transponder helper stubs (defined extern in appcatalog.c)
 * ------------------------------------------------------------------------- */

STATUS ReadStoredPaitXmlData(UBYTE **xml_data, ULONG *xml_length)
{
    (void)xml_data;
    (void)xml_length;
    return ERROR;
}

IXML_Node *FindApplicationNode(IXML_Node *applications_node,
    UBYTE app_type, UBYTE app_id)
{
    (void)applications_node;
    (void)app_type;
    (void)app_id;
    return NULL;
}

IXML_Node *FindTranspondersNode(IXML_Node *app_node,
    const char *target_type)
{
    (void)app_node;
    (void)target_type;
    return NULL;
}

IXML_Node *FindFirstTranspondersNode(IXML_Node *app_node)
{
    (void)app_node;
    return NULL;
}

STATUS ExtractTransponderNames(IXML_Node *transponders_node,
    UBYTE *entry_point_names, USHORT entry_point_size,
    USHORT capacity, USHORT *out_count)
{
    (void)transponders_node;
    (void)entry_point_names;
    (void)entry_point_size;
    (void)capacity;
    (void)out_count;
    return ERROR;
}

PAIT_TRNSPONDER_PARSE_STATUS ExtractTransponderTuningData(
    IXML_Node *transponders_node,
    SATELLITE_DELIVERY *default_entry_point, USHORT capacity)
{
    (void)transponders_node;
    (void)default_entry_point;
    (void)capacity;
    return PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER;
}

STATUS ExtractTransponderDefaultIndex(IXML_Node *transponders_node,
    USHORT *default_index)
{
    (void)transponders_node;
    (void)default_index;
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

STATUS APISendSelfEvent(ULONG event, void *payload, int payload_length)
{
    (void)event;
    (void)payload;
    (void)payload_length;
    return ERROR;
}

/* -------------------------------------------------------------------------
 * FFS (Flash File System) stubs
 * Required by the static GetPaitXmlFileSize() function inside appcatalog.c.
 * Returning FFS_ERR_FILE_NOT_FOUND causes GetPaitXmlFileSize() to return 0,
 * which is the safe/default behaviour for unit tests that do not exercise
 * the PAIT file-size path.
 * ------------------------------------------------------------------------- */

FFS_ERROR APIFFS_Open(const UBYTE *filename, OPEN_MODE open_mode,
    const ULONG file_size, const BOOLEAN create,
    ULONG *file_id, const ULONG open_flag)
{
    (void)filename;
    (void)open_mode;
    (void)file_size;
    (void)create;
    (void)file_id;
    (void)open_flag;
    return FFS_ERR_FILE_NOT_FOUND;
}

FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,
    ULONG *file_size)
{
    (void)filename;
    (void)file_id;
    (void)file_size;
    return FFS_ERR_FILE_NOT_FOUND;
}

FFS_ERROR APIFFS_Close(const ULONG file_id)
{
    (void)file_id;
    return FFS_ERR_OK;
}

} /* extern "C" */
