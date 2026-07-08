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
 * cmcf_evolutionMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for systemconfig_common.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef SYSTEMCONFIG_MOCK_HEADER
#define SYSTEMCONFIG_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include <stdint.h>
#include <stdbool.h>
#include "EvoMockBase.h"

/* To add the Header included in the original systemconfig_common.h file
    which are C headers
*/
#ifdef __cplusplus
extern "C" {
#endif

#include "systemconfig_common.h"
#include "system_common.h"
#include "systemconfig.h"
#include "nds/xstd.h"
#include "systemlang.h"
#include "systemlocator.h"
#include "systemlocator_xsi.h"
#include "systemlocator_xsi2.h"
#include "systemstring.h"
#include "systemtime.h"
#include "systemutil.h"
#include "systemutil_ctx.h"
#include "systemutil_dlist.h"
#include "systemutil_json.h"

#include "dbengine_api.h"
#include "unzip_util.h"

#ifdef __cplusplus
}
#endif

/* Avoid including unzip.h directly in this C++ mock header because the
 * cmcf_evolution zlib ioapi.h chain introduces unmatched extern "C" blocks
 * in C++ builds. We only need opaque unzip types and unzip util APIs here.
 */
typedef void* unzFile;
typedef struct unz_file_info_s unz_file_info;

using namespace ::testing;

class cmcf_evolutionMock : public EvoModuleMock
{
public:
    virtual ~cmcf_evolutionMock(){}

    /* Mock APIs for System Configuration Interface */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_Term, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_GetVersionString, (char *pStaticVersionString), ());
	/* Mock APIs for File Operations */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_OpenFile, (const char *filename, SYSTEMCONFIG_HANDLE *handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_CloseFile, (SYSTEMCONFIG_HANDLE handle), ());

    /* Mock APIs for Value Retrieval */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_GetIntegerValue, (SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, uint32_t *value), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_GetBooleanValue, (SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, bool *value), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMCONFIG_GetStringValue, (SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, uint32_t *buffer_len, char *buffer), ());

    /* Mock APIs for Status Handling */
    MOCK_METHOD(const char*, SYSTEMCONFIG_GetStatusString, (SYSTEM_STATUS status), ());
	
	/* Mock APIs for ISO639 Language Mapping */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_MapIso639, (const uint8_t *iso639, SYSTEMLANG_ISO639 *language), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_GetIso639Code, (SYSTEMLANG_ISO639 language, SYSTEMLANG_ISO639_CODE *iso639), ());

    /* Mock APIs for Language Management */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_Set, (SYSTEMLANG_ISO639 *dest, const SYSTEMLANG_ISO639 *src), ());

    /* Mock APIs for ISO639 Representation */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_GetIso639Representation, (SYSTEMLANG_ISO639 language, SYSTEMLANG_ALPHA_FORMAT format, SYSTEMLANG_ISO639_CODE *iso639), ());

    /* Mock APIs for Language Comparison */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_Compare, (const SYSTEMLANG_ISO639 *language1, const SYSTEMLANG_ISO639 *language2, bool *result), ());

    /* Mock APIs for Serialization and Deserialization */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_Serialize, (const SYSTEMLANG_ISO639 *language, uint8_t *buffer, int *size), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_DeSerialize, (uint8_t *buffer, SYSTEMLANG_ISO639 *language, int *size), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_GetSerializedSize, (const SYSTEMLANG_ISO639 *language, int *size), ());

    /* Mock APIs for Code Format Conversion */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLANG_ConvertIso639CodeFormat, (SYSTEMLANG_ALPHA_FORMAT in_format, SYSTEMLANG_ALPHA_FORMAT out_format, SYSTEMLANG_ISO639_CODE *in_iso639, SYSTEMLANG_ISO639_CODE *out_iso639), ());
	
	/* Mock APIs for System Locator Initialization */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_Init, (), ());

    /* Mock APIs for Locator Property Operations */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_CloneProperties, (SYSTEMLOCATOR_Handle destination_handle, SYSTEMLOCATOR_Handle source_handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_CompareProperties, (SYSTEMLOCATOR_Handle handle_1, SYSTEMLOCATOR_Handle handle_2, bool *match_ptr), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_Compare, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Handle other_locator_handle, bool *match), ());

    /* Mock APIs for Locator Creation and Management */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_Create, (uint8_t *external_representationPtr, SYSTEMLOCATOR_Handle *handlePtr), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_CreateEmpty, (SYSTEMLOCATOR_Protocol protocol, SYSTEMLOCATOR_Type type, SYSTEMLOCATOR_Handle *handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_Clone, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Handle *clone_handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_Delete, (SYSTEMLOCATOR_Handle handle), ());

#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
    /* Mock APIs for Debug Version Functions */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_CreateDebug, (uint8_t *external_representationPtr, SYSTEMLOCATOR_Handle *handlePtr, const char *file, const int line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_CreateEmptyDebug, (SYSTEMLOCATOR_Protocol protocol, SYSTEMLOCATOR_Type type, SYSTEMLOCATOR_Handle *handle, const char *file, const int line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_CloneDebug, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Handle *clone_handle, const char *file, const int line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_DeleteDebug, (SYSTEMLOCATOR_Handle handle, const char *file, const int line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_SerializeDebug, (const SYSTEMLOCATOR_Handle handle, uint8_t* const buffer, uint32_t* const size, const char *file, const int line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_DeSerializeDebug, (const uint8_t* const serializedBuffer, SYSTEMLOCATOR_Handle* const handle, uint32_t* const bytesReadPtr, const char *file, const int line), ());
#endif

    /* Mock APIs for Locator Information Retrieval */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_GetType, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Type *locator_type), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_GetProtocol, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Protocol *locator_protocol), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_GetSize, (SYSTEMLOCATOR_Handle handle, uint32_t *size), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_GetURI, (SYSTEMLOCATOR_Handle handle, uint32_t max_size, uint8_t *external_representation), ());

    /* Mock APIs for Property Management */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_GetIntegerProperty, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Propid property_id, uint32_t *property_value), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_SetIntegerProperty, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Propid property_id, uint32_t property_value), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_GetStringProperty, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Propid property_id, uint32_t max_size, uint8_t *property_value), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_SetStringProperty, (SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Propid property_id, uint8_t *property_value), ());

    /* Mock APIs for Serialization and Deserialization */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_Serialize, (const SYSTEMLOCATOR_Handle handle, uint8_t* const buffer, uint32_t* const size), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_DeSerialize, (const uint8_t* const serializedBuffer, SYSTEMLOCATOR_Handle* const handle, uint32_t* const bytesReadPtr), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_GetSerializedSize, (const SYSTEMLOCATOR_Handle handle, uint32_t* const size), ());

    /* Mock APIs for System Locator Termination and Version Information */
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_Term, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMLOCATOR_GetVersionString, (char* pStaticVersionString), ());
	
	MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_Term, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_Create, (const uint8_t *encodedString, uint8_t byteLength, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, bool clonable, SYSTEMSTRING_Handle *handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_CreateLong, (const uint8_t *encodedString, uint16_t byteLength, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, bool clonable, SYSTEMSTRING_Handle *handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_Clone, (SYSTEMSTRING_Handle handle, SYSTEMSTRING_Handle *clonedString), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_Destroy, (SYSTEMSTRING_Handle handle), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetByteLength, (SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding encoding, uint32_t *byteLength), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetCharacterLength, (SYSTEMSTRING_Handle handle, uint32_t *charLength), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetPrefixLength, (SYSTEMSTRING_Handle handle, uint8_t *prefix_length), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetEncoding, (SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding *encoding), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetLanguage, (SYSTEMSTRING_Handle handle, SYSTEMLANG_ISO639 *language), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_IsClonable, (SYSTEMSTRING_Handle handle, bool *clonable), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetBytes, (SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding encoding, uint32_t maxLength, uint32_t *actualLength, uint8_t *buffer), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_CharacterCompare, (SYSTEMSTRING_Character char1, SYSTEMSTRING_Character char2, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, int *result), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetCharacterAt, (SYSTEMSTRING_Handle handle, uint32_t position, SYSTEMSTRING_Character *character), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_Compare, (SYSTEMSTRING_Handle handle1, SYSTEMSTRING_Handle handle2, SYSTEMLANG_ISO639 language, SYSTEMSTRING_CompareResult *result), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetVersionString, (char *pStaticVersionString), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_Serialize, (SYSTEMSTRING_Handle handle, uint8_t *buffer, uint32_t *bufferLength), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_DeSerialize, (SYSTEMSTRING_Handle *handle, const uint8_t *buffer, uint32_t *bufferLength), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_GetSerializedSize, (SYSTEMSTRING_Handle handle, uint32_t *size), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_Equals, (SYSTEMSTRING_Handle handle1, SYSTEMSTRING_Handle handle2, bool *equals), ());
#ifdef SYSTEMSTRING_ALLOC_DEBUG
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_CreateDebug, (const uint8_t *encodedString, uint8_t byteLength, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, bool clonable, SYSTEMSTRING_Handle *handle, const char *client, const char *file, int32_t line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_CreateLongDebug, (const uint8_t *encodedString, uint16_t byteLength, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, bool clonable, SYSTEMSTRING_Handle *handle, const char *client, const char *file, int32_t line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_CloneDebug, (SYSTEMSTRING_Handle handle, SYSTEMSTRING_Handle *clonedString, const char *client, const char *file, int32_t line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_DeSerializeDebug, (SYSTEMSTRING_Handle *handle, const uint8_t *buffer, uint32_t *bufferLength, const char *client, const char *file, int32_t line), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMSTRING_DestroyDebug, (SYSTEMSTRING_Handle handle, const char *client, const char *file, int32_t line), ());
#endif
    // Mock APIs for SYSTEMTIME public functions
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_GetTime, (SYSTEMTIME_TIMEDATE *systemtime), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_GetTimeMillis, (SYSTEMTIME_TIMEDATE *systemtime, uint32_t *milliseconds), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_GetVersionString, (char *pStaticVersionString), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_ConvertClockCalendarToTimeDate, (const SYSTEMTIME_CLOCK_CALENDAR *clockcalendar, SYSTEMTIME_TIMEDATE *systemtime), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_ConvertTimeDateToClockCalendar, (SYSTEMTIME_TIMEDATE systemtime, SYSTEMTIME_CLOCK_CALENDAR *clockcalendar), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_AddSeconds, (SYSTEMTIME_TIMEDATE *systemtime, int32_t seconds), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_Compare, (SYSTEMTIME_TIMEDATE systemtime1, SYSTEMTIME_TIMEDATE systemtime2, int32_t *result), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_LocalToUtc, (SYSTEMTIME_TIMEDATE *time_to_convert), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_UtcToLocal, (SYSTEMTIME_TIMEDATE *time_to_convert), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_DebugString, (SYSTEMTIME_TIMEDATE systemtime, char *buffer, int32_t *size), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_GetDifference, (SYSTEMTIME_TIMEDATE systemtime1, SYSTEMTIME_TIMEDATE systemtime2, int32_t *difference), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_GetLocalTimeOffset, (int32_t *offset_secs), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_SetFutureOffset, (const SYSTEMTIME_CLOCK_CALENDAR *time_of_change, int32_t offset_secs), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_SetTime, (const SYSTEMTIME_CLOCK_CALENDAR *utc_time, int32_t local_offset), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_GetLocalTime, (SYSTEMTIME_TIMEDATE *systemtime), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_Term, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_GetClockCalenderStr, (int32_t size, char* timeBuffer), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMTIME_GetClockTimeStr, (int32_t size, char* timeBuffer), ());
	MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_GetVersionString, (char *pStaticVersionString), ());
	
	// Mock APIs for SYSTEMUTIL_CTX public functions
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_CTX_ContextCreate, (SYSTEMUTIL_CTX_Context * context, SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc, SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc, SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc, SYSTEMUTIL_CTX_PrintErrFunc printErrFunc), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_CTX_ContextDestroy, (SYSTEMUTIL_CTX_Context context), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_CTX_ContextSetPrintMsgFunc, (SYSTEMUTIL_CTX_Context context, SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc), ()); 
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_CTX_ContextSetPrintErrFunc, (SYSTEMUTIL_CTX_Context context, SYSTEMUTIL_CTX_PrintErrFunc printErrFunc), ());
	MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Term, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Create, (SYSTEMUTIL_DLIST_List_t *list, SYSTEMUTIL_CTX_Context ctx, SYSTEMUTIL_DLIST_Count_t max_count), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Destroy, (SYSTEMUTIL_DLIST_List_t list), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_DestroyNodes, (SYSTEMUTIL_DLIST_List_t list), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_InsertAfter, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t new_node, SYSTEMUTIL_DLIST_ListNode_t current_node), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_InsertBefore, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t new_node, SYSTEMUTIL_DLIST_ListNode_t current_node), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Remove, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t del_node), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Process, (SYSTEMUTIL_DLIST_List_t list, void *context, SYSTEMUTIL_DLIST_ProcessFunc_t function), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Transfer, (SYSTEMUTIL_DLIST_List_t dest, SYSTEMUTIL_DLIST_List_t source, SYSTEMUTIL_DLIST_ListNode_t first), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_NodeCreate, (SYSTEMUTIL_DLIST_ListNode_t *node, SYSTEMUTIL_CTX_Context ctx, void *data), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_NodeDestroy, (SYSTEMUTIL_DLIST_ListNode_t node), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Contains, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node, bool *result), ());
    MOCK_METHOD(SYSTEMUTIL_DLIST_ListNode_t, SYSTEMUTIL_DLIST_Find, (SYSTEMUTIL_DLIST_List_t list, const void *key, SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t match), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_IsEmpty, (SYSTEMUTIL_DLIST_List_t list, bool *result), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_IsFull, (SYSTEMUTIL_DLIST_List_t list, bool *result), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Append, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Prepend, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node), ());
    MOCK_METHOD(SYSTEMUTIL_DLIST_ListNode_t, SYSTEMUTIL_DLIST_First, (SYSTEMUTIL_DLIST_List_t list), ());
    MOCK_METHOD(SYSTEMUTIL_DLIST_ListNode_t, SYSTEMUTIL_DLIST_Last, (SYSTEMUTIL_DLIST_List_t list), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_Count, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_Count_t *result), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_RemoveFirst, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t *node), ());
    MOCK_METHOD(void*, SYSTEMUTIL_DLIST_NodeGet, (SYSTEMUTIL_DLIST_ListNode_t node), ());
    MOCK_METHOD(SYSTEMUTIL_DLIST_ListNode_t, SYSTEMUTIL_DLIST_Next, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node), ());
    MOCK_METHOD(SYSTEMUTIL_DLIST_ListNode_t, SYSTEMUTIL_DLIST_Prev, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_InsertSorted, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node, SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_NodePut, (SYSTEMUTIL_DLIST_ListNode_t lnode, void *data), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_DLIST_RemoveLast, (SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t *lnode), ());
	// Mock APIs for SYSTEMUTIL_JSON public functions
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Init, (), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Term, (), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Parse, (const char *value, SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(char *, SYSTEMUTIL_JSON_Print, (const SYSTEMUTIL_JSON_Item item, SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(char *, SYSTEMUTIL_JSON_PrintUnformatted, (const SYSTEMUTIL_JSON_Item item, SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Item_CreateNull, (SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Item_CreateBool, (bool b, SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Item_CreateUInt32, (uint32_t num, SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Item_CreateUInt64, (xuint64_t num, SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Item_CreateString, (const char *string, SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Item_CreateArray, (SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Item_CreateObject, (SYSTEMUTIL_CTX_Context ctx), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Item_Delete, (SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item_Type, SYSTEMUTIL_JSON_Item_GetType, (const SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(const char *, SYSTEMUTIL_JSON_Item_GetString, (const SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(const char *, SYSTEMUTIL_JSON_Item_GetKey, (const SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(bool, SYSTEMUTIL_JSON_Item_GetBool, (const SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(uint32_t, SYSTEMUTIL_JSON_Item_GetUInt32, (const SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(xuint64_t, SYSTEMUTIL_JSON_Item_GetUInt64, (const SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(int32_t, SYSTEMUTIL_JSON_Item_GetInt32, (const SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Object_AddItem, (SYSTEMUTIL_JSON_Item object, const char *name, SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Object_GetItem, (const SYSTEMUTIL_JSON_Item object, const char *name), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Object_ReplaceItem, (SYSTEMUTIL_JSON_Item object, const char *name, SYSTEMUTIL_JSON_Item newItem), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Object_RemoveItem, (SYSTEMUTIL_JSON_Item object, const char *name), ());
    MOCK_METHOD(uint32_t, SYSTEMUTIL_JSON_Array_GetSize, (const SYSTEMUTIL_JSON_Item array), ());
    MOCK_METHOD(SYSTEMUTIL_JSON_Item, SYSTEMUTIL_JSON_Array_GetItem, (const SYSTEMUTIL_JSON_Item array, uint32_t index), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Array_AddItem, (SYSTEMUTIL_JSON_Item array, SYSTEMUTIL_JSON_Item item), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Array_ReplaceItem, (SYSTEMUTIL_JSON_Item array, uint32_t index, SYSTEMUTIL_JSON_Item newitem), ());
    MOCK_METHOD(SYSTEM_STATUS, SYSTEMUTIL_JSON_Array_RemoveItem, (SYSTEMUTIL_JSON_Item array, uint32_t index), ());
    
    /* Mock APIs for DBENGINE public functions */
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Open, (const char* db_name, DBENGINE_API_DbContext** pDbContext), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Prepare, (DBENGINE_API_DbContext *pDbContext, char *in_sql, int32_t in_len, DBENGINE_API_Stmt **pStmt, const char **pzTail), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_BindInt, (DBENGINE_API_Stmt *pPrepStmt, int32_t element, int32_t value), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_CountColumns, (DBENGINE_API_Stmt* stmt, uint32_t *nCol), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_ColumnType, (DBENGINE_API_Stmt* stmt, int iCol, DBENGINE_API_ColType *colType), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_ColumnInt, (DBENGINE_API_Stmt* stmt, int iCol, int32_t *ivalue), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Step, (DBENGINE_API_Stmt* stmt), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Exec, (DBENGINE_API_DbContext* pDbContext, const char* query_string, DBENGINE_API_Callback callback, void *pArg, char **pErrMsg), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Reset, (DBENGINE_API_Stmt *pPrepStmt), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Finalize, (DBENGINE_API_Stmt *pPrepStmt), ());
    MOCK_METHOD(SYSTEM_STATUS, DBENGINE_API_Close, (DBENGINE_API_DbContext *pDbContext), ());
    
    /* Mock APIs for XZ Compression Operations */
    MOCK_METHOD(SYSTEM_STATUS, XZ_API_UncompressFile, (uint8_t *input_file, int8_t *output_file), ());

    /* Mock APIs for unzip Operations */
    MOCK_METHOD(unzFile, unzOpen, (const char *path), ());
    MOCK_METHOD(int, unzClose, (unzFile file), ());
    MOCK_METHOD(int, unzGoToFirstFile, (unzFile file), ());
    MOCK_METHOD(int, unzLocateFile, (unzFile file, const char *file_name, int case_sensitivity), ());
    MOCK_METHOD(int, unzGetCurrentFileInfo, (unzFile file, unz_file_info *file_info,
                                             char *file_name, unsigned long file_name_buffer_size,
                                             void *extra_field, unsigned long extra_field_buffer_size,
                                             char *comment, unsigned long comment_buffer_size), ());
    MOCK_METHOD(int, unzOpenCurrentFile, (unzFile file), ());
    MOCK_METHOD(int, unzReadCurrentFile, (unzFile file, void *buffer, unsigned length), ());
    MOCK_METHOD(int, unzCloseCurrentFile, (unzFile file), ());
    MOCK_METHOD(int, unzip_directory, (char *path_name, char *file_name), ());
    MOCK_METHOD(int, unzip_directory_to, (char *path_name, char *file_name, char *dest_path), ());
};

#ifdef __cplusplus
extern "C" {
#endif

/* Mock Global Constants for SYSTEMLANG_ISO639 */
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_any;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_none;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_english;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_french;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_german;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_hebrew;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_korean;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_portuguese;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_russian;
extern const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_spanish;

#ifdef __cplusplus
}
#endif

#endif /* SYSTEMCONFIG_MOCK_HEADER */