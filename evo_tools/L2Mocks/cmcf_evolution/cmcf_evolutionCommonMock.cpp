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
 * cmcf_evolutionMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for systemconfig_common.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "cmcf_evolutionCommonMock.h"

extern "C" {

/* Mock Function Implementation for System Configuration Interface */
SYSTEM_STATUS SYSTEMCONFIG_Init(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_Init());
}

SYSTEM_STATUS SYSTEMCONFIG_Term(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_Term());
}

SYSTEM_STATUS SYSTEMCONFIG_GetVersionString(char *pStaticVersionString)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_GetVersionString(pStaticVersionString));
}

/* Mock Function Implementation for File Operations */
SYSTEM_STATUS SYSTEMCONFIG_OpenFile(const char *filename, SYSTEMCONFIG_HANDLE *handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_OpenFile(filename, handle));
}

SYSTEM_STATUS SYSTEMCONFIG_CloseFile(SYSTEMCONFIG_HANDLE handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_CloseFile(handle));
}

/* Mock Function Implementation for Value Retrieval */
SYSTEM_STATUS SYSTEMCONFIG_GetIntegerValue(SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, uint32_t *value)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_GetIntegerValue(handle, section, keyword, value));
}

SYSTEM_STATUS SYSTEMCONFIG_GetBooleanValue(SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, bool *value)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_GetBooleanValue(handle, section, keyword, value));
}

SYSTEM_STATUS SYSTEMCONFIG_GetStringValue(SYSTEMCONFIG_HANDLE handle, const char *section, const char *keyword, uint32_t *buffer_len, char *buffer)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_GetStringValue(handle, section, keyword, buffer_len, buffer));
}

/* Mock Function Implementation for Status Handling */
const char* SYSTEMCONFIG_GetStatusString(SYSTEM_STATUS status)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMCONFIG_GetStatusString(status));
}

SYSTEM_STATUS SYSTEMLANG_MapIso639(const uint8_t *iso639, SYSTEMLANG_ISO639 *language)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_MapIso639(iso639, language));
}

SYSTEM_STATUS SYSTEMLANG_GetIso639Code(SYSTEMLANG_ISO639 language, SYSTEMLANG_ISO639_CODE *iso639)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_GetIso639Code(language, iso639));
}

/* Mock Function Implementation for Language Management */
SYSTEM_STATUS SYSTEMLANG_Set(SYSTEMLANG_ISO639 *dest, const SYSTEMLANG_ISO639 *src)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_Set(dest, src));
}

/* Mock Function Implementation for ISO639 Representation */
SYSTEM_STATUS SYSTEMLANG_GetIso639Representation(SYSTEMLANG_ISO639 language, SYSTEMLANG_ALPHA_FORMAT format, SYSTEMLANG_ISO639_CODE *iso639)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_GetIso639Representation(language, format, iso639));
}

/* Mock Function Implementation for Language Comparison */
SYSTEM_STATUS SYSTEMLANG_Compare(const SYSTEMLANG_ISO639 *language1, const SYSTEMLANG_ISO639 *language2, bool *result)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_Compare(language1, language2, result));
}

/* Mock Function Implementation for Serialization and Deserialization */
SYSTEM_STATUS SYSTEMLANG_Serialize(const SYSTEMLANG_ISO639 *language, uint8_t *buffer, int *size)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_Serialize(language, buffer, size));
}

SYSTEM_STATUS SYSTEMLANG_DeSerialize(uint8_t *buffer, SYSTEMLANG_ISO639 *language, int *size)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_DeSerialize(buffer, language, size));
}

SYSTEM_STATUS SYSTEMLANG_GetSerializedSize(const SYSTEMLANG_ISO639 *language, int *size)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_GetSerializedSize(language, size));
}

/* Mock Function Implementation for Code Format Conversion */
SYSTEM_STATUS SYSTEMLANG_ConvertIso639CodeFormat(SYSTEMLANG_ALPHA_FORMAT in_format, SYSTEMLANG_ALPHA_FORMAT out_format, SYSTEMLANG_ISO639_CODE *in_iso639, SYSTEMLANG_ISO639_CODE *out_iso639)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLANG_ConvertIso639CodeFormat(in_format, out_format, in_iso639, out_iso639));
}

/* Mock Function Implementation for System Locator Initialization */
SYSTEM_STATUS SYSTEMLOCATOR_Init(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_Init());
}

/* Mock Function Implementation for Locator Property Operations */
SYSTEM_STATUS SYSTEMLOCATOR_CloneProperties(SYSTEMLOCATOR_Handle destination_handle, SYSTEMLOCATOR_Handle source_handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_CloneProperties(destination_handle, source_handle));
}

SYSTEM_STATUS SYSTEMLOCATOR_CompareProperties(SYSTEMLOCATOR_Handle handle_1, SYSTEMLOCATOR_Handle handle_2, bool *match_ptr)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_CompareProperties(handle_1, handle_2, match_ptr));
}

SYSTEM_STATUS SYSTEMLOCATOR_Compare(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Handle other_locator_handle, bool *match)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_Compare(handle, other_locator_handle, match));
}

/* Mock Function Implementation for Locator Creation and Management */
SYSTEM_STATUS SYSTEMLOCATOR_Create(uint8_t *external_representationPtr, SYSTEMLOCATOR_Handle *handlePtr)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_Create(external_representationPtr, handlePtr));
}

SYSTEM_STATUS SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_Protocol protocol, SYSTEMLOCATOR_Type type, SYSTEMLOCATOR_Handle *handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_CreateEmpty(protocol, type, handle));
}

SYSTEM_STATUS SYSTEMLOCATOR_Clone(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Handle *clone_handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_Clone(handle, clone_handle));
}

SYSTEM_STATUS SYSTEMLOCATOR_Delete(SYSTEMLOCATOR_Handle handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_Delete(handle));
}

#ifdef __SYSTEMLOCATOR_ALLOC_DEBUG
/* Mock Function Implementation for Debug Version Functions */
SYSTEM_STATUS SYSTEMLOCATOR_CreateDebug(uint8_t *external_representationPtr, SYSTEMLOCATOR_Handle *handlePtr, const char *file, const int line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_CreateDebug(external_representationPtr, handlePtr, file, line));
}

SYSTEM_STATUS SYSTEMLOCATOR_CreateEmptyDebug(SYSTEMLOCATOR_Protocol protocol, SYSTEMLOCATOR_Type type, SYSTEMLOCATOR_Handle *handle, const char *file, const int line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_CreateEmptyDebug(protocol, type, handle, file, line));
}

SYSTEM_STATUS SYSTEMLOCATOR_CloneDebug(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Handle *clone_handle, const char *file, const int line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_CloneDebug(handle, clone_handle, file, line));
}

SYSTEM_STATUS SYSTEMLOCATOR_DeleteDebug(SYSTEMLOCATOR_Handle handle, const char *file, const int line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_DeleteDebug(handle, file, line));
}

SYSTEM_STATUS SYSTEMLOCATOR_SerializeDebug(const SYSTEMLOCATOR_Handle handle, uint8_t* const buffer, uint32_t* const size, const char *file, const int line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_SerializeDebug(handle, buffer, size, file, line));
}

SYSTEM_STATUS SYSTEMLOCATOR_DeSerializeDebug(const uint8_t* const serializedBuffer, SYSTEMLOCATOR_Handle* const handle, uint32_t* const bytesReadPtr, const char *file, const int line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_DeSerializeDebug(serializedBuffer, handle, bytesReadPtr, file, line));
}
#endif

/* Mock Function Implementation for Locator Information Retrieval */
SYSTEM_STATUS SYSTEMLOCATOR_GetType(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Type *locator_type)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_GetType(handle, locator_type));
}

SYSTEM_STATUS SYSTEMLOCATOR_GetProtocol(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Protocol *locator_protocol)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_GetProtocol(handle, locator_protocol));
}

SYSTEM_STATUS SYSTEMLOCATOR_GetSize(SYSTEMLOCATOR_Handle handle, uint32_t *size)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_GetSize(handle, size));
}

SYSTEM_STATUS SYSTEMLOCATOR_GetURI(SYSTEMLOCATOR_Handle handle, uint32_t max_size, uint8_t *external_representation)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_GetURI(handle, max_size, external_representation));
}

/* Mock Function Implementation for Property Management */
SYSTEM_STATUS SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Propid property_id, uint32_t *property_value)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_GetIntegerProperty(handle, property_id, property_value));
}

SYSTEM_STATUS SYSTEMLOCATOR_SetIntegerProperty(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Propid property_id, uint32_t property_value)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_SetIntegerProperty(handle, property_id, property_value));
}

SYSTEM_STATUS SYSTEMLOCATOR_GetStringProperty(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Propid property_id, uint32_t max_size, uint8_t *property_value)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_GetStringProperty(handle, property_id, max_size, property_value));
}

SYSTEM_STATUS SYSTEMLOCATOR_SetStringProperty(SYSTEMLOCATOR_Handle handle, SYSTEMLOCATOR_Propid property_id, uint8_t *property_value)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_SetStringProperty(handle, property_id, property_value));
}

/* Mock Function Implementation for Serialization and Deserialization */
SYSTEM_STATUS SYSTEMLOCATOR_Serialize(const SYSTEMLOCATOR_Handle handle, uint8_t* const buffer, uint32_t* const size)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_Serialize(handle, buffer, size));
}

SYSTEM_STATUS SYSTEMLOCATOR_DeSerialize(const uint8_t* const serializedBuffer, SYSTEMLOCATOR_Handle* const handle, uint32_t* const bytesReadPtr)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_DeSerialize(serializedBuffer, handle, bytesReadPtr));
}

SYSTEM_STATUS SYSTEMLOCATOR_GetSerializedSize(const SYSTEMLOCATOR_Handle handle, uint32_t* const size)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_GetSerializedSize(handle, size));
}

/* Mock Function Implementation for System Locator Termination and Version Information */
SYSTEM_STATUS SYSTEMLOCATOR_Term(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_Term());
}

SYSTEM_STATUS SYSTEMLOCATOR_GetVersionString(char* pStaticVersionString)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMLOCATOR_GetVersionString(pStaticVersionString));
}

/* Mock Function Implementation */
SYSTEM_STATUS SYSTEMSTRING_Init(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_Init());
}

SYSTEM_STATUS SYSTEMSTRING_Term(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_Term());
}

SYSTEM_STATUS SYSTEMSTRING_Create(const uint8_t *encodedString, uint8_t byteLength, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, bool clonable, SYSTEMSTRING_Handle *handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_Create(encodedString, byteLength, encoding, language, clonable, handle));
}

SYSTEM_STATUS SYSTEMSTRING_CreateLong(const uint8_t *encodedString, uint16_t byteLength, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, bool clonable, SYSTEMSTRING_Handle *handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_CreateLong(encodedString, byteLength, encoding, language, clonable, handle));
}

SYSTEM_STATUS SYSTEMSTRING_Clone(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Handle *clonedString)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_Clone(handle, clonedString));
}

SYSTEM_STATUS SYSTEMSTRING_Destroy(SYSTEMSTRING_Handle handle)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_Destroy(handle));
}

SYSTEM_STATUS SYSTEMSTRING_GetByteLength(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding encoding, uint32_t *byteLength)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetByteLength(handle, encoding, byteLength));
}

SYSTEM_STATUS SYSTEMSTRING_GetCharacterLength(SYSTEMSTRING_Handle handle, uint32_t *charLength)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetCharacterLength(handle, charLength));
}

SYSTEM_STATUS SYSTEMSTRING_GetPrefixLength(SYSTEMSTRING_Handle handle, uint8_t *prefix_length)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetPrefixLength(handle, prefix_length));
}

SYSTEM_STATUS SYSTEMSTRING_GetEncoding(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding *encoding)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetEncoding(handle, encoding));
}

SYSTEM_STATUS SYSTEMSTRING_GetLanguage(SYSTEMSTRING_Handle handle, SYSTEMLANG_ISO639 *language)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetLanguage(handle, language));
}

SYSTEM_STATUS SYSTEMSTRING_IsClonable(SYSTEMSTRING_Handle handle, bool *clonable)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_IsClonable(handle, clonable));
}

SYSTEM_STATUS SYSTEMSTRING_GetBytes(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Encoding encoding, uint32_t maxLength, uint32_t *actualLength, uint8_t *buffer)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetBytes(handle, encoding, maxLength, actualLength, buffer));
}

SYSTEM_STATUS SYSTEMSTRING_CharacterCompare(SYSTEMSTRING_Character char1, SYSTEMSTRING_Character char2, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, int *result)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_CharacterCompare(char1, char2, encoding, language, result));
}

SYSTEM_STATUS SYSTEMSTRING_GetCharacterAt(SYSTEMSTRING_Handle handle, uint32_t position, SYSTEMSTRING_Character *character)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetCharacterAt(handle, position, character));
}

SYSTEM_STATUS SYSTEMSTRING_Compare(SYSTEMSTRING_Handle handle1, SYSTEMSTRING_Handle handle2, SYSTEMLANG_ISO639 language, SYSTEMSTRING_CompareResult *result)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_Compare(handle1, handle2, language, result));
}

SYSTEM_STATUS SYSTEMSTRING_GetVersionString(char *pStaticVersionString)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetVersionString(pStaticVersionString));
}

SYSTEM_STATUS SYSTEMSTRING_Serialize(SYSTEMSTRING_Handle handle, uint8_t *buffer, uint32_t *bufferLength)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_Serialize(handle, buffer, bufferLength));
}

SYSTEM_STATUS SYSTEMSTRING_DeSerialize(SYSTEMSTRING_Handle *handle, const uint8_t *buffer, uint32_t *bufferLength)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_DeSerialize(handle, buffer, bufferLength));
}

SYSTEM_STATUS SYSTEMSTRING_GetSerializedSize(SYSTEMSTRING_Handle handle, uint32_t *size)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_GetSerializedSize(handle, size));
}

SYSTEM_STATUS SYSTEMSTRING_Equals(SYSTEMSTRING_Handle handle1, SYSTEMSTRING_Handle handle2, bool *equals)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_Equals(handle1, handle2, equals));
}

#ifdef SYSTEMSTRING_ALLOC_DEBUG
SYSTEM_STATUS SYSTEMSTRING_CreateDebug(const uint8_t *encodedString, uint8_t byteLength, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, bool clonable, SYSTEMSTRING_Handle *handle, const char *client, const char *file, int32_t line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_CreateDebug(encodedString, byteLength, encoding, language, clonable, handle, client, file, line));
}

SYSTEM_STATUS SYSTEMSTRING_CreateLongDebug(const uint8_t *encodedString, uint16_t byteLength, SYSTEMSTRING_Encoding encoding, SYSTEMLANG_ISO639 language, bool clonable, SYSTEMSTRING_Handle *handle, const char *client, const char *file, int32_t line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_CreateLongDebug(encodedString, byteLength, encoding, language, clonable, handle, client, file, line));
}

SYSTEM_STATUS SYSTEMSTRING_CloneDebug(SYSTEMSTRING_Handle handle, SYSTEMSTRING_Handle *clonedString, const char *client, const char *file, int32_t line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_CloneDebug(handle, clonedString, client, file, line));
}

SYSTEM_STATUS SYSTEMSTRING_DeSerializeDebug(SYSTEMSTRING_Handle *handle, const uint8_t *buffer, uint32_t *bufferLength, const char *client, const char *file, int32_t line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_DeSerializeDebug(handle, buffer, bufferLength, client, file, line));
}

SYSTEM_STATUS SYSTEMSTRING_DestroyDebug(SYSTEMSTRING_Handle handle, const char *client, const char *file, int32_t line)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMSTRING_DestroyDebug(handle, client, file, line));
}
#endif

/* Mock Function Implementation */
SYSTEM_STATUS SYSTEMTIME_GetTime(SYSTEMTIME_TIMEDATE *systemtime)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_GetTime(systemtime));
}

SYSTEM_STATUS SYSTEMTIME_GetTimeMillis(SYSTEMTIME_TIMEDATE *systemtime, uint32_t *milliseconds)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_GetTimeMillis(systemtime, milliseconds));
}

SYSTEM_STATUS SYSTEMTIME_GetVersionString(char *pStaticVersionString)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_GetVersionString(pStaticVersionString));
}

SYSTEM_STATUS SYSTEMTIME_ConvertClockCalendarToTimeDate(const SYSTEMTIME_CLOCK_CALENDAR *clockcalendar, SYSTEMTIME_TIMEDATE *systemtime)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_ConvertClockCalendarToTimeDate(clockcalendar, systemtime));
}

SYSTEM_STATUS SYSTEMTIME_ConvertTimeDateToClockCalendar(SYSTEMTIME_TIMEDATE systemtime, SYSTEMTIME_CLOCK_CALENDAR *clockcalendar)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime, clockcalendar));
}

SYSTEM_STATUS SYSTEMTIME_AddSeconds(SYSTEMTIME_TIMEDATE *systemtime, int32_t seconds)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_AddSeconds(systemtime, seconds));
}

SYSTEM_STATUS SYSTEMTIME_Compare(SYSTEMTIME_TIMEDATE systemtime1, SYSTEMTIME_TIMEDATE systemtime2, int32_t *result)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_Compare(systemtime1, systemtime2, result));
}

SYSTEM_STATUS SYSTEMTIME_LocalToUtc(SYSTEMTIME_TIMEDATE *time_to_convert)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_LocalToUtc(time_to_convert));
}

SYSTEM_STATUS SYSTEMTIME_UtcToLocal(SYSTEMTIME_TIMEDATE *time_to_convert)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_UtcToLocal(time_to_convert));
}

SYSTEM_STATUS SYSTEMTIME_DebugString(SYSTEMTIME_TIMEDATE systemtime, char *buffer, int32_t *size)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_DebugString(systemtime, buffer, size));
}

SYSTEM_STATUS SYSTEMTIME_GetDifference(SYSTEMTIME_TIMEDATE systemtime1, SYSTEMTIME_TIMEDATE systemtime2, int32_t *difference)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_GetDifference(systemtime1, systemtime2, difference));
}

SYSTEM_STATUS SYSTEMTIME_GetLocalTimeOffset(int32_t *offset_secs)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_GetLocalTimeOffset(offset_secs));
}

SYSTEM_STATUS SYSTEMTIME_SetFutureOffset(const SYSTEMTIME_CLOCK_CALENDAR *time_of_change, int32_t offset_secs)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_SetFutureOffset(time_of_change, offset_secs));
}

SYSTEM_STATUS SYSTEMTIME_SetTime(const SYSTEMTIME_CLOCK_CALENDAR *utc_time, int32_t local_offset)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_SetTime(utc_time, local_offset));
}

SYSTEM_STATUS SYSTEMTIME_GetLocalTime(SYSTEMTIME_TIMEDATE *systemtime)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_GetLocalTime(systemtime));
}

SYSTEM_STATUS SYSTEMTIME_Init(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_Init());
}

SYSTEM_STATUS SYSTEMTIME_Term(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_Term());
}

SYSTEM_STATUS SYSTEMTIME_GetClockCalenderStr(int32_t size, char* timeBuffer)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_GetClockCalenderStr(size, timeBuffer));
}

SYSTEM_STATUS SYSTEMTIME_GetClockTimeStr(int32_t size, char* timeBuffer)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMTIME_GetClockTimeStr(size, timeBuffer));
}

SYSTEM_STATUS SYSTEMUTIL_GetVersionString(char *pStaticVersionString)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_GetVersionString(pStaticVersionString));
}

/* Mock Function Implementation */
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(SYSTEMUTIL_CTX_Context * context, SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc, SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc, SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc, SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_CTX_ContextCreate(
        context, allocMemFunc, freeMemFunc, printMsgFunc, printErrFunc));
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context context)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_CTX_ContextDestroy(context));
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextSetPrintMsgFunc(SYSTEMUTIL_CTX_Context context, SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_CTX_ContextSetPrintMsgFunc(context, printMsgFunc));
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextSetPrintErrFunc(SYSTEMUTIL_CTX_Context context, SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_CTX_ContextSetPrintErrFunc(context, printErrFunc));
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_Init(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Init());
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Term(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Term());
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Create(SYSTEMUTIL_DLIST_List_t *list, SYSTEMUTIL_CTX_Context ctx, SYSTEMUTIL_DLIST_Count_t max_count)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Create(list, ctx, max_count));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Destroy(SYSTEMUTIL_DLIST_List_t list)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Destroy(list));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_DestroyNodes(SYSTEMUTIL_DLIST_List_t list)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_DestroyNodes(list));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertAfter(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t new_node, SYSTEMUTIL_DLIST_ListNode_t current_node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_InsertAfter(list, new_node, current_node));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertBefore(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t new_node, SYSTEMUTIL_DLIST_ListNode_t current_node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_InsertBefore(list, new_node, current_node));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Remove(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t del_node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Remove(list, del_node));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Process(SYSTEMUTIL_DLIST_List_t list, void *context, SYSTEMUTIL_DLIST_ProcessFunc_t function)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Process(list, context, function));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Transfer(SYSTEMUTIL_DLIST_List_t dest, SYSTEMUTIL_DLIST_List_t source, SYSTEMUTIL_DLIST_ListNode_t first)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Transfer(dest, source, first));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeCreate(SYSTEMUTIL_DLIST_ListNode_t *node, SYSTEMUTIL_CTX_Context ctx, void *data)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_NodeCreate(node, ctx, data));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeDestroy(SYSTEMUTIL_DLIST_ListNode_t node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_NodeDestroy(node));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Contains(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node, bool *result)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Contains(list, node, result));
}
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Find(SYSTEMUTIL_DLIST_List_t list, const void *key, SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t match)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Find(list, key, match));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_IsEmpty(SYSTEMUTIL_DLIST_List_t list, bool *result)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_IsEmpty(list, result));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_IsFull(SYSTEMUTIL_DLIST_List_t list, bool *result)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_IsFull(list, result));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Append(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Append(list, node));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Prepend(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Prepend(list, node));
}
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_First(SYSTEMUTIL_DLIST_List_t list)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_First(list));
}
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Last(SYSTEMUTIL_DLIST_List_t list)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Last(list));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Count(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_Count_t *result)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Count(list, result));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveFirst(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t *node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_RemoveFirst(list, node));
}
void *SYSTEMUTIL_DLIST_NodeGet(SYSTEMUTIL_DLIST_ListNode_t node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_NodeGet(node));
}
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Next(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Next(list, node));
}
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Prev(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_Prev(list, node));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertSorted(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t node, SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_InsertSorted(list, node, compare));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodePut(SYSTEMUTIL_DLIST_ListNode_t lnode, void *data)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_NodePut(lnode, data));
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveLast(SYSTEMUTIL_DLIST_List_t list, SYSTEMUTIL_DLIST_ListNode_t *lnode)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_DLIST_RemoveLast(list, lnode));
}

SYSTEM_STATUS SYSTEMUTIL_JSON_Init(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Init());
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Term(void)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Term());
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Parse(const char *value, SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Parse(value, ctx));
}
char * SYSTEMUTIL_JSON_Print(const SYSTEMUTIL_JSON_Item item, SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Print(item, ctx));
}
char * SYSTEMUTIL_JSON_PrintUnformatted(const SYSTEMUTIL_JSON_Item item, SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_PrintUnformatted(item, ctx));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateNull(SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_CreateNull(ctx));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateBool(bool b, SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_CreateBool(b, ctx));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateUInt32(uint32_t num, SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_CreateUInt32(num, ctx));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateUInt64(xuint64_t num, SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_CreateUInt64(num, ctx));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateString(const char *string, SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_CreateString(string, ctx));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateArray(SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_CreateArray(ctx));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Item_CreateObject(SYSTEMUTIL_CTX_Context ctx)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_CreateObject(ctx));
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Item_Delete(SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_Delete(item));
}
SYSTEMUTIL_JSON_Item_Type SYSTEMUTIL_JSON_Item_GetType(const SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_GetType(item));
}
const char * SYSTEMUTIL_JSON_Item_GetString(const SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_GetString(item));
}
const char * SYSTEMUTIL_JSON_Item_GetKey(const SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_GetKey(item));
}
bool SYSTEMUTIL_JSON_Item_GetBool(const SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_GetBool(item));
}
uint32_t SYSTEMUTIL_JSON_Item_GetUInt32(const SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_GetUInt32(item));
}
xuint64_t SYSTEMUTIL_JSON_Item_GetUInt64(const SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_GetUInt64(item));
}
int32_t SYSTEMUTIL_JSON_Item_GetInt32(const SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Item_GetInt32(item));
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Object_AddItem(SYSTEMUTIL_JSON_Item object, const char *name, SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Object_AddItem(object, name, item));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Object_GetItem(const SYSTEMUTIL_JSON_Item object, const char *name)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Object_GetItem(object, name));
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Object_ReplaceItem(SYSTEMUTIL_JSON_Item object, const char *name, SYSTEMUTIL_JSON_Item newItem)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Object_ReplaceItem(object, name, newItem));
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Object_RemoveItem(SYSTEMUTIL_JSON_Item object, const char *name)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Object_RemoveItem(object, name));
}
uint32_t SYSTEMUTIL_JSON_Array_GetSize(const SYSTEMUTIL_JSON_Item array)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Array_GetSize(array));
}
SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Array_GetItem(const SYSTEMUTIL_JSON_Item array, uint32_t index)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Array_GetItem(array, index));
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Array_AddItem(SYSTEMUTIL_JSON_Item array, SYSTEMUTIL_JSON_Item item)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Array_AddItem(array, item));
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Array_ReplaceItem(SYSTEMUTIL_JSON_Item array, uint32_t index, SYSTEMUTIL_JSON_Item newitem)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Array_ReplaceItem(array, index, newitem));
}
SYSTEM_STATUS SYSTEMUTIL_JSON_Array_RemoveItem(SYSTEMUTIL_JSON_Item array, uint32_t index)
{
    return (GetInstance<cmcf_evolutionMock>().SYSTEMUTIL_JSON_Array_RemoveItem(array, index));
}

/* Mock Function Implementation for DBENGINE Interface */
SYSTEM_STATUS DBENGINE_API_Open(const char* db_name, DBENGINE_API_DbContext** pDbContext)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_Open(db_name, pDbContext));
}

SYSTEM_STATUS DBENGINE_API_Prepare(DBENGINE_API_DbContext *pDbContext, char *in_sql, int32_t in_len, DBENGINE_API_Stmt **pStmt, const char **pzTail)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_Prepare(pDbContext, in_sql, in_len, pStmt, pzTail));
}

SYSTEM_STATUS DBENGINE_API_BindInt(DBENGINE_API_Stmt *pPrepStmt, int32_t element, int32_t value)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_BindInt(pPrepStmt, element, value));
}

SYSTEM_STATUS DBENGINE_API_CountColumns(DBENGINE_API_Stmt* stmt, uint32_t *nCol)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_CountColumns(stmt, nCol));
}

SYSTEM_STATUS DBENGINE_API_ColumnType(DBENGINE_API_Stmt* stmt, int iCol, DBENGINE_API_ColType *colType)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_ColumnType(stmt, iCol, colType));
}

SYSTEM_STATUS DBENGINE_API_ColumnInt(DBENGINE_API_Stmt* stmt, int iCol, int32_t *ivalue)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_ColumnInt(stmt, iCol, ivalue));
}

SYSTEM_STATUS DBENGINE_API_Step(DBENGINE_API_Stmt* stmt)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_Step(stmt));
}

SYSTEM_STATUS DBENGINE_API_Exec(DBENGINE_API_DbContext* pDbContext, const char* query_string, DBENGINE_API_Callback callback, void *pArg, char **pErrMsg)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_Exec(pDbContext, query_string, callback, pArg, pErrMsg));
}

SYSTEM_STATUS DBENGINE_API_Reset(DBENGINE_API_Stmt *pPrepStmt)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_Reset(pPrepStmt));
}

SYSTEM_STATUS DBENGINE_API_Finalize(DBENGINE_API_Stmt *pPrepStmt)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_Finalize(pPrepStmt));
}

SYSTEM_STATUS DBENGINE_API_Close(DBENGINE_API_DbContext *pDbContext)
{
    return (GetInstance<cmcf_evolutionMock>().DBENGINE_API_Close(pDbContext));
}

/* Mock Function Implementation for XZ Compression Operations */
SYSTEM_STATUS XZ_API_UncompressFile(uint8_t *input_file, int8_t *output_file)
{
    return (GetInstance<cmcf_evolutionMock>().XZ_API_UncompressFile(input_file, output_file));
}

}

/* Mock Global Constants for SYSTEMLANG_ISO639 */
#define SYSTEMLANG_TO_NUMBER(char1, char2, char3) \
    ((uint16_t)(((uint8_t)(char1) - (uint8_t)'a') | \
                (((uint8_t)(char2) - (uint8_t)'a') << 5) | \
                (((uint8_t)(char3) - (uint8_t)'a') << 10)))

#define SYSTEMLANG_ANY   0xFFFF
#define SYSTEMLANG_NONE  0x0000

const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_any = SYSTEMLANG_ANY;
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_none = SYSTEMLANG_NONE;
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_english = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_french = SYSTEMLANG_TO_NUMBER('f', 'r', 'e');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_german = SYSTEMLANG_TO_NUMBER('g', 'e', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_hebrew = SYSTEMLANG_TO_NUMBER('h', 'e', 'b');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_korean = SYSTEMLANG_TO_NUMBER('k', 'o', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_portuguese = SYSTEMLANG_TO_NUMBER('p', 'o', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_russian = SYSTEMLANG_TO_NUMBER('r', 'u', 's');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_spanish = SYSTEMLANG_TO_NUMBER('s', 'p', 'a');

extern "C" {

unzFile unzOpen(const char *path)
{
    return (GetInstance<cmcf_evolutionMock>().unzOpen(path));
}

int unzClose(unzFile file)
{
    return (GetInstance<cmcf_evolutionMock>().unzClose(file));
}

int unzGoToFirstFile(unzFile file)
{
    return (GetInstance<cmcf_evolutionMock>().unzGoToFirstFile(file));
}

int unzLocateFile(unzFile file, const char *file_name, int case_sensitivity)
{
    return (GetInstance<cmcf_evolutionMock>().unzLocateFile(file, file_name, case_sensitivity));
}

int unzGetCurrentFileInfo(unzFile file, unz_file_info *file_info,
                          char *file_name, unsigned long file_name_buffer_size,
                          void *extra_field, unsigned long extra_field_buffer_size,
                          char *comment, unsigned long comment_buffer_size)
{
    return (GetInstance<cmcf_evolutionMock>().unzGetCurrentFileInfo(file, file_info,
                                                                    file_name, file_name_buffer_size,
                                                                    extra_field, extra_field_buffer_size,
                                                                    comment, comment_buffer_size));
}

int unzOpenCurrentFile(unzFile file)
{
    return (GetInstance<cmcf_evolutionMock>().unzOpenCurrentFile(file));
}

int unzReadCurrentFile(unzFile file, void *buffer, unsigned length)
{
    return (GetInstance<cmcf_evolutionMock>().unzReadCurrentFile(file, buffer, length));
}

int unzCloseCurrentFile(unzFile file)
{
    return (GetInstance<cmcf_evolutionMock>().unzCloseCurrentFile(file));
}

int unzip_directory(char *path_name, char *file_name)
{
    return (GetInstance<cmcf_evolutionMock>().unzip_directory(path_name, file_name));
}

int unzip_directory_to(char *path_name, char *file_name, char *dest_path)
{
    return (GetInstance<cmcf_evolutionMock>().unzip_directory_to(path_name, file_name, dest_path));
}

}