/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Utilities file for CMC components                   *
*  File Name           :  cmc_util.c                                          *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Common middleware component                         *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"
#ifdef ENABLE_CMC_UTILS
#include <string.h>
#include <stdlib.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "applog.h"
#include "cmc_util.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_CMCUTIL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* This macro will indicate the maximum value of first byte of the string. */
#define DVB_LAST_PRE (0x1F)
#define SHIFT_BYTE (8)
#define HEX_BYTE_LENGTH   (2)

/***************************** STATIC PROTOTYPE FUNCTIONS *******************************/

static STATUS GetISO639LangAndSystemStringEncoding(_in_ ULONG lang_code,
    _out_ SYSTEMSTRING_Encoding *str_encod, _out_ SYSTEMLANG_ISO639 *str_lang);
static STATUS GetStringProperties(_in_ UBYTE *encoded_string,
    _out_ SYSTEMSTRING_Encoding *str_encod, _out_ SYSTEMLANG_ISO639 *str_lang,
    _out_ ULONG *lang_code_length);

/***************************** EXTERNAL FUNCTIONS *******************************/

STATUS ENGAPICmcUtilGetDVBQuadrupletFromSysLocator(_in_ const SYSTEMLOCATOR_Handle sys_handle,
    _out_ DVB_EVENT_REF *event_ref)
{
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    STATUS status = ERROR;
    uint32_t original_network_id = 0;
    uint32_t transport_stream_id = 0;
    uint32_t service_id = 0;
    uint32_t event_id = 0;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilGetDVBQuadrupletFromSysLocator"));
    if ((sys_handle == SYSTEMLOCATOR_NULL_HANDLE) || (sys_handle == SYSTEMLOCATOR_ILLEGAL_HANDLE) ||
        (event_ref == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilGetDVBQuadrupletFromSysLocator: Invalid input param"));
        return status;
    }

   sys_status = SYSTEMLOCATOR_GetIntegerProperty(sys_handle,
       SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, &original_network_id);

   sys_status |= SYSTEMLOCATOR_GetIntegerProperty(sys_handle,
       SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, &transport_stream_id);

   sys_status |= SYSTEMLOCATOR_GetIntegerProperty(sys_handle,
       SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &service_id);

   sys_status |= SYSTEMLOCATOR_GetIntegerProperty(sys_handle,
       SYSTEMLOCATOR_PROPID_I_EVENT_ID, &event_id);

    if (sys_status == SYSTEMLOCATOR_STATUS_OK)
    {
        event_ref->original_network_id = (USHORT)original_network_id;
        event_ref->transport_stream_id = (USHORT)transport_stream_id;
        event_ref->service_id = (USHORT)service_id;
        event_ref->event_id = (USHORT)event_id;

        EPGE_DBG(("ENGAPICmcUtilGetDVBQuadrupletFromSysLocator: onId = %d tsId = %d, sId = %d evtid = %d",
            event_ref->original_network_id, event_ref->transport_stream_id,
            event_ref->service_id, event_ref->event_id));
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilGetDVBQuadrupletFromSysLocator: SYSTEMLOCATOR_GetIntegerProperty()"
            " failed. sys_status: [%x]", sys_status));
    }
    EPGE_EXIT_DBG(("ENGAPICmcUtilGetDVBQuadrupletFromSysLocator"));
    return status;
}

STATUS ENGAPICmcUtilGetDVBTripletFromSysLocator(_in_ const SYSTEMLOCATOR_Handle sys_handle,
    _out_ SERVICE_REF *svc_ref)
{
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    STATUS status = ERROR;
    uint32_t original_network_id = 0;
    uint32_t transport_stream_id = 0;
    uint32_t service_id = 0;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilGetDVBTripletFromSysLocator"));
    if ((sys_handle == SYSTEMLOCATOR_NULL_HANDLE) || (sys_handle == SYSTEMLOCATOR_ILLEGAL_HANDLE) ||
        (svc_ref == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilGetDVBTripletFromSysLocator: Invalid input param"));
        return status;
    }

   sys_status = SYSTEMLOCATOR_GetIntegerProperty(sys_handle,
       SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, &original_network_id);

   sys_status |= SYSTEMLOCATOR_GetIntegerProperty(sys_handle,
       SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, &transport_stream_id);

   sys_status |= SYSTEMLOCATOR_GetIntegerProperty(sys_handle,
       SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &service_id);

    if (sys_status == SYSTEMLOCATOR_STATUS_OK)
    {
        svc_ref->original_network_id = (USHORT)original_network_id;
        svc_ref->transport_stream_id = (USHORT)transport_stream_id;
        svc_ref->service_id = (USHORT)service_id;

        EPGE_DBG(("ENGAPICmcUtilGetDVBTripletFromSysLocator: onId = %d tsId = %d, sId = %d",
            svc_ref->original_network_id, svc_ref->transport_stream_id,
            svc_ref->service_id));
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilGetDVBTripletFromSysLocator: SYSTEMLOCATOR_GetIntegerProperty()"
            " failed. sys_status: [%x]", sys_status));
    }
    EPGE_EXIT_DBG(("ENGAPICmcUtilGetDVBTripletFromSysLocator"));
    return status;
}

STATUS ENGAPICmcUtilGetCByteArrayFromSysLocator(_in_ SYSTEMLOCATOR_Handle sys_loc_handle,
    _in_ ULONG locator_property_id, _in_ ULONG max_len, _out_ UBYTE *out_buffer)
{
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilGetCByteArrayFromSysLocator"));

    if ((sys_loc_handle == SYSTEMLOCATOR_NULL_HANDLE) || (sys_loc_handle == SYSTEMLOCATOR_ILLEGAL_HANDLE) || (out_buffer == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilGetCByteArrayFromSysLocator: Invalid parameters passed."));
        return status;
    }

    sys_status = SYSTEMLOCATOR_GetStringProperty(sys_loc_handle, locator_property_id, max_len,
        out_buffer);

    if (sys_status == SYSTEMLOCATOR_STATUS_OK)
    {
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilGetCByteArrayFromSysLocator: SYSTEMLOCATOR_GetStringProperty() failed"
            " sys_status: [%x]", sys_status));
    }
    EPGE_EXIT_DBG(("ENGAPICmcUtilGetCByteArrayFromSysLocator"));
    return status;
}

STATUS ENGAPICmcUtilCreateSysLocHdlFromDvbQuadruplet(_in_ SYSTEMLOCATOR_Protocol protocol_type,
    _in_ USHORT on_id, _in_ USHORT ts_id, _in_ USHORT svc_id, _in_ USHORT evt_id,
    _out_ SYSTEMLOCATOR_Handle *sys_handle)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = SYSTEMLOCATOR_STATUS_FAILED;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilCreateSysLocHdlFromDvbQuadruplet"));
    EPGE_DBG(("ENGAPICmcUtilCreateSysLocHdlFromDvbQuadruplet: on_id: [%x] ts_id: [%x]"
        " svc_id: [%x] evt_id: [%x]", on_id, ts_id, svc_id, evt_id));

    if (sys_handle == SYSTEMLOCATOR_NULL_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilCreateSysLocHdlFromDvbQuadruplet: Invalid parameters passed."));
        return status;
    }

    sys_status = SYSTEMLOCATOR_CreateEmpty(protocol_type, SYSTEMLOCATOR_TYPE_PROGRAMME,
        sys_handle);

    if (sys_status == SYSTEMLOCATOR_STATUS_OK)
    {
        sys_status |= SYSTEMLOCATOR_SetIntegerProperty(*sys_handle,
            SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, on_id);

        sys_status |= SYSTEMLOCATOR_SetIntegerProperty(*sys_handle,
            SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, ts_id);

        sys_status |= SYSTEMLOCATOR_SetIntegerProperty(*sys_handle,
            SYSTEMLOCATOR_PROPID_I_SERVICE_ID, svc_id);

        sys_status |= SYSTEMLOCATOR_SetIntegerProperty(*sys_handle,
            SYSTEMLOCATOR_PROPID_I_EVENT_ID, evt_id);

        if (sys_status == SYSTEMLOCATOR_STATUS_OK)
        {
            status  = OK;
        }
        else
        {
            SYSTEMLOCATOR_Delete(*sys_handle);
        }
    }
    EPGE_EXIT_DBG(("ENGAPICmcUtilCreateSysLocHdlFromDvbQuadruplet"));
    return status;
}

STATUS ENGAPICmcUtilCreateSysLocFromStr(_in_ SYSTEMLOCATOR_Propid property_id,
    _in_ UBYTE *prop_str, _in_ SYSTEMLOCATOR_Type loc_type,
    _in_ SYSTEMLOCATOR_Protocol loc_protocol, _out_ SYSTEMLOCATOR_Handle *sys_handle)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilCreateSysLocFromStr"));
    EPGE_DBG(("ENGAPICmcUtilCreateSysLocFromStr: prop_str: [%s] property_id: [%d] loc_type: [%d] sys_handle: [%x]",
        " loc_protocol: [%d]",prop_str,property_id,loc_type,sys_handle, loc_protocol));

    if (sys_handle == SYSTEMLOCATOR_NULL_HANDLE || prop_str == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilCreateSysLocFromStr: Invalid parameters passed."));
        return status;
    }

    if (SYSTEMLOCATOR_CreateEmpty(loc_protocol, loc_type, sys_handle) != SYSTEMLOCATOR_STATUS_OK)
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilCreateSysLocFromStr: SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(*sys_handle,
        property_id, prop_str) != SYSTEMLOCATOR_STATUS_OK)
    {
        SYSTEMLOCATOR_Delete(*sys_handle);
        *sys_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
        EPGE_ERROR_DBG(("ENGAPICmcUtilCreateSysLocFromStr: SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else
    {
        status = OK;
    }

    EPGE_DBG(("ENGAPICmcUtilCreateSysLocFromStr: status: [%d] sys_loc_handle: [%x]", status,
        *sys_handle));
    EPGE_EXIT_DBG(("ENGAPICmcUtilCreateSysLocFromStr"));
    return status;
}

/* This function is used to convert the hex string into a byte array. Currently it is used to interpret
    the viewreport data fetched for remote playback in Bill on View. At the server side there are 2
    levels of encryption. PCDB reads the property & converts byte array to HEX string. This value is
    then converted to UTF-8 & sent on the network (UPNP). At the client STB side, the UTF-8 format
    is decrypted & the resulting hex string has to be converted back to a byte array.
    That's why the weird logic !
*/
void CMC_UTIL_ConvertHexStringToByteArray(_in_ UBYTE *hex_string,
    _in_ USHORT hex_string_len, _out_ UBYTE *byte_array, _in_ USHORT byte_array_len)
{
    USHORT byte_array_index = 0;
    USHORT hex_index = 0;
    USHORT temp_buff_index = 0;
    UBYTE temp_buff[HEX_BYTE_LENGTH] = {0};

    EPGE_ENTRY_DBG(("CMC_UTIL_ConvertHexStringToByteArray"));
    if (hex_string != NULL && byte_array != NULL && hex_string_len != 0 && byte_array_len != 0)
    {
        for(byte_array_index = 0, hex_index =0;
            byte_array_index < byte_array_len && hex_index < hex_string_len;
            byte_array_index++)
        {
            temp_buff[0] = hex_string[hex_index++];
            temp_buff[1] = hex_string[hex_index++];

            for(temp_buff_index = 0; temp_buff_index < HEX_BYTE_LENGTH; temp_buff_index++)
            {
                /* only 0 to 9, a to f and A to F need to be considered since input is hex string */
                if ('0' <= temp_buff[temp_buff_index] && temp_buff[temp_buff_index] <= '9')
                    temp_buff[temp_buff_index] = temp_buff[temp_buff_index] - '0';
                else if('A' <= temp_buff[temp_buff_index] && temp_buff[temp_buff_index] <= 'F')
                    temp_buff[temp_buff_index] = temp_buff[temp_buff_index] - ('A' - 10);
                else if('a' <= temp_buff[temp_buff_index] && temp_buff[temp_buff_index] <= 'f')
                    temp_buff[temp_buff_index] = temp_buff[temp_buff_index] - ('a' - 10);
                else
                    temp_buff[temp_buff_index] = 0;
            }

            byte_array[byte_array_index] = temp_buff[0]*16 + temp_buff[1];
        }
    }
    EPGE_EXIT_DBG(("CMC_UTIL_ConvertHexStringToByteArray"));
}

void CMC_UTIL_ConvertBytesToHexString(_in_ UBYTE *byte_array, _in_ ULONG byte_array_len,
                             _out_ UBYTE *hex_string, _in_ ULONG hex_string_len)
{
    ULONG byte_array_index, hex_string_index = 0;
    ULONG max_write = 0;

    EPGE_ENTRY_DBG(("CMC_UTIL_ConvertBytesToHexString"));

    if (byte_array != NULL && byte_array_len > 0 && hex_string_len > HEX_BYTE_LENGTH && hex_string != NULL)
    {
        memset(hex_string, 0 , sizeof(hex_string_len));

        max_write = hex_string_len - HEX_BYTE_LENGTH;
        for(byte_array_index = 0; ((byte_array_index < byte_array_len) && (hex_string_index < max_write)); byte_array_index++)
        {
            sprintf(((char *)&hex_string[hex_string_index]),"%02x", byte_array[byte_array_index]);
            hex_string_index = hex_string_index + HEX_BYTE_LENGTH;
        }
    }
    EPGE_EXIT_DBG(("CMC_UTIL_ConvertBytesToHexString"));
}

STATUS ENGAPICmcUtilGetCByteArrayFromSystemString(
    _in_ SYSTEMSTRING_Handle handle, _out_ UBYTE *out_data, _in_ ULONG max_len)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = SYSTEMSTRING_STATUS_FAILED;
    ULONG len = 0;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString"));

    if ((handle == SYSTEMSTRING_NULL_HANDLE) || (out_data == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString: Invalid param passed."));
        return ERROR;
    }

    /* max_len -1 is used to leave space for null termination */
    sys_status = SYSTEMSTRING_GetBytes((SYSTEMSTRING_Handle)handle,
        SYSTEMSTRING_ENCODING_UNCHANGED, (max_len -1), (uint32_t *)&len, out_data);

    if (sys_status != SYSTEMSTRING_STATUS_OK)
    {
        out_data[0] = '\0';
        EPGE_ERROR_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString: SYSTEMSTRING_GetBytes() failed."));
    }
    else
    {
        out_data[len] = '\0';
        EPGE_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString: string len: %d", len));
        EPGE_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString: converted string: %s", out_data));
        status  = OK;
    }

    EPGE_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString: status: %d", status));

    EPGE_EXIT_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString"));

    return status;
}

STATUS ENGAPICmcUtilCreateSystemString(_in_ UBYTE *encoded_string,
    _in_ UBYTE *iso639,_in_ USHORT len,  _out_ SYSTEMSTRING_Handle *handle)
{
    SYSTEMLANG_ISO639 sys_lang = {0};
    SYSTEM_STATUS sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilCreateSystemString"));

    EPGE_DBG(("ENGAPICmcUtilCreateSystemString: Input plain string: [%s] iso639: [%s]",
        encoded_string, iso639));
    sys_status = SYSTEMLANG_MapIso639(iso639, &sys_lang);

    if (sys_status == SYSTEMLANG_STATUS_OK)
    {
        sys_status = SYSTEMSTRING_CreateLong(encoded_string, len,
            SYSTEMSTRING_ENCODING_UTF8, sys_lang, TRUE, handle);
        EPGE_DBG(("ENGAPICmcUtilCreateSystemString: sys_status: [%x] handle: [%x]",
            sys_status, *handle));

        status = ((sys_status == SYSTEMSTRING_STATUS_OK) ? OK : ERROR);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPICmcUtilCreateSystemString: SYSTEMLANG_MapIso639() failed."));
    }

    EPGE_DBG(("ENGAPICmcUtilCreateSystemString: status : [%d]", status));
    EPGE_EXIT_DBG(("ENGAPICmcUtilCreateSystemString"));
    return status;
}

STATUS ENGAPICmcUtilGetUtf8SystemStringFromDvbString(_in_ UBYTE *encoded_string,
    _out_ SYSTEMSTRING_Handle *handle)
{
    SYSTEM_STATUS sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    STATUS status = ERROR;
    ULONG utf8_str_length = 0;
    UBYTE *utf8_string = NULL;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilGetUtf8SystemStringFromDvbString"));

    if (encoded_string == NULL || handle == NULL)
    {
        EPGE_DBG(("ENGAPICmcUtilGetUtf8SystemStringFromDvbString: Invalid input parameters"));
        EPGE_EXIT_DBG(("ENGAPICmcUtilGetUtf8SystemStringFromDvbString"));
        return status;
    }

    *handle = SYSTEMSTRING_NULL_HANDLE;

    /* STEP 1: Get the UTF8 encoded string from the DVB encoded string. */
    status = ENGAPICmcUtilGetUtf8StringFromDvbString(encoded_string,
                                       &utf8_string, &utf8_str_length);

    if (status == OK)
    {
        /* STEP 2: Create the systemstring handle by passing the converted UTF8 encoded string. */
        sys_status = SYSTEMSTRING_CreateLong(utf8_string, utf8_str_length,
                         SYSTEMSTRING_ENCODING_UTF8, SYSTEMLANG_ISO639_any,
                         TRUE, handle);

        EPGE_DBG(("ENGAPICmcUtilGetUtf8SystemStringFromDvbString: sys_status: [%x] handle: [%x]",
            sys_status, *handle));

        if (sys_status != SYSTEMSTRING_STATUS_OK)
        {
            status = ERROR;
            SYSTEMSTRING_Destroy(*handle);
        }
    }

    /* Frees the memory allocated for the utf8 string. */
    APIFree(utf8_string);

    EPGE_DBG(("ENGAPICmcUtilGetUtf8SystemStringFromDvbString: status : [%d]", status));

    EPGE_EXIT_DBG(("ENGAPICmcUtilGetUtf8SystemStringFromDvbString "));

    return status;
}

/***************************** STATIC FUNCTIONS *******************************/

static STATUS GetISO639LangAndSystemStringEncoding(_in_ ULONG lang_code,
    _out_ SYSTEMSTRING_Encoding *str_encod, _out_ SYSTEMLANG_ISO639 *str_lang)
{
    STATUS status = OK;

    EPGE_DBG(("GetISO639LangAndSystemStringEncoding lang code = 0x%x", lang_code));

    switch (lang_code)
    {
        case 0x100001:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_1;
            break;
        case 0x100002:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_2;
            break;
        case 0x100003:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_3;
            break;
        case 0x100004:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_4;
            break;
        case 0x0:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_6937_DVB;
            break;
        case DVB_CYRILLIC_PRE:
        case 0x100005:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_RUSSIAN;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_5;
            break;
        case DVB_ARABIC_PRE:
        case 0x100006:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*arabic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_6;
            break;
        case DVB_GREEK_PRE:
        case 0x100007:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;/*greek*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_7;
            break;
        case DVB_HEBREW_PRE:
        case 0x100008:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_HEBREW;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_8;
            break;
        case DVB_LATIN5_PRE:
        case 0x100009:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_9;
            break;
        case DVB_LATIN6_PRE:
        case 0x10000a:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_ENGLISH;
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_10;
            break;
        case DVB_THAI_PRE:
        case 0x10000b:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*thai*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_11;
            break;
        case DVB_INDIAN_PRE:
        case DVB_LATIN7_PRE:
        case 0x10000d:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*baltic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_13;
            break;
        case DVB_CELTIC_PRE:
        case 0x10000e:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*celtic*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_14;
            break;
        case DVB_LATIN9_PRE:
        case 0x10000f:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Western European*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_8859_15;
            break;
        case DVB_UNICODE_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*BMP(Unicode)*/
            *str_encod = SYSTEMSTRING_ENCODING_ISO_10646_1;
            break;
        case DVB_KOREAN_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_KOREAN; /*Korean*/
            *str_encod = SYSTEMSTRING_ENCODING_KSC5601_1987;
            break;
        case DVB_GB2312_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Simplified Chinese*/
            *str_encod = SYSTEMSTRING_ENCODING_GB_2312_1980;
            break;
        case DVB_BIG5_TRADITIONAL_CHINESE_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE; /*Traditional Chinese*/
            *str_encod = SYSTEMSTRING_ENCODING_BIG5_10646_1;
            break;
        case DVB_UTF8_PRE:
            *str_lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;
            *str_encod = SYSTEMSTRING_ENCODING_UTF8_10646_1;
            break;
        default:
            EPGE_DBG(("GetISO639LangAndSystemStringEncoding: Unhandled Language code: 0x0%x",
                 lang_code));
            status = ERROR;
            break;
    }

    EPGE_DBG(("GetISO639LangAndSystemStringEncoding: Language: 0x0%x,"
        " Encoding: %ld, status: %d",*str_lang, *str_encod, status));

    return status;
}

static STATUS GetStringProperties(_in_ UBYTE *encoded_string, _out_ SYSTEMSTRING_Encoding *str_encod,
    _out_ SYSTEMLANG_ISO639 *str_lang,_out_ ULONG *lang_code_length)
{
    ULONG language_code = 0;
    STATUS status = ERROR;

    if ((DVB_CYRILLIC_PRE <= encoded_string[0]) && (DVB_LAST_PRE >= encoded_string[0]))
    {
        /* If first byte is 0x10 in that case it is a 3 byte language code. This is as per the A4 table
           given in DVB specification */
        if (DVB_8859_EXT_PRE == encoded_string[0]) {
            language_code = encoded_string[0];
            language_code <<= SHIFT_BYTE;
            (*lang_code_length)++;
            language_code |= encoded_string[*lang_code_length];
            language_code <<= SHIFT_BYTE;
            (*lang_code_length)++;
        }
        language_code |= encoded_string[*lang_code_length];
        (*lang_code_length)++;
    }

    status = GetISO639LangAndSystemStringEncoding(language_code, str_encod, str_lang);

    return status;
}

/* The caller must free the *dest_string once done. */
STATUS ENGAPICmcUtilRemoveControlChar(_in_ UBYTE *encoded_string, _out_ UBYTE **dest_string)
{
    STATUS status = ERROR;
    SYSTEMSTRING_Encoding str_encod = SYSTEMSTRING_ENCODING_UNDEF;
    SYSTEMLANG_ISO639 str_lang = SYSTEMLANG_ISO639_ANY;
    ULONG lang_code_length = 0;
    USHORT encoded_string_len = 0;
    UBYTE *p_data = NULL;
    UBYTE *p_src_data = NULL;
    UBYTE *p_dest = NULL;
    USHORT unicode_char = 0;
    ULONG length = 0;
    ULONG loop_index = 0;
    ULONG size_value = 0;
    ULONG char_count = 0;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilRemoveControlChar"));
    if ((encoded_string == NULL) || (dest_string == NULL) || (*dest_string != NULL))
    {
        EPGE_ERROR_DBG(("Invalid parameters passed."));
        return status;
    }
    status = GetStringProperties(encoded_string, &str_encod, &str_lang, &lang_code_length);
    EPGE_DBG(("GetStringProperties: status[%d] encode_string[%s] str_encod[%d] str_lang[%d] lang_code_length[%d]",
              status, encoded_string, str_encod, str_lang, lang_code_length));
    if (status == OK && ((str_encod == SYSTEMSTRING_ENCODING_KSC5601_1987) || (str_encod == SYSTEMSTRING_ENCODING_GB_2312_1980) ||
                         (str_encod == SYSTEMSTRING_ENCODING_BIG5_10646_1) || (str_encod == SYSTEMSTRING_ENCODING_UTF8_10646_1)))
    {
        EPGE_ERROR_DBG(("Unsupported Encoding type str_encod[%d]", str_encod));
        status = ERROR;
    }
    if (status == OK)
    {
        APIStrLen(encoded_string, &encoded_string_len);
        size_value = encoded_string_len;
        p_data = (UBYTE *)APIMalloc(size_value);
        if (p_data == NULL)
        {
            EPGE_ERROR_DBG(("Dest_string Memory Allocation failed"));
            return ERROR;
        }

#ifdef ENABLE_SAFEC_LIB_SUPPORT
        if(EOK != memset_s(p_data, size_value, 0, size_value)
        {
            APIFree(p_data);
            status = ERROR;
        }
#else
        memset(p_data, 0, size_value);
#endif
        if(status == OK)
        {
            p_dest = p_data;
            length = lang_code_length;
            p_src_data = &encoded_string[lang_code_length];
            if (lang_code_length)
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                if (EOK != memcpy_s(p_dest, lang_code_length, encoded_string, lang_code_length))
                {
                    APIFree(p_data);
                    status = ERROR;
                }
#else
                memcpy(p_dest, encoded_string, lang_code_length);
#endif
            }
       }
       if(status == OK)
       {
            /* Skipping language chars */
            size_value -= lang_code_length;
            if (str_encod == SYSTEMSTRING_ENCODING_ISO_10646_1)
            {
                /* Unicode string handling */
                /* Skipping NULL bytes for unicode */
                char_count = size_value - 2;
                for (loop_index = 0; loop_index < char_count; loop_index += 2)
                {
                    unicode_char = (USHORT)(*(p_src_data + 1) | (*(p_src_data) << 8));
                    /* non control characters */
                    if (unicode_char > 0x001F)
                    {
                        *(p_dest + length++) = *p_src_data;
                        *(p_dest + length++) = *(p_src_data + 1);
                    }
                    else
                    {
                        switch (unicode_char)
                        {
                        case 0x000A: /*Line Feed*/
                            *(p_dest + length++) = *p_src_data;
                            *(p_dest + length++) = *(p_src_data + 1);
                            break;
                        default:
                            break;
                        }
                    }
                    p_src_data += 2;
                }
                *(p_dest + length++) = 0x00;
                *(p_dest + length++) = 0x00;
            }
            else
            {
                /* Dvb Ascii string handling */
                /* Skipping NULL byte for ascii */
                char_count = size_value - 1;
                for (loop_index = 0; loop_index < char_count; loop_index++)
                {
                    /* non control characters */
                    if (*(p_src_data + loop_index) > 0x1F)
                    {
                        switch (*(p_src_data + loop_index))
                        {
                        case 0xAA:
                        case 0xBB:
                        case 0xB3:
                        case 0xFF:
                        case 0xAB:
                        case 0xB4:
                        case 0xC4:
                            break;
                        case 0x25: /*removing "%" because it was part of delimiters*/
                            if (*(p_src_data + loop_index - 1) != 0x01)
                            {
                                *(p_dest + length++) = *(p_src_data + loop_index);
                            }
                            break;
                        case 0x27: /*removing " ' " because it waspart of delimiters*/
                            if (*(p_src_data + loop_index - 1) != 0x25)
                            {
                                *(p_dest + length++) = *(p_src_data + loop_index);
                            }
                            break;
                        default:
                            *(p_dest + length++) = *(p_src_data + loop_index);
                            break;
                        }
                    }
                    else
                    {
                        switch (*(p_src_data + loop_index))
                        {
                        case 0x0A: /*Line Feed*/
                            *(p_dest + length++) = *(p_src_data + loop_index);
                            break;
                        default:
                            break;
                        }
                    }
                }
                *(p_dest + length++) = 0x00;
            }
            *dest_string = p_data;
        }
    }

    EPGE_DBG(("ENGAPICmcUtilRemoveControlChar: status[%d] length[%d] dest_string[%s]", status, length, *dest_string));
    EPGE_EXIT_DBG(status);
    return status;
}

STATUS ENGAPICmcUtilGetUtf8StringFromDvbString(_in_ UBYTE *encoded_string,
                        _out_ UBYTE **utf8_string, _out_ ULONG *utf8_str_length)
{
    STATUS status = ERROR;
    SYSTEMSTRING_Encoding str_encod = SYSTEMSTRING_ENCODING_UNDEF;
    SYSTEMLANG_ISO639 str_lang = SYSTEMLANG_ISO639_ANY;
    SYSTEM_STATUS sys_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEMSTRING_Handle string_handle = SYSTEMSTRING_NULL_HANDLE;
    ULONG lang_code_length = 0;
    ULONG buff_length = 0;

    status = GetStringProperties(encoded_string, &str_encod, &str_lang, &lang_code_length);

    if (status == OK)
    {
        status = ERROR;
        /* Get the string length after skipping the language code. */
        APIStrLen(encoded_string, (USHORT *)&buff_length);
    buff_length = buff_length - lang_code_length;

        sys_status = SYSTEMSTRING_CreateLong(&(encoded_string[lang_code_length]), buff_length,
                      str_encod, str_lang, TRUE, &string_handle);

        EPGE_DBG(("ENGAPICmcUtilGetUtf8StringFromDvbString: sys_status: [%x] handle: [%x]",
            sys_status, string_handle));

        if (string_handle != SYSTEMSTRING_NULL_HANDLE && sys_status == SYSTEMSTRING_STATUS_OK)
        {
            buff_length = 0;
            sys_status = SYSTEMSTRING_GetByteLength(string_handle,
                      SYSTEMSTRING_ENCODING_UTF8, (uint32_t*)&buff_length);

            if (buff_length != 0 && sys_status == SYSTEMSTRING_STATUS_OK)
            {
                /* Allocates memory for the utf8 string. */
                *utf8_string = (UBYTE *)APIMalloc(buff_length * sizeof(UBYTE));
                if (*utf8_string != NULL)
                {
                    memset(*utf8_string, 0, (buff_length * sizeof(UBYTE)));
                    sys_status = SYSTEMSTRING_GetBytes(string_handle, SYSTEMSTRING_ENCODING_UTF8,
                    buff_length, (uint32_t*)utf8_str_length, *utf8_string);
                    if (sys_status == SYSTEMSTRING_STATUS_OK)
                    {
                        status = OK;
                    }
                }
            }
            SYSTEMSTRING_Destroy(string_handle);
        }
    }

    return status;
}

STATUS ENGAPICmcUtilGetLangStrFromSysLang(
                    SYSTEMLANG_ISO639 syslang_handle, UBYTE *lang_string)
{
    SYSTEM_STATUS           sys_status = SYSTEMLOCATOR_STATUS_OK;
    STATUS                  status = ERROR;
    SYSTEMLANG_ISO639_CODE  sys_lang;

    EPGE_ENTRY_DBG(("ENGAPICmcUtilGetLangStrFromSysLang"));

    /* Decode Language Handle to get the Language String */
    sys_status = SYSTEMLANG_GetIso639Code(
                    syslang_handle,
                    (SYSTEMLANG_ISO639_CODE *)&sys_lang);
    if(SYSTEMLANG_STATUS_OK == sys_status)
    {
        APIStrnCpy(lang_string, sys_lang.code,(SYSTEMLANG_BYTES_IN_ISO639_CODE+1));
        lang_string[SYSTEMLANG_BYTES_IN_ISO639_CODE] = '\0';
        status = OK;
        EPGE_DBG(("ENGAPICmcUtilGetLangStrFromSysLang: language: [%s]",lang_string));
    }
    else
    {
        EPGE_DBG(("ENGAPICmcUtilGetLangStrFromSysLang: SYSTEMLANG_GetIso639Code: "
            "status [%d]",sys_status));
    }
    EPGE_EXIT_DBG(("ENGAPICmcUtilGetLangStrFromSysLang"));
    return status;
}

STATUS ENGAPICmcUtilGetAsciiStringFromDvbString(_in_ UBYTE *encoded_string,
                        _out_ UBYTE **ascii_string, _in_out_ USHORT *ascii_str_length)
{

    STATUS status = ERROR;
    UBYTE *str = NULL;
    USHORT str_len = 0;
    USHORT str_idx = 0;

    if (!encoded_string || !ascii_string || !ascii_str_length || (*ascii_str_length == 0))
    {
        return status;
    }

    str = (UBYTE *)APIMalloc((*ascii_str_length) * sizeof(UBYTE));

    if (str != NULL)
    {
        for (str_idx = 0, str_len = 0; str_idx < *ascii_str_length; str_idx++)
        {
            if ((encoded_string[str_idx] > 0x1F) && (encoded_string[str_idx] < 0x7F))
            {
                str[str_len++] = encoded_string[str_idx];
            }
        }
        str[str_len] = 0;
        *ascii_string = str;
        *ascii_str_length = str_len;
        status = OK;
    }

    return status;
}

#endif /* ENABLE_CMC_UTILS */

