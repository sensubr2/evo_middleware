#include <stdbool.h>
#include "system_common.h"
#include "vws_json.h"
#include "vws_mem.h"
#include <string.h>
#include <time.h>
#include <type.h>


#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"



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
   return;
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

SYSTEM_STATUS VWS_JSON_AddBool(VWS_JSON_Context_t *json, bool boolVal)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_AddUint32(VWS_JSON_Context_t *json, uint32_t uint32Val)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_JSON_Add64Bits(VWS_JSON_Context_t *json, xint64_t xint64Val)
{
    return VWS_STATUS_OK;
}

SYSTEM_STATUS VWS_Format_PPS_Duration_To_JSON(VWS_JSON_Context_t *json,
                                              const char *prop_name,
                                              uint32_t duration)
{
    return VWS_STATUS_OK;
}
SYSTEM_STATUS VWS_Format_PPS_TIMEDATE_To_JSON(VWS_JSON_Context_t *json,
                                              const char *prop_name,
                                              uint32_t timeDate)
{
    return VWS_STATUS_OK;
}
SYSTEM_STATUS VWS_Format_DvbString_Property_To_JSON(VWS_JSON_Context_t *json, const char *prop_name, const char *str)
{
    return VWS_STATUS_OK;
}
SYSTEMUTIL_JSON_Item VWSS_UTIL_InitSystemUtilJson(SYSTEMUTIL_CTX_Context *sysutil_ctx, const char *payload)
{
     return VWS_STATUS_OK;
}
SYSTEM_STATUS VWSS_UTIL_GetItemValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                             const char *get_item,
                                             void *destination)
{
    return VWS_STATUS_OK;

}
void VWSS_UTIL_TermSystemUtilJson(SYSTEMUTIL_CTX_Context *sysutil_ctx)
{
}
uint32_t VWSS_UTIL_GetStringUTCDateTimeInEpochTime(char *date_time)
{
return 0;
}



