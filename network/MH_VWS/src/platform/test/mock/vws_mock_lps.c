#include "vws_mock_internal.h"
#include "type.h"
#include "device.h"

#include "apitype.h"
#include "ucos.h"
#include "vws_test_util.h"

static STATUS f_LPS_API_UTIL_GetLocatorFromCU_status = OK;
static LOCATOR *f_LPS_API_UTIL_GetLocatorFromCU_locator =NULL;

void Mock_Set_LPS_Return_Value(VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_VALUE api, void* value)
{
    switch(api)
    {
        case VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_STATUS:
            f_LPS_API_UTIL_GetLocatorFromCU_status = *((SYSTEM_STATUS*)value);
            break;
        case VWS_MOCK_LPS_API_UTIL_GETLOCATORFROMCU_LOCATOR:
            f_LPS_API_UTIL_GetLocatorFromCU_locator = (LOCATOR*)value;
            break;
    }
}

STATUS LPS_API_UTIL_GetLocatorFromCU(UBYTE * content_identifier, LOCATOR * loc)
{
    if(loc && f_LPS_API_UTIL_GetLocatorFromCU_locator)
    {
        *loc=*f_LPS_API_UTIL_GetLocatorFromCU_locator;
    }
    return f_LPS_API_UTIL_GetLocatorFromCU_status;
}


