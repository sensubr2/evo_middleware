#include <stdio.h>
#include <stdlib.h>
#include "stdint.h"
#include "type.h"
#include "apitype.h"
#include "apicagen.h"
#include "vg_dsam.h"
#include "vgc_dsam.h"
#include "n3t309.h"

void VGDRM_Support_GetActivationObjectHandle(uint32_t *handle)
{
    *handle = handle;
}

VGC_DSAM_STATUS VGC_DSAM_Activation_PerformOperation(uint32_t handle, VGC_DSAM_OPERATION_TYPE operation)
{
	handle = handle;
	operation = operation;
	return VGC_DSAM_STATUS_OK;
}

#ifdef FEATURE_IVG
int iVG_GetUserProfileURI ( char            *app_id_desc,
                            unsigned char *application_permission,
                            unsigned char *uri,
                            int             *property_value_length,
                            unsigned char   *property_value)
{
    if((property_value != NULL) && (property_value_length != NULL))
    {
        strcpy(property_value,"9999999999%N1111111");
        *property_value_length = strlen("9999999999%N1111111");
        return IVG_STATUS_OK;
    }
    return IVG_STATUS_ACTION_FAILED;
}
#endif /*FEATURE_IVG*/

void VGDRM_Support_GetSACStatus(VGDRM_SAC_STATUS_INFO *sgw_sac_info)
{
    sgw_sac_info = sgw_sac_info;
}

