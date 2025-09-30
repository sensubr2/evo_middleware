/* System include */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/errno.h>
#include <unistd.h>

/* General include */
#include "type.h"
#include "xtvtypes.h"


/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdinvram.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdiusrio.h"
#include "hdisys.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "pal_hdcp.h"

PAL_HDCP_Notify *f_hdcp_notify_func = NULL;

uint32_t f_current_state = PAL_HDCP_STATE_UNDEFINED;
uint32_t f_current_major_version = 0;
uint32_t f_current_minor_version = 0;

/**************************************************************************************************
  @brief PAL_HDCP_RegisterCallback
This routine is called by the Called by DRM Agent to register/Unregister to a callback routine to be used to notify about
HDCP changes in version or status.
The caller should call PAL_HDCP_GetCapabilities to get HDCP capabilities while the notification
should be called only if version/status changes after setting the callback.

@param[in]     p_callback   Callback routine of the type PAL_HDCP_Notify.
                            This will be to notify DRMA when HDCP changes.

@retval #PAL_STATUS_OK   - the request succeeded
@retval #PAL_STATUS_FAIL - the request failed
*************************************************************************************************/
int32_t PAL_HDCP_RegisterCallback (PAL_HDCP_Notify *p_callback)
{
    int status = PAL_STATUS_FAIL;

    if(NULL != p_callback)
    {
        f_hdcp_notify_func = p_callback;
        if(f_current_state != PAL_HDCP_STATE_UNDEFINED)
        {
            f_hdcp_notify_func(f_current_state, f_current_major_version, f_current_minor_version);
        }
        status = PAL_STATUS_OK;
    }
    return (status);
}

/**************************************************************************************************
 *
 *  Function Name : PAL_Notify_HDCP_Status
 *  Description   : This routine is called from the client thread in MW process to update and notify
 *                  the  about HDCP changes in version or status.
 *
 *  @param[in]     current_state             The current HDCP state. See HDCP states table for valid values.
 *  @param[in]     current_major_version     The major version number of the current HDCP version.
 *  @param[in]     current_minor_version     The minor version number of the current HDCP version.
 *
 *  Returns       : void
 *
 *************************************************************************************************/
void PAL_Notify_HDCP_Status(uint32_t current_state, uint32_t current_major_version, uint32_t current_minor_version)
{
    if ( current_state != f_current_state || current_major_version !=f_current_major_version || current_minor_version != f_current_minor_version )
    {
        f_current_state = current_state;
        f_current_major_version = current_major_version;
        f_current_minor_version = current_minor_version;
        if((NULL != f_hdcp_notify_func) && (f_current_state != PAL_HDCP_STATE_UNDEFINED))
        {
            f_hdcp_notify_func(f_current_state, f_current_major_version, f_current_minor_version);
        }
    }
}

/**************************************************************************************************
*  Function Name :  PAL_HDCP_GetCapabilities
*  This routine is called by the DRM Agent to retrieve the current and maximum HDCP capabilities supported by STB.
*  The current HDCP version is the version used now between a specific display and STB.
*  In case more than one monitor is connected to the STB, the current HDCP version
*  should be the lowest HDCP version from both (for example: a STB with both DVI and HDMI
*  outputs or when using a HDMI splitter).Currently stub is added.
*
*  @param[out]     p_current_state             The current HDCP state. See HDCP states table for valid values.
*  @param[out]     p_current_major_version     The major version number of the current HDCP version.
*  @param[out]     p_current_minor_version     The minor version number of the current HDCP version.
*  @param[out]     p_max_major_version         The major version number of the maximal HDCP version supported by the STB.
*  @param[out]     p_max_minor_version         The minor version number of the maximal HDCP version supported by the STB.
*
*  @retval #PAL_STATUS_OK   - the request succeeded
*  @retval #PAL_STATUS_FAIL - the request failed
*************************************************************************************************/

int32_t PAL_HDCP_GetCapabilities (uint32_t *p_current_state, uint32_t *p_current_major_version,
                                                uint32_t *p_current_minor_version,
                                                uint32_t *p_max_major_version, uint32_t *p_max_minor_version)
{
    STATUS status = NOT_OK;
    DEVICE_CAPABILITY hdmi_device_capability = {0};

    *p_current_state = f_current_state;
    *p_current_major_version = f_current_major_version;
    *p_current_minor_version = f_current_minor_version;
     status = APIGetDeviceCapability((HDI_DEVICE_NAME)DEVICE_HDMI,0,&hdmi_device_capability);
     if(status == OK)
     {
        *p_max_major_version = hdmi_device_capability.device_info.hdmi_info.hdcp_version_major;
        *p_max_minor_version = hdmi_device_capability.device_info.hdmi_info.hdcp_version_minor;
     }
     else
     {
        *p_max_major_version = f_current_major_version;
        *p_max_minor_version = f_current_minor_version;
     }
    return PAL_STATUS_OK;
}

