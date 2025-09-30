#include "cloud_sync_mock_internal.h"

#include "apihdtv.h"
#include "apidlddg.h"

#include "ucos.h"
#include "vwss_api_types.h"

SYSTEM_STATUS VWSS_UTIL_GetDeviceId( UBYTE* device_id )
{
    if(device_id != NULL)
    {
        strcpy(device_id,"12345678");
    }
    return VWSS_API_STATUS_OK;
}

