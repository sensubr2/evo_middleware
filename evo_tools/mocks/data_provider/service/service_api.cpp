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
 * service_api.cpp
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 11-04-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for service_api.c file. it uses Unique class object to handle C to CPP call transition.
 */

#include "service_apiMock.h"

extern "C" {

SYSTEM_STATUS DBS_FAV_UpdateDB()
{
    return (GetInstance<dp_service_apiMock>().DBS_FAV_UpdateDB());
}
SYSTEM_STATUS DBS_BLK_UpdateDB()
{
    return (GetInstance<dp_service_apiMock>().DBS_BLK_UpdateDB());
}
SYSTEM_STATUS DBC_NotifyClient(DBC_CLIENT_HANDLE client_handle, uint32_t event_id, void *event_data)
{
    return (GetInstance<dp_service_apiMock>().DBC_NotifyClient(client_handle, event_id, event_data));
}
SYSTEM_STATUS DBS_FAV_CommitList(DBC_CLIENT_HANDLE client_handle, NVRAM_FAVORITE_CHANNEL *service_list)
{
    return (GetInstance<dp_service_apiMock>().DBS_FAV_CommitList(client_handle, service_list));
}
SYSTEM_STATUS DBS_BLK_CommitList(DBC_CLIENT_HANDLE client_handle, NVRAM_BLOCKED_CHANNEL *service_list)
{
    return (GetInstance<dp_service_apiMock>().DBS_BLK_CommitList(client_handle, service_list));
}
SYSTEM_STATUS DBS_DB_UpdateDB(char *service_list)
{
    return (GetInstance<dp_service_apiMock>().DBS_DB_UpdateDB(service_list));
}
SYSTEM_STATUS DBS_GetNITAuthorizationStatus(DBS_UNAUTHORIZE_NIT_TABLE_STATUS *nit_status)
{
    return (GetInstance<dp_service_apiMock>().DBS_GetNITAuthorizationStatus(nit_status));
}
SYSTEM_STATUS DBS_BAT_EnableAllEITScheduleInfo()
{
    return (GetInstance<dp_service_apiMock>().DBS_BAT_EnableAllEITScheduleInfo());
}
SYSTEM_STATUS DBS_BAT_DisableAllEITScheduleInfo()
{
    return (GetInstance<dp_service_apiMock>().DBS_BAT_DisableAllEITScheduleInfo());
}
SYSTEM_STATUS DBS_BAT_DisableEITScheduleInfo(uint8_t delivery_tag)
{
    return (GetInstance<dp_service_apiMock>().DBS_BAT_DisableEITScheduleInfo(delivery_tag));
}
STATUS DBUTIL_GetServiceInfoByLocator(LOCATOR *service_locator, EPG_SERVICE_INFO *serv_info,
                                                  EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info, USHORT *serv_index)
{
    return (GetInstance<dp_service_apiMock>()
           .DBUTIL_GetServiceInfoByLocator(service_locator, serv_info, ex_dvb_serv_info, serv_index));
}
STATUS DBUTIL_GetServiceInfoByLCN(USHORT pseudo_ch, EPG_SERVICE_INFO *serv_info,
                                             EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info, USHORT *serv_index)
{
    return (GetInstance<dp_service_apiMock>()
           .DBUTIL_GetServiceInfoByLCN(pseudo_ch, serv_info, ex_dvb_serv_info, serv_index));
}
STATUS DBUTIL_GetAlternateServiceLocator(DP_ALTERNATE_SERVICE_FILTER_TYPE filter_type,
                                                       LOCATOR *service_locator)
{
    return (GetInstance<dp_service_apiMock>().DBUTIL_GetAlternateServiceLocator(filter_type, service_locator));
}
STATUS SERVICEQUERY_GetServiceIndexList(DBS_DB_SERVICE_TYPE db_service_type, EPG_SERVICE_LIST_FILTER *filter,
                                                      LIST_SORT_CRITERIA *sort_criteria, DBS_FILTERED_LIST *filtered_list)
{
    return (GetInstance<dp_service_apiMock>()
           .SERVICEQUERY_GetServiceIndexList(db_service_type, filter, sort_criteria, filtered_list));
}
SYSTEM_STATUS DBS_DB_ResetDb(DBS_DB_SERVICE_TYPE db_service_type)
{
    return (GetInstance<dp_service_apiMock>().DBS_DB_ResetDb(db_service_type));
}
DBC_CLIENT_HANDLE DBSAdapter_GetClientHandle()
{
    return (GetInstance<dp_service_apiMock>().DBSAdapter_GetClientHandle());
}
SYSTEM_STATUS DBS_DB_UpdateServiceInActiveProfile(BOOLEAN is_set_service_in_active_profile_bit)
{
    return (GetInstance<dp_service_apiMock>()
           .DBS_DB_UpdateServiceInActiveProfile(is_set_service_in_active_profile_bit));
}
SYSTEM_STATUS DBS_DB_GetServiceLogoFilePath(DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file)
{
    return (GetInstance<dp_service_apiMock>().DBS_DB_GetServiceLogoFilePath(logo_file));
}

}
