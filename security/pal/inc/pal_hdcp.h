/*  ================================================================================================
	Copyright © 2016-2016 by Cisco Systems, Inc. All rights reserved
    ================================================================================================
    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              Platform Abstraction Layer [PAL] header file for HDCP 
	============================================================================================= */

#ifndef PAL_HDCP_H
#define PAL_HDCP_H

#include <stdint.h>
#include "pal_common.h" /* for PAL_STATUS */

#ifdef __cplusplus
extern "C"
{
#endif

#define PAL_HDCP_STATE_UNDEFINED           -1	/*This might change after Discussion*/
#define PAL_HDCP_STATE_ENGAGED              0	/*  HDCP is engaged */
#define PAL_HDCP_STATE_NOT_SUPPORTED        1	/*  For MAX version, HDCP is not supported by the device; for current version, 
                                                    HDCP is not supported by the device and/or any connected display */
#define PAL_HDCP_STATE_NOT_ENGAGED          2 	/*  HDCP cannot be engaged */
#define PAL_HDCP_STATE_NO_DIGITAL_OUTPUT	3   /*  Analog output is used */

/*
    Callback routine used to notify about HDCP changes in HDCP version and status.
    The current HDCP version is the version used now between a specific display and STB.
    In case more than one monitor is connected to the STB, the current HDCP version should be the lowest HDCP version
    from both (for example: a STB with both DVI and HDMI outputs or when using a HDMI splitter). */
typedef void PAL_HDCP_Notify (uint32_t current_state, uint32_t current_major_version, uint32_t current_minor_version);

/*===========================================================================*/
/**  @brief PAL_HDCP_RegisterCallback
This routine is called by the Called by DRM Agent to register/Unregister to a callback routine to be used to notify about
HDCP changes in version or status.
The caller should call PAL_HDCP_GetCapabilities to get HDCP capabilities while the notification
should be called only if version/status changes after setting the callback.

@param[in]     p_callback   Callback routine of the type PAL_HDCP_Notify.
                            This will be to notify DRMA when HDCP changes.

@retval #PAL_STATUS_OK   - the request succeeded
@retval #PAL_STATUS_FAIL - the request failed
*/
int32_t PAL_HDCP_RegisterCallback (PAL_HDCP_Notify *p_callback);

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
 *@Note: This will need change after the discussion with DRMA team
 *************************************************************************************************/
void PAL_Notify_HDCP_Status(uint32_t current_state, uint32_t current_major_version, uint32_t current_minor_version);

/*===========================================================================*/
/**  @brief PAL_HDCP_GetCapabilities
This routine is called by the DRM Agent to retrieve the current and maximum HDCP capabilities supported by STB.
The current HDCP version is the version used now between a specific display and STB.
In case more than one monitor is connected to the STB, the current HDCP version
should be the lowest HDCP version from both (for example: a STB with both DVI and HDMI
outputs or when using a HDMI splitter).

@param[out]     p_current_state             The current HDCP state. See HDCP states table for valid values.
@param[out]     p_current_major_version     The major version number of the current HDCP version.
@param[out]     p_current_minor_version     The minor version number of the current HDCP version.
@param[out]     p_max_major_version         The major version number of the maximal HDCP version supported by the STB.
@param[out]     p_max_minor_version         The minor version number of the maximal HDCP version supported by the STB.

@retval #PAL_STATUS_OK   - the request succeeded
@retval #PAL_STATUS_FAIL - the request failed
*/
int32_t PAL_HDCP_GetCapabilities (uint32_t *p_current_state,
                                  uint32_t *p_current_major_version,
                                  uint32_t *p_current_minor_version,
                                  uint32_t *p_max_major_version,
                                  uint32_t *p_max_minor_version);

#ifdef __cplusplus
}
#endif

#endif /* PAL_HDCP_H */
