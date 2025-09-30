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
#include "vws_ref_error.h"
#include <string.h>
#include <time.h>
#include <type.h>
#ifdef  ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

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
#define MAX_HTTP_RESPONSE_ADD_HEADER_LEN    (256)

#define VWS_JSON_PRINT(json, ...) json->offset += snprintf(json->buffer + json->offset, json->bufSize - json->offset, __VA_ARGS__)

static UBYTE utf8_special_char[256] =
{
    /*      0 1 2 3  4 5 6 7  8 9 A B  C D E F */
    /* 0 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* 1 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* 2 */ 0,1,0,0, 0,0,0,1, 1,1,1,0, 0,1,1,0,
    /* 3 */ 1,1,1,1, 1,1,1,1, 1,1,0,0, 0,0,0,0,

    /* 4 */ 0,1,1,1, 1,1,1,1, 1,1,1,1, 1,1,1,1,
    /* 5 */ 1,1,1,1, 1,1,1,1, 1,1,1,0, 0,0,0,1,
    /* 6 */ 0,1,1,1, 1,1,1,1, 1,1,1,1, 1,1,1,1,
    /* 7 */ 1,1,1,1, 1,1,1,1, 1,1,1,0, 0,0,1,0,

    /* 8 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* 9 */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* A */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* B */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,

    /* C */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* D */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* E */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    /* F */ 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0
};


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
    json->additional_header = (char*)VWS_alloc(MAX_HTTP_RESPONSE_ADD_HEADER_LEN);
    if ((!json->buffer) || (!json->additional_header))
    {
        VWS_JSON_Context_Term(json);
        return VWS_STATUS_MEM_ALLOC_FAILED;
    }

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    if(ERR_IS_NOTOK(memset_s((void *)json->buffer,
            VWS_JSON_BUFFER_TRUNK_SIZE, 0, VWS_JSON_BUFFER_TRUNK_SIZE))
        || ERR_IS_NOTOK(memset_s((void *)json->additional_header,
            MAX_HTTP_RESPONSE_ADD_HEADER_LEN, 0, MAX_HTTP_RESPONSE_ADD_HEADER_LEN)))
    {
        VWS_JSON_Context_Term(json);
        return VWS_STATUS_SAFEC_ERROR;
    }
#else
    memset((void *)json->buffer, 0, VWS_JSON_BUFFER_TRUNK_SIZE);
    memset((void *)json->additional_header, 0, MAX_HTTP_RESPONSE_ADD_HEADER_LEN);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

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

    if(json->additional_header)
    {
        VWS_free(json->additional_header);
        json->additional_header = NULL;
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
                     json->additional_header,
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
    if ((VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK) || (json->bufSize <= 0))
    {
        return VWS_STATUS_FAILED;
    }

    json->buffer[json->offset++] = '{';
    json->depth++;
    json->firstItem = true;

    return VWS_STATUS_OK;
}


SYSTEM_STATUS VWS_JSON_EndObject(VWS_JSON_Context_t *json)
{
    if (json->depth > 0) json->depth--;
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
    }

    json->firstItem = false;

    if (name)
    {
        VWS_JSON_PRINT(json, "\"%s\":", name);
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

        /* Convert control character to equivalent escape character string */
        switch (*p)
        {
            case '"':   /* double quote */
            case '\\':  /* backslash */
                json->buffer[json->offset++] = '\\';
                json->buffer[json->offset++] = *p;
                break;
            case '\n':
                json->buffer[json->offset++] = '\\';
                json->buffer[json->offset++] = 'n';
                break;
            case '\r':
                json->buffer[json->offset++] = '\\';
                json->buffer[json->offset++] = 'r';
                break;
            default:
                json->buffer[json->offset++] = *p;
                break;
        }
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

SYSTEM_STATUS VWS_JSON_AddInt32(VWS_JSON_Context_t *json, int  int32Val)
{
    VWS_JSON_PRINT(json, "%d", int32Val);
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

SYSTEM_STATUS VWS_JSON_AddDelimiter(VWS_JSON_Context_t*json)
{
    if (VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK)
    {
        return VWS_STATUS_FAILED;
    }

    if (!json->firstItem)
    {
        json->buffer[json->offset++] = ',';
    }

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddDelimiterWithOutChecking(VWS_JSON_Context_t*json)
{
    if (VWS_JSON_Prepare_Buffer(json) != VWS_STATUS_OK)
    {
        return VWS_STATUS_FAILED;
    }

    json->buffer[json->offset++] = ',';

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

SYSTEM_STATUS VWS_Format_Int32_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, int val)
{
    VWS_JSON_AddItem(json, prop_name);
    VWS_JSON_AddInt32(json, val);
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

SYSTEM_STATUS VWS_JSON_URI_Encode(char * str_Src,uint32_t src_max_len, char * str_encoded)
{
    char dec2hex[16 + 1] = "0123456789ABCDEF";
    unsigned char * pSrc = NULL;
    unsigned char * str_end = NULL;
    uint32_t src_len = 0;
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;


    if(str_Src == NULL || str_encoded == NULL)
    {
        return VWS_STATUS_INVALID_PARAMETER;
    }

#ifdef  ENABLE_SAFEC_LIB_SUPPORT
    src_len = strnlen_s(str_Src,src_max_len);
#else
    src_max_len = src_max_len;
    src_len = strlen(str_Src);
#endif
    if(src_len <= 0)
    {
        return VWS_STATUS_INVALID_PARAMETER;
    }
    pSrc = str_Src;
    str_end = pSrc + src_len;

    for (; pSrc < str_end; ++pSrc)
    {
        if (utf8_special_char[*pSrc])
        {
            *str_encoded++ = *pSrc;
        }
        else
        {
            /* escape this char*/
            *str_encoded++ = '%';
            *str_encoded++ = dec2hex[*pSrc >> 4];
            *str_encoded++ = dec2hex[*pSrc & 0x0F];
        }
    }
    return ret_status;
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

SYSTEM_STATUS VWS_Format_DvbString_Property_To_JSON_Ex(VWS_JSON_Context_t *json, const char *prop_name, const char *str)
{
    UBYTE *dest_string = NULL;
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    if (json != NULL && prop_name != NULL)
    {
        if( str != NULL){
           if (OK == ENGAPICmcUtilRemoveControlChar(str, &dest_string))
           {
              status = VWS_Format_DvbString_Property_To_JSON(json, prop_name, dest_string);
           }
           else
           {
              status = VWS_STATUS_FAILED;
           }
           if (dest_string)
           {
               APIFree(dest_string);
               dest_string = NULL;
           }
        }
        else
        {
           /* In case of the string Passed is NULL, JSON will have Empty string */
           status = VWS_Format_String_Property_To_JSON(json, prop_name, (const char*)"");
        }
    }
    return status;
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
    /* step 1. convert dvb to utf - 8*/
    else if(OK != ENGAPICmcUtilGetUtf8StringFromDvbString((UBYTE *)str,
                                                    &utf8_str,
                                                    &utf8_str_len))
    {
        ret_status = VWS_STATUS_FAILED;
    }
    else
    {
        /* step 2. Pack the utf 8 to JSON */
        ret_status = VWS_Format_String_Property_To_JSON(json, prop_name, (const char*)utf8_str );
    }

    if (utf8_str)
    {
        APIFree(utf8_str);
        utf8_str = NULL;
    }
    return ret_status;
}

SYSTEM_STATUS VWS_Format_Link_To_JSON(VWS_JSON_Context_t *json, const char *name, const char *href, const char *method, bool templated)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_OK;

    if(!json || !name || !href)
    {
        ret_status  = VWS_STATUS_INVALID_PARAMETER;
    }
    else
    {
        VWS_JSON_AddItem(json, name);
        VWS_JSON_StartObject(json);
        VWS_Format_String_Property_To_JSON(json, (const char *)JSON_FIELD_LINK_HREF, (const char *)href);
        VWS_Format_Bool_Property_To_JSON(json, (const char *)JSON_FIELD_LINK_TEMPLATED, templated);
        if (NULL != method)
        {
            VWS_Format_String_Property_To_JSON(json, (const char *)JSON_FIELD_LINK_METHOD, (const char *)method);
        }
        VWS_JSON_EndObject(json);
    }
    return ret_status;
}

SYSTEM_STATUS VWS_Format_REF_Error_To_JSON(VWS_JSON_Context_t *json,
                                           VWS_REF_ERROR_INFO *err_info)

{
    SYSTEM_STATUS  status  = VWS_STATUS_OK;
    int count = 0;

    if ((!json) || (!json->buffer) || (!err_info) || (!(err_info->err_id)) || (!(err_info->err_msg_len)))
    {
        return VWS_STATUS_ERROR;
    }

    VWS_JSON_Clear_Buffer(json);
    VWS_JSON_StartObject(json);
    VWS_Format_String_Property_To_JSON(json, JSON_FIELD_ERROR_ID, (const char *)(err_info->err_id));
    VWS_JSON_AddItem(json, JSON_FIELD_ERRORS);
    VWS_JSON_StartArray(json);
    for(count=0; count<err_info->err_msg_len; count++)
    {
        if (count)
        {
            VWS_JSON_AddDelimiter(json);
        }
        else
        {
            json->firstItem = false;
        }
        VWS_JSON_AddString(json, err_info->err_msg[count]);
    }
    VWS_JSON_EndArray(json);
    if (err_info->displayMessage)
    {
        VWS_Format_String_Property_To_JSON(json, JSON_FIELD_ERROR_DISPLAY_MESSAGE,
                                                                        (const char *)err_info->displayMessage);
    }

    if (err_info->data)
    {
        VWS_JSON_AddItem(json, JSON_FIELD_ERROR_DATA);
        VWS_JSON_StartObject(json);
        VWS_Format_Uint32_Property_To_JSON(json,
                 (const char *)err_info->data,
                (uint32_t) err_info->data_value);
        VWS_JSON_EndObject(json);
    }
    VWS_JSON_EndObject(json);

    return status;
}

SYSTEM_STATUS VWS_JSON_ClearJsonBufferFromOffset
                            (VWS_JSON_Context_t *json, uint32_t old_offset,
                            bool old_firstItem, uint32_t old_depth)
{
    SYSTEM_STATUS status  = VWS_STATUS_OK;
    uint32_t new_offset = 0;

    /*When (old_offset > json->offset), Json buffer has been flushed,
           cannot go back to old state.
           This logic is not foolproof. After buffer was flushed if enough data
           was written such that [[[[[[old_offset < json->offset]]]]], we still
           end up with a malformed buffer.
       */
    if (!json || (old_offset > json->offset))
    {
        return VWS_STATUS_INVALID_PARAMETER;
    }

    new_offset = json->offset;

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    /* Clear the data in json buffer from old to new offset */
    if(ERR_IS_NOTOK(memset_s(json->buffer + old_offset,
        new_offset - old_offset , 0, new_offset - old_offset)))
    {
        status = VWS_STATUS_ERROR;
    }
    else
#else
    (void *)memset(json->buffer + old_offset, 0, new_offset - old_offset);
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
    {
    /* Resetting offset in JSON context with old offset */
        json->offset = old_offset;
        json->firstItem = old_firstItem;
        json->depth = old_depth;
    }

    return status;
}

SYSTEM_STATUS VWS_JSON_SendHttpResponse(void *resp_cb, void *user_data,
                                uint16_t                        http_status_code,
                                char                           *respBuffer,
                                char                           *additionalHeader)
{
    SYSTEM_STATUS ret_status = VWS_STATUS_ERROR;
    VWSS_API_restfulResponseCallback *response_callback = (VWSS_API_restfulResponseCallback *)resp_cb;

    if((resp_cb) && (user_data))
    {
        (*response_callback)(user_data, http_status_code, strlen(respBuffer),
                              VWSS_SP_CONTENT_TYPE_APPLICATION_JSON, true, additionalHeader,
                              respBuffer, strlen(respBuffer), false);
         ret_status = VWS_STATUS_OK;
    }
    return ret_status;
}
