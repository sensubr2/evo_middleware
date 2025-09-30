/* System include */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/errno.h>
#include <unistd.h>
#include "pal_common.h"
#include "pal_system.h"

extern int32_t Verifier_Server_GetDeviceModelIdentifier(uint32_t *p_model_id);

int32_t PAL_SYSTEM_GetVersion (char *p_version )
{
    return PAL_STATUS_OK;

}

int32_t PAL_SYSTEM_GetDeviceModelIdentifier(uint32_t *p_model_id)
{
    int32_t pal_status = PAL_STATUS_OK;
    if(p_model_id != NULL)
    {
        pal_status = Verifier_Server_GetDeviceModelIdentifier(p_model_id);
        if(pal_status != PAL_STATUS_OK)
        {
            pal_status = PAL_STATUS_FAIL;
        }
    }
    else
    {
        pal_status =PAL_STATUS_INVALID_PARAMETER;
    }
    return pal_status;
}

