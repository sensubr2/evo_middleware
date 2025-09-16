#include "CppUTestExt/MockSupport.h"
typedef unsigned short USHORT;
typedef unsigned char UBYTE;
typedef unsigned long long ULONG;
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


SYSTEMUTIL_JSON_Item SYSTEMUTIL_JSON_Object_GetItem(const SYSTEMUTIL_JSON_Item object,
                                                    const char * name)
{
    if ((object != (SYSTEMUTIL_JSON_Item)0x12345678) || (strcmp(name, "drmProperties") != 0))
    {
        return (NULL);
    }
    return (SYSTEMUTIL_JSON_Item)(0xaabbccdd);
}


