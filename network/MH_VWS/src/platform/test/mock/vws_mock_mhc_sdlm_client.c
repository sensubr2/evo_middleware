#include "apisdlm.h"
#include "vws_mock_internal.h"
#include "apitype.h"
#include "ucos.h"

SDLM_API_STATUS SDLM_API_Get_Package_Info(int appIndex,_out_ SDLM_PACKAGE_INFO *sdlmAppInfo)
{
    return SDLM_API_STATUS_OK;
}

SDLM_API_STATUS SDLM_API_Get_Package_Count(int *count)
{
    if (count)
    {
        *count = 1;
    }
    return SDLM_API_STATUS_OK;
}

