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
 * owrparserMock.h
 * ============================
 *
 * @Author - Basavantakumar
 * @Created date - [26-05-2025]
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for owrparser.c file.
 */

#ifndef OWRPARSER_MOCK_HEADER
#define OWRPARSER_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h" // Assuming this is a common base for mocks

#ifdef __cplusplus
extern "C" {
#endif

/* General Includes from owrparser.c */
#include <time.h>
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "apisvm.h"
#include "appevent.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apigui.h"
#include "locator.h"

/* One way Recommendations Includes */
#include "owrparser.h"
#include "recommendations.h" // For types like OWR_SWIMLANE_ITEM if used in mocked signatures
#include "owrdatabase.h"   // For OWRDATABASE_* functions and related types

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* System util includes for JSON functionalities */
#include "systemutil_ctx.h"
#include "systemutil_json.h"

/* SE Specefic */
#include "setypes.h"
#include "sequery.h" // For SEQUERYAPI_GetList and SE_LIST_PARAM

#include "sdbm.h" // For SDBM_API_*, SDBM_CLIENT_HANDLE and related types
#include "memcfg.h"

#include "caservicemapping.h" // For CASERVICEMAPPING_GetServiceCAStatus and SERVICE_SUBSCRIPTION_STATUS
#include "appbase.h"         // For APPBASE_*, ENGAPIAppBase* functions
#include "dvbsim.h"          // For DVBSIM_*, ENGAPIDvbSim* functions and related types

/* For Logger */
#include "appenglog.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

class AppEngine_OwrParserMock : public EvoModuleMock
{
public:
    virtual ~AppEngine_OwrParserMock(){}

    /* Mock APIs */
    MOCK_METHOD(SDBM_CLIENT_HANDLE, SDBMAdapter_GetHandle, (), ());
    MOCK_METHOD(STATUS, CLIENT_GetOWRDVBServiceFilterMask, (ULONG *servicemask), ());

    MOCK_METHOD(void, OWRDATABASE_MakeSwimlaneDatabaseInvalid, (), ());
    MOCK_METHOD(void, OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase, (), ());
    MOCK_METHOD(void, OWRDATABASE_MakeSwimlaneItemDatabaseInvalid, (), ());
    MOCK_METHOD(void, OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount, (), ());
    MOCK_METHOD(void, OWRDATABASE_RemoveInvalidNodesFromSwimlaneItemDatabase, (), ());
    MOCK_METHOD(OWR_SWIMLANE_LIST_NODE*, OWRDATABASE_CreateTempSwimlaneNode, (), ());
    MOCK_METHOD(void, OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase, (OWR_SWIMLANE_LIST_NODE* new_swimlane_node), ());
    MOCK_METHOD(void, OWRDATABASE_DeleteSwimlaneNode, (OWR_SWIMLANE_LIST_NODE** new_swimlane_node), ());
    MOCK_METHOD(OWR_SWIMLANE_ITEM_LIST_NODE*, OWRDATABASE_CreateTempSwimlaneItemNode, (), ());
    MOCK_METHOD(BOOLEAN, OWRDATABASE_CheckIfSwimlaneitemExists, (SERVICE_REF* service_ref), ());
    MOCK_METHOD(void, OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase, (OWR_SWIMLANE_ITEM_LIST_NODE* new_item_node), ());
    MOCK_METHOD(void, OWRDATABASE_DeleteSwimlaneItemNode, (OWR_SWIMLANE_ITEM_LIST_NODE** new_item_node, BOOLEAN item_in_db), ());
    MOCK_METHOD(STATUS, SEQUERYAPI_GetList, (SE_LIST_PARAM* se_list_param, USHORT start_index, USHORT* num_items, void* list_buffer), ());
    MOCK_METHOD(STATUS, APPBASE_MemSet, (void *ptr, ULONG value, ULONG size), ());
    MOCK_METHOD(STATUS, APPBASE_MemCpy, (void *dest, const void *src, ULONG size), ());
    MOCK_METHOD(STATUS, ENGAPIAppBaseGetCurrentLocalTimeAsLong, (ULONG *ansi_time), ());
    MOCK_METHOD(STATUS, ENGAPIAppBaseConvertAnsiTimeToAnsiTM, (ULONG ansi_time, ANSI_TIME *ansi_tm), ());
    MOCK_METHOD(ULONG, APPBASE_ConvertStringToInt, (UBYTE *str, UBYTE start_index, UBYTE length, UBYTE base), ());
    MOCK_METHOD(BOOLEAN, APPBASE_CompareDVBServiceRef, (SERVICE_REF *srv_ref1, SERVICE_REF *srv_ref2), ());
    MOCK_METHOD(STATUS, ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet, (SERVICE_REF *service_ref, UBYTE *service_uri), ());
    MOCK_METHOD(STATUS, ENGAPIAppBaseGetDvbServiceTripletFromServiceURI, (UBYTE *service_uri, SERVICE_REF *service_ref), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_CTX_ContextCreate, (SYSTEMUTIL_CTX_Context *p_context, SYSTEMUTIL_CTX_AllocMemFunc alloc_func, SYSTEMUTIL_CTX_FreeMemFunc free_func, SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc, SYSTEMUTIL_CTX_PrintMsgFunc printErrFunc), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Parse, (const char *string, SYSTEMUTIL_CTX_Context context), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Object_GetItem, (SYSTEMUTIL_JSON_Item object, const char *string), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item_Type, SYSTEMUTIL_JSON_Item_GetType, (SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(USHORT, SYSTEMUTIL_JSON_Array_GetSize, (const SYSTEMUTIL_JSON_Item array_item), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Array_GetItem, (const SYSTEMUTIL_JSON_Item array_item, uint32_t index), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Item_Delete, (SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(uint32_t, SYSTEMUTIL_JSON_Item_GetUInt32, (SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(const char*, SYSTEMUTIL_JSON_Item_GetString, (SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(STATUS, SDBM_API_CreateFilteredList, (SDBM_CLIENT_HANDLE handle, SDBM_FILTERED_LIST *filtered_list, 
                    EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *sort_criteria, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_GetDvbServiceInfoByIndex, (DVB_SERVICE_INFO *serv_info, USHORT index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, SDBM_API_IsServiceRefIsInDb, (SDBM_CLIENT_HANDLE handle,  LOCATOR *locator, BOOLEAN *is_found, USHORT *service_index, SDBM_DB_TYPE db_type), ());
    MOCK_METHOD(STATUS, CASERVICEMAPPING_GetServiceCAStatus, (LOCATOR *service_locator, SERVICE_SUBSCRIPTION_STATUS *subscription_status), ());
    MOCK_METHOD(STATUS, DVBSIM_CheckIfServRefIsInTable, (LOCATOR *locator, BOOLEAN *is_found, USHORT *service_index), ());
    MOCK_METHOD(STATUS, ENGAPIDvbSimGetServiceType, (LOCATOR *locator, SERVICE_TYPE *service_type), ());
    MOCK_METHOD(ULONG, DVBSIM_ServTypeMaskFromServType, (SERVICE_TYPE service_type), ());
    MOCK_METHOD(STATUS, APIStrLen, (const UBYTE *str, USHORT *len), ());
    MOCK_METHOD(STATUS, APIStrnCpy, (UBYTE *dest, const UBYTE *src, USHORT max_len), ());
};

#endif /* OWRPARSER_MOCK_HEADER */
