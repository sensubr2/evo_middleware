#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"

#include "ppm_la_cfg.h"

ULONG CLIENT_GetUserExplicitEventBookingPriority()
{
    return 5;
}

ULONG CLIENT_GetDefaultRecurringBookingPriority()
{
    return 5;
}

STATUS CLIENT_GetDefaultPDLSettings(_out_ void *pdl_settings)
{
    STATUS status = ERROR;

    if (NULL != pdl_settings)
    {
#ifdef CLIENT_DEFAULT_PDL_SETTINGS
        CLIENT_PDL_SETTINGS client_pdl_settings = CLIENT_DEFAULT_PDL_SETTINGS;
#else
        CLIENT_PDL_SETTINGS client_pdl_settings = {2000, 10000, 0, 10, 0};
#endif
        memcpy(pdl_settings, &client_pdl_settings, sizeof(CLIENT_PDL_SETTINGS));
        status = OK;
    }
    return status;
}

STATUS CLIENT_GetDefaultSessionSettings(void* settings)
{
    return OK;
}

BOOLEAN CLIENT_IsXtvSupportReqInCardlessOp(void)
{
    return TRUE;
}

BOOLEAN CLIENT_IsBATServicesSubsetOfOtherNetwork(void)
{
    BOOLEAN ret_value = FALSE;

    return ret_value;
}

CLIENT_IsListPostionUpdateRequireOnBootup(void)
{
    BOOLEAN ret_value = FALSE;

    return ret_value;
}

