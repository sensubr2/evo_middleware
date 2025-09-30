/*
 * Copyright (c) Cisco System, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        vws_json.c
 * Description : VWS JSON utility functions
 */

#include <stdbool.h>
#include "system_common.h"
#include "vws_json.h"
#include "vws_mem.h"
#include <string.h>
#include <time.h>
#include <type.h>

/***************/
/* Local types */
/***************/

/*******************/
/* Local variables */
/*******************/

/*********************/
/* Local definitions */
/*********************/

#define VWS_JSON_BUFFER_TRUNK_SIZE 16384u
#define VWS_JSON_BUFFER_HEADROOM   1024u

#define VWS_JSON_PRINT(json, ...) json->offset += snprintf(json->buffer + json->offset, json->bufSize - json->offset, __VA_ARGS__)

/*******************/
/* Local functions */
/*******************/

inline SYSTEM_STATUS VWS_JSON_Prepare_Buffer(VWS_JSON_Context_t *json);

/** @brief print TAB based on depth
 */
static void VWS_JSON_Indent(VWS_JSON_Context_t *json)
{
    uint32_t i;
    for (i=0;i<json->depth;i++) json->buffer[json->offset++] = '\t';
}

/** @brief prepare at least VWS_JSON_BUFFER_HEADROOM
 */
inline SYSTEM_STATUS VWS_JSON_Prepare_Buffer(VWS_JSON_Context_t *json)
{
    if (json->offset + VWS_JSON_BUFFER_HEADROOM > json->bufSize)
    {
        VWS_JSON_Flush_Buffer(json, false);
    }
    return VWS_STATUS_OK;
}

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS VWS_JSON_Context_Init(VWS_JSON_Context_t *json)
{
    memset(json, 0, sizeof(VWS_JSON_Context_t));
    json->buffer = (char*) VWS_alloc(VWS_JSON_BUFFER_TRUNK_SIZE);
    if (!json->buffer)
    {
        return VWS_STATUS_FAILED;
    }
    json->buffer[0] = '\0';
    json->bufSize = VWS_JSON_BUFFER_TRUNK_SIZE;
    json->firstItem = true;
    json->http_status = VWS_HTTP_Status_OK;

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_Context_Term(VWS_JSON_Context_t *json)
{
    if (json->buffer)
    {
        VWS_JSON_Flush_Buffer(json, true);
        VWS_free(json->buffer);
        json->buffer = NULL;
    }
    json->bufSize = 0;
    json->offset = 0;
    json->depth = 0;

    return VWS_STATUS_OK;
}

/** @brief Flush JSON buffer, send response to VWSC if possible
 *
 *  @param json - JSON context
 *  @param complete - if JSON response is completed
 */
SYSTEM_STATUS VWS_JSON_Flush_Buffer(VWS_JSON_Context_t *json, bool complete)
{
    if (json->respCb && json->buffer && json->offset)
    {
        json->respCb(json->userData, json->http_status,
                     complete ? json->size + json->offset : 0,
                     "application/json",
                     complete,
                     NULL,
                     json->buffer,
                     json->offset,
                     false);
    }

    json->size += json->offset;
    json->offset = 0; /** reset buffer */

    return VWS_STATUS_OK;
}

/** @brief Set HTTP status for JSON response
 *
 *  @param[in] json - JSON Context
 *  @param[in] http_status  HTTP status code
 */
void VWS_JSON_Set_Http_Status(VWS_JSON_Context_t *json, uint32_t http_status)
{
    json->http_status = http_status;
}

SYSTEM_STATUS VWS_JSON_Free_Buffer(void *buffer)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_StartObject(VWS_JSON_Context_t *json)
{
    if (VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK)
    {
        return VWS_STATUS_FAILED;
    }

    json->buffer[json->offset++] = '{';
    json->buffer[json->offset++] = '\n';
    json->depth++;
    json->firstItem = true;

    return VWS_STATUS_OK;
}


SYSTEM_STATUS VWS_JSON_EndObject(VWS_JSON_Context_t *json)
{
    if (json->depth > 0) json->depth--;
    json->buffer[json->offset++] = '\n';
    VWS_JSON_Indent(json);
    json->buffer[json->offset++] = '}';
    json->buffer[json->offset] = '\0';
    json->firstItem = false;

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_StartArray(VWS_JSON_Context_t *json)
{
    if (VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK)
    {
        return VWS_STATUS_FAILED;
    }

    json->buffer[json->offset++] = '[';
    // json->buffer[json->offset++] = '\n';
    json->depth++;
    json->firstItem = true;
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_EndArray(VWS_JSON_Context_t *json)
{
    if (json->depth > 0) json->depth--;
    json->buffer[json->offset++] = ']';
    json->buffer[json->offset] = '\0';
    json->firstItem = false;
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddItem(VWS_JSON_Context_t *json, const char *name)
{
    if (VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK)
    {
        return VWS_STATUS_FAILED;
    }

    if (!json->firstItem)
    {
        json->buffer[json->offset++] = ',';
        json->buffer[json->offset++] = '\n';
    }

    json->firstItem = false;

    VWS_JSON_Indent(json);
    if (name)
    {
        VWS_JSON_PRINT(json, "\"%s\":\t", name);
    }

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddString(VWS_JSON_Context_t *json, const char *strVal)
{
    const char *p;

    json->buffer[json->offset++] = '"';

    for (p=strVal;*p;p++)
    {
        VWS_JSON_Prepare_Buffer(json); /* flush buffer if necessary, to make room for remaining string */
        if (*p == '"' || *p == '\\')
        {
            json->buffer[json->offset++] = '\\';
        }
        json->buffer[json->offset++] = *p;
    }

    json->buffer[json->offset++] = '"';

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddBool(VWS_JSON_Context_t *json, bool boolVal)
{
    VWS_JSON_PRINT(json, boolVal ? "true" : "false");
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddUint32(VWS_JSON_Context_t *json, uint32_t uint32Val)
{
    VWS_JSON_PRINT(json, "%u", uint32Val);
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_Add64Bits(VWS_JSON_Context_t *json, xint64_t xint64Val)
{
    VWS_JSON_PRINT(json, "%llu", xint64Val);
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddDouble(VWS_JSON_Context_t *json, double doubleVal)
{
    VWS_JSON_PRINT(json, "%.0f", doubleVal);
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddDouble_With_Format(VWS_JSON_Context_t *json, double doubleVal, const char *format)
{
    VWS_JSON_PRINT(json, format ? format : "%.0f", doubleVal);
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_CMDC_Header_To_JSON(VWS_JSON_Context_t *json, uint32_t totalCount)
{
    VWS_JSON_AddItem(json, "header");
    VWS_JSON_StartObject(json);
        VWS_JSON_AddItem(json, "total");
        VWS_JSON_AddUint32(json, totalCount);
    VWS_JSON_EndObject(json);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Uint32_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, uint32_t val)
{
    VWS_JSON_AddItem(json, prop_name);
    VWS_JSON_AddUint32(json, val);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_64Bits_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, xint64_t val)
{
    VWS_JSON_AddItem(json, prop_name);
    VWS_JSON_Add64Bits(json, val);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Bool_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, bool val)
{
    VWS_JSON_AddItem(json, prop_name);
    VWS_JSON_AddBool(json, val);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Double_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, double val)
{
    VWS_JSON_AddItem(json, prop_name);
    VWS_JSON_AddDouble(json, val);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Double_Property_With_Format_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, double val, const char *format)
{
    VWS_JSON_AddItem(json, prop_name);
    VWS_JSON_AddDouble_With_Format(json, val, format);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_String_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str)
{
    VWS_JSON_AddItem(json, prop_name);
    VWS_JSON_AddString(json, str);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_PPS_TIMEDATE_To_JSON(VWS_JSON_Context_t *json,
                                              const char *prop_name,
                                              uint32_t timeDate)
{
    time_t t_utc;
    struct tm tm_utc;
    char str[40]; /* YYYY-MM-DDThh:mm:ssZ */

    t_utc = timeDate;
    gmtime_r(&t_utc, &tm_utc);
    strftime(str, sizeof(str), "%FT%TZ", &tm_utc);

    return VWS_Format_String_Property_To_JSON(json, prop_name, str);
}

SYSTEM_STATUS VWS_Format_PPS_Duration_To_JSON(VWS_JSON_Context_t *json,
                                              const char *prop_name,
                                              uint32_t duration)
{
    char str[20]; /* hh:mm:ss */

    duration /= 1000; /* convert to second */

    snprintf(str, sizeof(str), "%02u:%02u:%02u", duration/3600, (duration%3600)/60, duration%60);

    return VWS_Format_String_Property_To_JSON(json, prop_name, str);
}

SYSTEM_STATUS VWS_Format_Enum_String_Property_To_JSON(VWS_JSON_Context_t *json,
                                                      const char *prop_name,
                                                      uint32_t int_value,
                                                      VWS_Enum_String_Map *map)
{
    for (;map->str_value;map++)
    {
        if (map->int_value == int_value)
        {
            VWS_Format_String_Property_To_JSON(json, prop_name, map->str_value);
            return VWS_STATUS_OK;
        }
    }
    return VWS_STATUS_FAILED;
}

SYSTEM_STATUS VWS_JSON_Clear_Buffer(VWS_JSON_Context_t *json)
{
    if (json->buffer && json->offset)
    {
        memset(json->buffer, '\0', json->offset);
        json->offset = 0;
        json->firstItem = true;
    }
    return VWS_STATUS_OK;

}

SYSTEM_STATUS VWS_Format_Common_Header_To_JSON(VWS_JSON_Context_t *json, uint32_t totalCount)
{
    VWS_JSON_AddItem(json, "header");
    VWS_JSON_StartObject(json);

    VWS_JSON_AddItem(json, "total");
    VWS_JSON_AddUint32(json, totalCount);

    VWS_JSON_EndObject(json);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_CMDC_Error_To_JSON(VWS_JSON_Context_t *json,
                                            const char *error_code,
                                            const char *error_msg)
{
    VWS_JSON_AddItem(json, "error");

    VWS_JSON_StartObject(json);

    if(error_code && error_msg)
    {
        /* TO DO : Errors field code has been hardcoded for now, */
        VWS_Format_String_Property_To_JSON(json,JSON_ERROR_FIELD_CODE, error_code);

        VWS_Format_String_Property_To_JSON(json, JSON_ERROR_FIELD_SOURCE, "CMDC" );

        VWS_Format_JSON_Property_To_JSON(json, JSON_ERROR_FIELD_DESCRIPTION, error_msg);
    }

    VWS_JSON_EndObject(json);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Common_Errors_To_JSON(VWS_JSON_Context_t *json,
                                                const char *error_code,
                                                const char *error_msg)
{
    VWS_JSON_AddItem(json, "error");

    VWS_JSON_StartObject(json);

    if(error_code && error_msg)
    {
        VWS_Format_String_Property_To_JSON(json,JSON_ERROR_FIELD_CODE, error_code);

        VWS_Format_String_Property_To_JSON(json, JSON_ERROR_FIELD_MESSAGE, error_msg);
    }

    VWS_JSON_EndObject(json);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddJson(VWS_JSON_Context_t *json, const char *strVal)
{
   const char *p;

    for (p=strVal;*p;p++)
    {
        VWS_JSON_Prepare_Buffer(json); /* flush buffer if necessary, to make room for remaining string */
        json->buffer[json->offset++] = *p;
    }

    return VWS_STATUS_OK;

}

SYSTEM_STATUS VWS_Format_JSON_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str)
{
    VWS_JSON_AddItem(json, prop_name);
    VWS_JSON_AddJson(json, str);

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Handle_Conversions (VWS_JSON_Context_t *json, const char *prop_name, const char *str, CONVERSION_TYPE conversion_type)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_FAILED;

    switch(conversion_type)
    {
        case CONVERSION_TYPE_STRING_TO_JSON:
            ret_status = VWS_Format_String_Property_To_JSON(json, prop_name, str);
            break;

        case CONVERSION_TYPE_DVB_STRING_TO_JSON :
            ret_status = VWS_Format_DvbString_Property_To_JSON(json, prop_name, str);
            break;

        default:
            break;
    }
    return ret_status;
}

SYSTEM_STATUS VWS_Format_DvbString_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;
    UBYTE *utf8_str = NULL;
    ULONG utf8_str_len = 0;

    if(!json || !prop_name || !str)
    {
        ret_status  = VWS_STATUS_INVALID_PARAMETER;
    }
	    else
    {
        /*This is a mocked function for CUnit test. Removed UTF-8 conversion to avoid ENGAPICmcUtilGetUtf8StringFromDvbString dependency*/
        ret_status = VWS_Format_String_Property_To_JSON(json, prop_name, (const char*)str );
    }
	
    if (utf8_str)
    {
        APIFree(utf8_str);
        utf8_str = NULL;
    }
    return ret_status;
}

/** Memory pool for use by SYSTEMUTIL */
static MEMMAN_API_MemoryPoolHandle *f_vwss_sys_pool_handle = NULL;

void *VWS_alloc(size_t size)
{
    if(f_vwss_sys_pool_handle == NULL)
    {
        SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;
        sys_status = MEMMAN_API_MemoryPoolCreateP(&f_vwss_sys_pool_handle,
                                                "VWSS_POOL",
                                                65536,
                                                NULL,
                                                512*1024,
                                                MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                0U);
        if ((sys_status != MEMMAN_API_STATUS_OK) && (sys_status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            printf("Mazahir -> %s - %d[Error!!!! MEMMAN_API_MemoryPoolCreateP fail]\n", __func__, __LINE__);
            return NULL;
        }
    }
    return MEMMAN_API_AllocStaticP(f_vwss_sys_pool_handle, (uint32_t) size);
}

SYSTEM_STATUS VWS_free(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_vwss_sys_pool_handle, ptr);
}

/* Stub function which only copies string from src to dest */
SYSTEM_STATUS ENGAPICmcUtilGetUtf8StringFromDvbString(char *in_buf, char *out_buf, uint32_t *out_buf_len)
{
    strncpy(out_buf, in_buf, strlen(in_buf));
    *out_buf_len = strlen(in_buf);

    return OK;
}


SYSTEM_STATUS VWS_JSON_AddDelimiter(VWS_JSON_Context_t*json)
{
    if (VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK)
    {
        return VWS_STATUS_FAILED;
    }

    if (!json->firstItem)
    {
        json->buffer[json->offset++] = ',';
        json->buffer[json->offset++] = '\n';
    }
    VWS_JSON_Indent(json);
    return VWS_STATUS_OK;
}

