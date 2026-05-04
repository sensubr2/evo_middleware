/*
 * Copyright (c) Synamedia Limited 2025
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
 * MHC_ACMCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 19-01-2026
 *
 * @brief This file contains the Mock Class implementation for GTest L2 Test cases
 * for datasource.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "MHC_ACMCommonMock.h"

extern "C" {

/* Mock Function Implementation for Local Data Source */
STATUS LocalDataSource_Open()
{
    return (GetInstance<MHC_ACMCommonMock>().LocalDataSource_Open());
}

STATUS LocalDataSource_Close()
{
    return (GetInstance<MHC_ACMCommonMock>().LocalDataSource_Close());
}

STATUS LocalDataSource_FindbyID(ULONG providerID, ULONG appID, ApplicationInfo** aInfo)
{
    return (GetInstance<MHC_ACMCommonMock>().LocalDataSource_FindbyID(providerID, appID, aInfo));
}

/* Mock Function Implementation for PAIT Operations */
STATUS PAIT_getActiveEpgAppID(UBYTE* activeEpgId)
{
    return (GetInstance<MHC_ACMCommonMock>().PAIT_getActiveEpgAppID(activeEpgId));
}

/* Mock Function Implementation for AppCatalog Operations */
STATUS AppCatalog_Create(AppCatalog** catalog, ULONG maxSources)
{
    return (GetInstance<MHC_ACMCommonMock>().AppCatalog_Create(catalog, maxSources));
}

STATUS AppCatalog_Destroy(AppCatalog* catalog)
{
    return (GetInstance<MHC_ACMCommonMock>().AppCatalog_Destroy(catalog));
}

STATUS AppCatalog_SetEventHandler(CATALOGEVENTHANDLER eventhandler)
{
    return (GetInstance<MHC_ACMCommonMock>().AppCatalog_SetEventHandler(eventhandler));
}

STATUS AppCatalog_AddSource(AppCatalog* catalog, UBYTE* URI)
{
    return (GetInstance<MHC_ACMCommonMock>().AppCatalog_AddSource(catalog, URI));
}

STATUS AppCatalog_Open(AppCatalog* catalog, ULONG requestID)
{
    return (GetInstance<MHC_ACMCommonMock>().AppCatalog_Open(catalog, requestID));
}

/* Mock Function Implementation for DownloadManager Operations */
STATUS DownloadManager_SetEventHandler(DOWLOADEVENTHANDLER eventhandler)
{
    return (GetInstance<MHC_ACMCommonMock>().DownloadManager_SetEventHandler(eventhandler));
}

STATUS DownloadManager_Download(ApplicationInfo* appInfo, ULONG requestID)
{
    return (GetInstance<MHC_ACMCommonMock>().DownloadManager_Download(appInfo, requestID));
}

/* Mock Function Implementation for Service Access Layer (SAL) */
STATUS SAL_ComponentStatusHandler(ULONG event, void* payload)
{
    return (GetInstance<MHC_ACMCommonMock>().SAL_ComponentStatusHandler(event, payload));
}

STATUS SAL_SignalStatusHandler(ULONG event, void* payload)
{
    return (GetInstance<MHC_ACMCommonMock>().SAL_SignalStatusHandler(event, payload));
}

STATUS SAL_SRGRespHandler(ULONG event, void* payload)
{
    return (GetInstance<MHC_ACMCommonMock>().SAL_SRGRespHandler(event, payload));
}

STATUS AppStoreEventHandler(ULONG event, void* payload)
{
    return (GetInstance<MHC_ACMCommonMock>().AppStoreEventHandler(event, payload));
}

/* Mock Function Implementation for File Object Tag */
OBJ_TAG SAL_GetFileObjectTag()
{
    return (GetInstance<MHC_ACMCommonMock>().SAL_GetFileObjectTag());
}

}
