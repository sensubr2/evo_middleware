#include "CppUTestExt/MockSupport.h"
typedef unsigned short USHORT;
typedef unsigned long long ULONG;
typedef unsigned char UBYTE;
typedef bool BOOLEAN;

extern "C"
{
#include "systemutil_json.h"
#include "systemutil_ctx.h"
#include "vwss_api_types.h"
#include "vwss_sp_common.h"
#include "vws_json.h"
#include "vwss_sp_util.h"
}

const char *blob = "contentType=DVOD&AssetId=c859b59c-4618-4571-a592-55859c931f88&AuthToken=AAAAQAAAAL0AAABgAAAAGgAAAGEAAAACAAIAAABjAAAACACwJSkAsM3pAAAAcAAAAJMCAQAAAAaMHfoIMScukvOgNyZku4aK9aoBD5MOb44wWIUgP09OS8UET0fUK/XYM4esZTYBS7AyuKOI1ZGLzUAu++GgHFYw9fm4uQltvGR6ruMvY1AdNm+Cby9J3Si63cBVJ560ALbBQ8Z+a1DtJ+shxj/lTWC/Gjj6JMvuuZAKYncTFnUNlQBpvno+z7kyLjKlURk=";

SYSTEMUTIL_JSON_Item VWSS_UTIL_InitSystemUtilJson(
                                SYSTEMUTIL_CTX_Context         *sysutil_ctx,
                                const char                     *payload)
{
    return (SYSTEMUTIL_JSON_Item)(0x12345678);
}

SYSTEM_STATUS VWSS_UTIL_GetStringValueFromJSON(SYSTEMUTIL_JSON_Item json_payload,
                                               const char *get_item,
                                               char *destination,
                                               size_t dest_size)
{
    if ((json_payload != (SYSTEMUTIL_JSON_Item)0xaabbccdd) || (strcmp(get_item, "blob") != 0) ||
        (dest_size != VWS_TEMP_STRING_LENGTH_2048B))
    {
        return (VWSS_API_STATUS_ERROR);
    }
    else
    {
       memcpy(destination, blob, strlen(blob));
    }
    return (VWSS_API_STATUS_OK);
}
