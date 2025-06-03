/*
 * Copyright (c) Synamedia Limited 2024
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
 * service_apiMock.h
 * ============================
 *
 * @Author -Sheetalkumar Surapur
 * @Created date - 11-04-2025
 *
 * @brief This file contains the Mock Class header file GTest L1 Test cases
    for service_api.c file. it uses Unique class object to handle C to CPP call transition.
 */

#ifndef SERVICE_API_MOCK_HEADER
#define SERVICE_API_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>

/* ANSI includes */
#include <stdio.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "type.h"

#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"

/* CMCF Includes */
#include "system_common.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "service_db_cfg.h"
#include "service_db.h"

#include "blocked.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "onsim.h"
#include "favourites.h"
#include "dvbsim.h"
#include "locator.h"
#include "storage.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "service_query.h"
#include "dbutil.h"

#ifdef __cplusplus
}
#endif

#include "EvoMockBase.h"

using namespace ::testing;

class dp_service_apiMock : public EvoModuleMock
{
public:
    virtual ~dp_service_apiMock() {}

    /* Mock methods for external functions */
    MOCK_METHOD(SYSTEM_STATUS, DBS_FAV_UpdateDB, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_BLK_UpdateDB, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DBC_NotifyClient, (DBC_CLIENT_HANDLE client_handle,
                                                  uint32_t event_id, void *event_data), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_FAV_CommitList, (DBC_CLIENT_HANDLE client_handle,
                                                    NVRAM_FAVORITE_CHANNEL *service_list), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_BLK_CommitList, (DBC_CLIENT_HANDLE client_handle,
                                                    NVRAM_BLOCKED_CHANNEL *service_list), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_DB_UpdateDB, (char *service_list), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_GetNITAuthorizationStatus, (DBS_UNAUTHORIZE_NIT_TABLE_STATUS *nit_status), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_BAT_EnableAllEITScheduleInfo, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_BAT_DisableAllEITScheduleInfo, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_BAT_DisableEITScheduleInfo, (uint8_t delivery_tag), ());
    MOCK_METHOD(STATUS, DBUTIL_GetServiceInfoByLocator, (LOCATOR *service_locator, EPG_SERVICE_INFO *serv_info, 
                                                         EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info, USHORT *serv_index), ());
    MOCK_METHOD(STATUS, DBUTIL_GetServiceInfoByLCN, (USHORT pseudo_ch, EPG_SERVICE_INFO *serv_info,
                                                     EXTENDED_DVB_SERVICE_INFO *ex_dvb_serv_info, USHORT *serv_index), ());
    MOCK_METHOD(STATUS, DBUTIL_GetAlternateServiceLocator, (DP_ALTERNATE_SERVICE_FILTER_TYPE filter_type, LOCATOR *service_locator), ());
    MOCK_METHOD(STATUS, SERVICEQUERY_GetServiceIndexList, (DBS_DB_SERVICE_TYPE db_service_type, EPG_SERVICE_LIST_FILTER *filter,
                                                           LIST_SORT_CRITERIA *sort_criteria, DBS_FILTERED_LIST *filtered_list), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_DB_ResetDb, (DBS_DB_SERVICE_TYPE db_service_type), ());
    MOCK_METHOD(DBC_CLIENT_HANDLE, DBSAdapter_GetClientHandle, (), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_DB_UpdateServiceInActiveProfile, (BOOLEAN is_set_service_in_active_profile_bit), ());
    MOCK_METHOD(SYSTEM_STATUS, DBS_DB_GetServiceLogoFilePath, (DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file), ());
};

#endif /* SERVICE_API_MOCK_HEADER */
