#include <stdbool.h>
#include "system_common.h"
#include "vws_json.h"
#include "vws_mem.h"
#include <string.h>
#include <time.h>
#include <type.h>
#include "dp_api.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"
#include "vwss_util.h"
#include "vwss_transcoder.h"

SYSTEM_STATUS VWS_JSON_EndObject(VWS_JSON_Context_t *json)
{
   return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_StartObject(VWS_JSON_Context_t *json)
{
   return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_Clear_Buffer(VWS_JSON_Context_t *json)
{
   return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddString(VWS_JSON_Context_t *json, const char *strVal)
{
   return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddItem(VWS_JSON_Context_t *json, const char *name)
{
   return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Common_Header_To_JSON(VWS_JSON_Context_t *json, uint32_t totalCount)
{
   return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_CMDC_Error_To_JSON(VWS_JSON_Context_t *json,
                                            const char *error_code,
                                            const char *error_msg)
{
   return VWS_STATUS_OK;
}



void VWS_JSON_Set_Http_Status(VWS_JSON_Context_t *json, uint32_t http_status)
{
    json->http_status = http_status;
}

SYSTEM_STATUS VWS_JSON_Flush_Buffer(VWS_JSON_Context_t *json, bool complete)
{
   return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_String_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str)
{
   return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_StartArray(VWS_JSON_Context_t *json)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_EndArray(VWS_JSON_Context_t *json)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_Context_Term(VWS_JSON_Context_t *json)
{
    if (json->respCb)
    {
        json->respCb(NULL,
                     json->http_status,
                     0,
                     "application/json",
                     1,
                     NULL,
                     NULL,
                     0,
                     false);
    }
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_Prepare_Buffer(VWS_JSON_Context_t *json)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_Context_Init(VWS_JSON_Context_t *json)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Handle_Conversions (VWS_JSON_Context_t *json, const char *prop_name, const char *str, CONVERSION_TYPE conversion_type)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_64Bits_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, xint64_t val)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_JSON_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddDelimiter(VWS_JSON_Context_t*json)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Uint32_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, uint32_t val)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Bool_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, bool val)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_free(void *ptr)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWSS_UTIL_GetLocatorFromDVBUrl( UBYTE *dvb_url, LOCATOR *locator)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_URI_Encode(char * str_Src,uint32_t src_max_len, char * str_encoded)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWSS_UTIL_GetTokenUsingIndicator(uint8_t *path,uint8_t *ref,char indicator,uint8_t *token)
    {
        SYSTEM_STATUS status = VWS_STATUS_ERROR;

        uint8_t *path_base;
        uint8_t *ref_base;
        uint8_t *p_path;

        uint32_t  hhid;
        char skip_path[MAX_BASE_REQUEST_PATH_LEN] = { 0 };
        int scan_result = 0;

        bool  indicator_found = false;
        bool  ignore_other_indicator = false;
        uint8_t *token_ptr;

        scan_result =
            sscanf((char *)path, "/pps/households/%u/%s", &hhid, skip_path);
        if (scan_result != 2)
        {
            status = VWS_STATUS_ERROR;
            return (status);
        }

        p_path = skip_path;
        token_ptr = token;

        while (*p_path && *ref)
        {
            path_base = p_path;
            ref_base = ref;

            while (*p_path && *ref && (*p_path == *ref))
            {
                ref++;
                p_path++;
            }

            if(*ref == indicator)
            {
                indicator_found = true;
                if(*(ref + 1) != '\0')
                {
                    /*Identified '?' The rest of the string need to be parsed, so skip to the next character*/
                    ref++;
                }
                else
                {
                    /*Probably the ref ends with ?.Keep incrementing the path and and increment ref if p_path ends */
                    *token_ptr++ = *p_path;
                    p_path++;

                    if (*p_path == '\0')
                    {
                        ref++;
                    }
                }
            }
            /* Reference path may have more than one indicators. Need to ignore any other indicator we are not interested in */
        else if (*ref == PPS_PROFILE_INDICATOR_CHAR || *ref == PPS_CI_INDICATOR_CHAR)
            {
                ignore_other_indicator = true;
                /* Keep incrementing the path and increment ref if p_path ends.*/
                if(*(ref + 1) != '\0')
                {
                    /*Identified indicator. The rest of the string need to be parsed, so skip to the next character*/
                    ref++;
                }
                else
                {
                    p_path++;
                    if (*p_path == '\0')
                    {
                        ref++;
                    }
                }
            }
            else if(indicator_found && (*p_path != *ref)) /*Only if indicator is previously found copy the token here*/
            {
                *token_ptr++ = *path_base;
                p_path = path_base + 1;     /*Moving the path to one step ahead in case of mis match*/
                ref = ref_base;             /*Setting the ref back in case of mis match as we need to search the whole reference again from the new path*/
            }
            else if(ignore_other_indicator && (*p_path != *ref)) /*Only if other indicator is previously found, increment path*/
            {
                p_path = path_base + 1;     /*Moving the path to one step ahead in case of mis match*/
                ref = ref_base;             /*Setting the ref back in case of mis match as we need to search the whole reference again from the new path*/
            }
            else
            {
                status = VWS_STATUS_ERROR;
                break;
            }
        }

        if(*p_path == '\0' && (*ref == '\0'))
        {
            *token_ptr = '\0';
            status = VWS_STATUS_OK;
        }
        return status;
    }

#ifdef ENABLE_SYNC_AND_GO

static VWSS_TRANSCODER_CONFIG f_vwss_transcoder_config;

SYSTEM_STATUS VWSS_TRANSCODE_GetTranscodeProfileName(ULONG profileId,  UBYTE *profile_name)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWSS_TRANSCODE_GetProfileIdFromProfileName(UBYTE *profile_str,ULONG *profile_id)
{
    return VWS_STATUS_OK;
}

VWSS_TRANSCODER_CONFIG *VWSS_TRANSCODE_GetTranscoderConfig(void)
{
    return &f_vwss_transcoder_config;
}

#endif

SYSTEM_STATUS VWS_Format_Int32_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, int val)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_Link_To_JSON(VWS_JSON_Context_t *json, const char *name, const char *href, const char *method, bool templated)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_REF_Error_To_JSON(VWS_JSON_Context_t *json, VWS_REF_ERROR_INFO *err_info)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddDelimiterWithOutChecking(VWS_JSON_Context_t*json)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWSS_UTIL_GetDeviceId( UBYTE* device_id )
{
    strcpy(device_id, "123456");
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWSS_UTIL_GetPlaySessionURL(UBYTE *play_session_url, UBYTE *content_identifier_prefix,
                                                    UBYTE *content_identifier)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_ClearJsonBufferFromOffset
                            (VWS_JSON_Context_t *json, uint32_t old_offset,
                            bool old_firstItem, uint32_t old_depth)
{
    json->offset = old_offset;
    json->firstItem = old_firstItem;
    json->depth = old_depth;
    return VWS_STATUS_OK;
}

UBYTE* VWSS_UTIL_UnescapeString(UBYTE *url, USHORT *length)
{
    return url;
}

uint32_t VWSS_UTIL_GetStringUTCDateTimeInEpochTime(char *date_time)
{
return 0;
}

