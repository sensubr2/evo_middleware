/*  ================================================================================================
    Copyright © 2014-2017 by Cisco Systems, Inc. All rights reserved
    ================================================================================================
    Product Name:       Videoguard DRM
    Component Name:     DRM Agent

    @brief              Platform Abstraction Layer [PAL] header file for system information (e.g. -
                        getting system version)
    ============================================================================================= */

#ifndef PAL_SYSTEM_H
#define PAL_SYSTEM_H

/**
* @mainpage external interface
*
* @version 1.0.1
* @file pal_system.h 
* @brief 
*
* This file contains the definitions and function implemented by platform owners for the usage of the VideoGuard DRM Client 
* for getting system information
*/

/** @addtogroup PAL_SYSTEM_GetVersion INTERFACE CONTROL CLASS  
*@{
*/
#ifdef __cplusplus
extern "C"
{
#endif

/**  @brief max length of the system version string, including the null termination */
#define PAL_SYSTEM_VERSION_MAX_LEN 50

/*===========================================================================*/
/**  @brief   This routine is called by the DRM Agent to retrieve the OS version
    Thread-safe:   DRM Agent may call this routine from multiple threads

    @param[out] p_version - ASCIIZ string that represents the software version of the image containing the VGDRM Client. 
    The version string should be unique to a version of the software image.
    String length (including the NULL) should not exceed PAL_SYSTEM_VERSION_MAX_LEN

    If the set application name contains the characters '/' or '-', which are used as separators
    in the headend, they will be replaced with '_' 
                    
    @retval #PAL_STATUS_OK   - the request succeeded
    @retval #PAL_STATUS_FAIL - the request failed 
*/
int32_t PAL_SYSTEM_GetVersion (char *p_version );

/*===========================================================================*/
/**  @brief   This routine is called by the DRM Agent to retrieve the device model id

    @param[out] p_ model_id - contains four bytes of device model ID. 
    For Cisco CA serialized devices, this parameter will be structured from the device manufacturer ID, 
    the device model type and the device hardware type. Those values are serialized in the factory. 
    For non-Cisco devices, this parameter will be a unique value per device model. This value must be informed to End-to-End architect
                    
    @retval #PAL_STATUS_OK   - the request succeeded
    @retval #PAL_STATUS_FAIL - the request failed 
*/
int32_t PAL_SYSTEM_GetDeviceModelIdentifier (uint32_t *p_model_id);

#ifdef __cplusplus
}
#endif
/** @}
* End of PAL_TIME_InterfaceControl group belonging
**/
#endif

