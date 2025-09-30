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
 * File :        vws_json_fusion.c
 * Description : VWS JSON utility functions
 */

#include <stdbool.h>
#include "system_common.h"
#include "vws_json.h"
#include "vws_json_evo.h"
#include "vws_mem.h"
#include "vwss_conv.h"
#include "vwss_diag.h"
#include <string.h>
#include "vws_context.h"

/***************/
/* Local types */
/***************/

/*******************/
/* Local variables */
/*******************/

/*********************/
/* Local definitions */
/*********************/
#define FILE_URI_SCHEME_STR        "file://"
#define FILE_URI_SCHEME_STR_LEN    strlen(FILE_URI_SCHEME_STR)
#define FILE_URI_PREFIX_LEN        strlen("file://pvr/")

/*******************/
/* Local functions */
/*******************/

/**********************/
/* Exported functions */
/**********************/

SYSTEM_STATUS VWS_Format_System_String_Property_To_JSON(VWS_JSON_Context_t *json,
                                                        const char *prop_name,
                                                        SYSTEMSTRING_Handle str_handle)
{
    char *str = (char *)VWSS_formatString(str_handle);
    if (str)
    {
        VWS_Format_String_Property_To_JSON(json, prop_name, str);
        VWS_free(str);
    }

    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_System_Locator_Property_To_JSON(VWS_JSON_Context_t *json,
                                                         const char *prop_name,
                                                         SYSTEMLOCATOR_Handle locator_handle)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    char *uri;

    VWSS_DECLARE_FN();

    uri = (char *)VWSS_formatPublicURI(locator_handle);
    if (uri != NULL)
    {       
        status = VWS_Format_String_Property_To_JSON(json, prop_name, uri);
        (void)VWS_free(uri);
    }       
    else    
    {       
        VWSS_LOG_WARN(("Fail to format locator to public uri"));       
    }

    return status;
}

SYSTEMUTIL_JSON_Item VWS_Parse_JSON_Body(const char *body, uint32_t bodyLength)
{
    SYSTEMUTIL_JSON_Item json_item = NULL;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("VWS_Parse_JSON_Body: body=%s, bodyLength=%u", body, bodyLength));

    if (body && bodyLength>0)
    {
#if 0 // g_vws_ctx is no-where defined ..Needs to taken up in clean-up activity.
        if (g_vws_ctx)
        {
            json_item = SYSTEMUTIL_JSON_Parse(body, g_vws_ctx);
        }
        else
        {
            VWSS_LOG_WARN(("No sysutil context"));
        }
#endif // g_vws_ctx is no-where defined ..Needs to taken up in clean-up activity.
    }
    else
    {
        VWSS_LOG_WARN(("No data"));
    }

    return json_item;
}

SYSTEM_STATUS VWS_JSON_Get_Integer(SYSTEMUTIL_JSON_Item json_object,
                                   const char *prop_name,
                                   uint32_t *intVal)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEMUTIL_JSON_Item json_item = NULL;

    VWSS_DECLARE_FN();

    json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, prop_name);
    if (json_item && SYSTEMUTIL_JSON_Item_GetType(json_item) == SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)
    {
        *intVal = SYSTEMUTIL_JSON_Item_GetUInt32(json_item);
        status = VWS_STATUS_OK;
    }
    else
    {
        VWSS_LOG_INFO(("Prop %s not found or invalid type", prop_name));
    }

    return status;
}

SYSTEM_STATUS VWS_JSON_Get_Bool(SYSTEMUTIL_JSON_Item json_object,
                                const char *prop_name,
                                bool *boolVal)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEMUTIL_JSON_Item json_item = NULL;

    VWSS_DECLARE_FN();

    json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, prop_name);
    if (json_item)
    {
        SYSTEMUTIL_JSON_Item_Type json_type = SYSTEMUTIL_JSON_Item_GetType(json_item);
        if (json_type == SYSTEMUTIL_JSON_ITEM_TYPE_TRUE)
        {
            *boolVal = true;
            status = VWS_STATUS_OK;
        }
        else if (json_type == SYSTEMUTIL_JSON_ITEM_TYPE_FALSE)
        {
            *boolVal = false;
            status = VWS_STATUS_OK;
        }
        else
        {
            VWSS_LOG_INFO(("Prop %s invalid type", prop_name));
        }
    }
    else
    {
        VWSS_LOG_INFO(("Prop %s not found", prop_name));
    }

    return status;
}

SYSTEM_STATUS VWS_JSON_Get_System_Locator(SYSTEMUTIL_JSON_Item json_object,
                                           const char *prop_name,
                                           SYSTEMLOCATOR_Handle *locator_handle)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEMUTIL_JSON_Item json_item = NULL;

    VWSS_DECLARE_FN();

    json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, prop_name);
    if (json_item && SYSTEMUTIL_JSON_Item_GetType(json_item) == SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
    {
        const char *str = SYSTEMUTIL_JSON_Item_GetString(json_item);
        status = VWSS_parseLocator((unsigned char*)str, locator_handle);
        if (status != VWS_STATUS_OK)
        {
            VWSS_LOG_WARN(("Invalid locator %s", str));
        }
    }
    else
    {
        VWSS_LOG_INFO(("Prop %s not found or invalid type", prop_name));
    }

    return status;
}

SYSTEM_STATUS VWS_JSON_Get_System_DateTime(SYSTEMUTIL_JSON_Item json_object,
                                           const char *prop_name,
                                           SYSTEMTIME_TIMEDATE *timeDate)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEMUTIL_JSON_Item json_item = NULL;

    VWSS_DECLARE_FN();

    json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, prop_name);
    if (json_item && SYSTEMUTIL_JSON_Item_GetType(json_item) == SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
    {       
        const char *str = SYSTEMUTIL_JSON_Item_GetString(json_item);
        struct tm tm_val;
        memset(&tm_val, 0, sizeof(tm_val));
        if (strptime(str, "%FT%TZ", &tm_val)) // %F=YYYY-mm-dd, %T=HH:MM:SS
        {       
            *timeDate = timegm(&tm_val);
            status = VWS_STATUS_OK;
        }       
        else    
        {       
            VWSS_LOG_WARN(("Invalid dateTime %s", str));
        }       
    }
    else
    {
        VWSS_LOG_INFO(("Prop %s not found or invalid type", prop_name));
    }

    return status;
}

SYSTEM_STATUS VWS_JSON_Get_System_String(SYSTEMUTIL_JSON_Item json_object,
                                         const char *prop_name,
                                         SYSTEMSTRING_Handle *str_handle)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEMUTIL_JSON_Item json_item = NULL;

    VWSS_DECLARE_FN();

    json_item = SYSTEMUTIL_JSON_Object_GetItem(json_object, prop_name);
    if (json_item && SYSTEMUTIL_JSON_Item_GetType(json_item) == SYSTEMUTIL_JSON_ITEM_TYPE_STRING)
    {
        const char *str = SYSTEMUTIL_JSON_Item_GetString(json_item);
        VWSS_parseString((const uint8_t*)str, str_handle);
        status = VWS_STATUS_OK;
    }
    else
    {
        VWSS_LOG_INFO(("Prop %s not found or invalid type", prop_name));
    }

    return status;
}


SYSTEM_STATUS VWS_Format_ContentPlayUri_From_Locator(VWS_JSON_Context_t *json,
                                                     SYSTEMLOCATOR_Handle locator_handle)
{
    char publicUri[SYSTEMLOCATOR_MAX_SIZE_ANY];
    char contentPlayUri[SYSTEMLOCATOR_MAX_SIZE_ANY];
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();
#if 0 //* SYSTEMLOCATOR_GetPublicURI is no-where defined ..Needs to taken up in clean-up activity.*/
    status = SYSTEMLOCATOR_GetPublicURI(locator_handle, SYSTEMLOCATOR_MAX_SIZE_ANY, (uint8_t *)publicUri);
#endif /* SYSTEMLOCATOR_GetPublicURI is no-where defined ..Needs to taken up in clean-up activity.*/

    if (SYSTEM_STATUS_IS_OK(status))
    {
        const char * p = publicUri;
        int n = 0;
        if(strncmp(p, FILE_URI_SCHEME_STR, FILE_URI_SCHEME_STR_LEN) == 0)
        {
            n = snprintf(contentPlayUri, SYSTEMLOCATOR_MAX_SIZE_ANY, "%s%s", 
                "http://localhost/content?uri=pvr://", publicUri+FILE_URI_PREFIX_LEN);
            p = contentPlayUri;
        }
        if (n > SYSTEMLOCATOR_MAX_SIZE_ANY)
        {
            VWSS_LOG_WARN(("contentPlayUri truncated n=%d", n));
        }
        status = VWS_Format_String_Property_To_JSON(json, "contentPlayUri", p);
    }
    else
    {
        VWSS_LOG_WARN(("SYSTEMLOCATOR_GetPublicURI status=%X", status));
        status = VWS_STATUS_FAILED;
    }

    return status;
}


SYSTEM_STATUS VWS_Format_Media_Property_To_JSON(VWS_JSON_Context_t *json,
                                                const char *prefix,
                                                SYSTEMSTRING_Handle str_handle,
                                                const char *classification,
                                                int width,
                                                int height)
{
    char *str = (char *)VWSS_formatString(str_handle);
    if (str)
    {
        char full_uri[600];

        VWS_JSON_StartObject(json);

        snprintf(full_uri, sizeof(full_uri), "%s%s", prefix, str);

        VWS_Format_String_Property_To_JSON(json, "uri", full_uri);

        VWS_Format_String_Property_To_JSON(json, "classification", classification);

        if (!strncasecmp(str+strlen(str)-strlen(".png"), ".png", strlen(".png")))
        {
            VWS_Format_String_Property_To_JSON(json, "mimeType", "image/png");
        }
        else if (!strncasecmp(str+strlen(str)-strlen(".jpg"), ".jpg", strlen(".jpg")) ||
                 !strncasecmp(str+strlen(str)-strlen(".jpeg"), ".jpeg", strlen(".jpeg")))
        {
            VWS_Format_String_Property_To_JSON(json, "mimeType", "image/jpeg");
        }

        if (width)  VWS_Format_Uint32_Property_To_JSON(json, "width",  width);
        if (height) VWS_Format_Uint32_Property_To_JSON(json, "height", height);

        VWS_free(str);

        VWS_JSON_EndObject(json);
    }

    return VWS_STATUS_OK;
}


SYSTEM_STATUS VWS_Format_Current_Time_To_JSON(VWS_JSON_Context_t *json,
                                              const char *prop_name)
{
    SYSTEM_STATUS status;
    SYSTEMTIME_TIMEDATE systemtime = SYSTEMTIME_TIMEDATE_INVALID;
    uint32_t milliseconds = 0;

    status = SYSTEMTIME_GetTimeMillis(&systemtime, &milliseconds);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        VWS_Format_Double_Property_With_Format_To_JSON(json, prop_name,
                                                       systemtime + milliseconds * 1e-3,
                                                       "%.3f");
    }

    return status;
}
 
