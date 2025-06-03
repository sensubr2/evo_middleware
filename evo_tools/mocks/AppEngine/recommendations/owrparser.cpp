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
 * owrparser.cpp
 * ============================
 *
 * @Author - Gemini Code Assist
 * @Created date - [26-05-2025]
 *
 * @brief This file contains the Mock Functions Implementation for GTest L1 Test cases
          for owrparser.c file. It uses the AppEngine_OwrParserMock class object
          to handle C to CPP call transition.
 */

#include "owrparserMock.h"

/* Mock Function Implementation */

#ifdef __cplusplus
extern "C" {
#endif

SDBM_CLIENT_HANDLE SDBMAdapter_GetHandle()
{
    return GetInstance<AppEngine_OwrParserMock>().SDBMAdapter_GetHandle();
}

STATUS CLIENT_GetOWRDVBServiceFilterMask(ULONG *servicemask)
{
    return GetInstance<AppEngine_OwrParserMock>().CLIENT_GetOWRDVBServiceFilterMask(servicemask);
}

void OWRDATABASE_MakeSwimlaneDatabaseInvalid(void)
{
    GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_MakeSwimlaneDatabaseInvalid();
}

void OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase(void)
{
    GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase();
}

void OWRDATABASE_MakeSwimlaneItemDatabaseInvalid(void)
{
    GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_MakeSwimlaneItemDatabaseInvalid();
}

void OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount(void)
{
    GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount();
}

void OWRDATABASE_RemoveInvalidNodesFromSwimlaneItemDatabase(void)
{
    GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_RemoveInvalidNodesFromSwimlaneItemDatabase();
}

OWR_SWIMLANE_LIST_NODE* OWRDATABASE_CreateTempSwimlaneNode(void)
{
    return GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_CreateTempSwimlaneNode();
}

void OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase(OWR_SWIMLANE_LIST_NODE* new_swimlane_node)
{
    return GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase(new_swimlane_node);
}

void OWRDATABASE_DeleteSwimlaneNode(OWR_SWIMLANE_LIST_NODE** new_swimlane_node)
{
    GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_DeleteSwimlaneNode(new_swimlane_node);
}

OWR_SWIMLANE_ITEM_LIST_NODE* OWRDATABASE_CreateTempSwimlaneItemNode(void)
{
    return GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_CreateTempSwimlaneItemNode();
}

BOOLEAN OWRDATABASE_CheckIfSwimlaneitemExists(SERVICE_REF* service_ref)
{
    return GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_CheckIfSwimlaneitemExists(service_ref);
}

void OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase(OWR_SWIMLANE_ITEM_LIST_NODE* new_item_node)
{
    GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase(new_item_node);
}

void OWRDATABASE_DeleteSwimlaneItemNode(OWR_SWIMLANE_ITEM_LIST_NODE** new_item_node, BOOLEAN item_in_db)
{
    GetInstance<AppEngine_OwrParserMock>().OWRDATABASE_DeleteSwimlaneItemNode(new_item_node, item_in_db);
}

STATUS SEQUERYAPI_GetList(SE_LIST_PARAM* se_list_param, USHORT start_index, USHORT* num_items, void* list_buffer)
{
    return GetInstance<AppEngine_OwrParserMock>().SEQUERYAPI_GetList(se_list_param, start_index, num_items, list_buffer);
}

STATUS APPBASE_MemSet(void *ptr, ULONG value, ULONG size)
{
    return GetInstance<AppEngine_OwrParserMock>().APPBASE_MemSet(ptr, value, size);
}

STATUS APPBASE_MemCpy(void *dest, const void *src, ULONG size)
{
    return GetInstance<AppEngine_OwrParserMock>().APPBASE_MemCpy(dest, src, size);
}

STATUS ENGAPIAppBaseGetCurrentLocalTimeAsLong(ULONG *ansi_time)
{
    return GetInstance<AppEngine_OwrParserMock>().ENGAPIAppBaseGetCurrentLocalTimeAsLong(ansi_time);
}

STATUS ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ULONG ansi_time, ANSI_TIME *ansi_tm)
{
    return GetInstance<AppEngine_OwrParserMock>().ENGAPIAppBaseConvertAnsiTimeToAnsiTM(ansi_time, ansi_tm);
}

ULONG APPBASE_ConvertStringToInt(UBYTE *str, UBYTE start_index, UBYTE length, UBYTE base)
{
    return GetInstance<AppEngine_OwrParserMock>().APPBASE_ConvertStringToInt(str, start_index, length, base);
}

BOOLEAN APPBASE_CompareDVBServiceRef(SERVICE_REF *srv_ref1, SERVICE_REF *srv_ref2)
{
    return GetInstance<AppEngine_OwrParserMock>().APPBASE_CompareDVBServiceRef(srv_ref1, srv_ref2);
}

STATUS ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet(SERVICE_REF *service_ref, UBYTE *service_uri)
{
    return GetInstance<AppEngine_OwrParserMock>().ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet(service_ref, service_uri);
}

STATUS ENGAPIAppBaseGetDvbServiceTripletFromServiceURI(UBYTE *service_uri, SERVICE_REF *service_ref)
{
    return GetInstance<AppEngine_OwrParserMock>().ENGAPIAppBaseGetDvbServiceTripletFromServiceURI(service_uri, service_ref);
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context *p_context, SYSTEMUTIL_CTX_AllocMemFunc alloc_func, SYSTEMUTIL_CTX_FreeMemFunc free_func, SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc, SYSTEMUTIL_CTX_PrintMsgFunc printErrFunc)
{
    return GetInstance<AppEngine_OwrParserMock>().SYSTEMUTIL_CTX_ContextCreate(p_context, alloc_func, free_func, printMsgFunc, printErrFunc);
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Parse(const char *string, SYSTEMUTIL_CTX_Context context)
{
    return GetInstance<AppEngine_OwrParserMock>().SYSTEMUTIL_JSON_Parse(string, context);
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Object_GetItem(SYSTEMUTIL_JSON_Item object, const char *string)
{
    return GetInstance<AppEngine_OwrParserMock>().SYSTEMUTIL_JSON_Object_GetItem(object, string);
}

SYSTEMUTIL_JSON_Item_Type SYSTEMUTIL_JSON_Item_GetType(SYSTEMUTIL_JSON_Item item)
{
    return GetInstance<AppEngine_OwrParserMock>().SYSTEMUTIL_JSON_Item_GetType(item);
}

uint32_t SYSTEMUTIL_JSON_Array_GetSize(const SYSTEMUTIL_JSON_Item array_item)
{
    return GetInstance<AppEngine_OwrParserMock>().SYSTEMUTIL_JSON_Array_GetSize(array_item);
}

SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Array_GetItem(const SYSTEMUTIL_JSON_Item array_item, uint32_t index)
{
    return GetInstance<AppEngine_OwrParserMock>().SYSTEMUTIL_JSON_Array_GetItem(array_item, index);
}

uint32_t SYSTEMUTIL_JSON_Item_GetUInt32(SYSTEMUTIL_JSON_Item item)
{
    return GetInstance<AppEngine_OwrParserMock>().SYSTEMUTIL_JSON_Item_GetUInt32(item);
}

const char* SYSTEMUTIL_JSON_Item_GetString(SYSTEMUTIL_JSON_Item item)
{
    return GetInstance<AppEngine_OwrParserMock>().SYSTEMUTIL_JSON_Item_GetString(item);
}

STATUS SDBM_API_CreateFilteredList(SDBM_CLIENT_HANDLE handle, SDBM_FILTERED_LIST *filtered_list, EPG_SERVICE_LIST_FILTER *filter, LIST_SORT_CRITERIA *sort_criteria, SDBM_DB_TYPE db_type)
{
    return GetInstance<AppEngine_OwrParserMock>().SDBM_API_CreateFilteredList(handle, filtered_list, filter, sort_criteria, db_type);
}

STATUS SDBM_API_GetDvbServiceInfoByIndex(DVB_SERVICE_INFO *serv_info, USHORT index, SDBM_DB_TYPE db_type)
{
    return GetInstance<AppEngine_OwrParserMock>().SDBM_API_GetDvbServiceInfoByIndex(serv_info, index, db_type);
}

STATUS SDBM_API_IsServiceRefIsInDb(SDBM_CLIENT_HANDLE handle, LOCATOR *locator, BOOLEAN *is_found, USHORT *service_index, SDBM_DB_TYPE db_type)
{
    return GetInstance<AppEngine_OwrParserMock>().SDBM_API_IsServiceRefIsInDb(handle, locator, is_found, service_index, db_type);
}

STATUS CASERVICEMAPPING_GetServiceCAStatus(LOCATOR *service_locator, SERVICE_SUBSCRIPTION_STATUS *subscription_status)
{
    return GetInstance<AppEngine_OwrParserMock>().CASERVICEMAPPING_GetServiceCAStatus(service_locator, subscription_status);
}

STATUS DVBSIM_CheckIfServRefIsInTable(LOCATOR *locator, BOOLEAN *is_found, USHORT *service_index)
{
    return GetInstance<AppEngine_OwrParserMock>().DVBSIM_CheckIfServRefIsInTable(locator, is_found, service_index);
}

STATUS ENGAPIDvbSimGetServiceType(LOCATOR *locator, SERVICE_TYPE *service_type)
{
    return GetInstance<AppEngine_OwrParserMock>().ENGAPIDvbSimGetServiceType(locator, service_type);
}

ULONG DVBSIM_ServTypeMaskFromServType(SERVICE_TYPE service_type)
{
    return GetInstance<AppEngine_OwrParserMock>().DVBSIM_ServTypeMaskFromServType(service_type);
}

STATUS APIStrLen(const UBYTE *str, USHORT *len)
{
    return GetInstance<AppEngine_OwrParserMock>().APIStrLen(str, len);
}

STATUS APIStrnCpy(UBYTE *dest, const UBYTE *src, USHORT max_len)
{
    return GetInstance<AppEngine_OwrParserMock>().APIStrnCpy(dest, src, max_len);
}

#ifdef __cplusplus
}
#endif

