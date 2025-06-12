/*
Copyright (c) NDS Limited 2011

  P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef VGC_DRM_PLAYREADY_H_
#define VGC_DRM_PLAYREADY_H_

/**
* @mainpage VGC DRM API - VideoGuard DRM API
*
*
* @author Moti Glick
* @date 20/01/2011
* @version 1.0.0
*
*
* @file vgc_drm.h

* @brief VideoGuard DRM Client API

*
* This file contains the definitions and functions of the VideoGuard DRM Client
*
*/
#include "vgc_drm.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**  @brief Init method of the VGC_DRM Interface_Control class.
	This method initializes the VGC_DRM interface of the VGC.
	@retval #VGC_CONTENT_STATUS_OK if the initialization was done successfully, or
	@retval #VGC_CONTENT_STATUS_FAIL if the initialization failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_Init ( void );

/*===========================================================================*/
/**  @brief Term method of the VGC_DRM Interface_Control class.
	This method terminates the VGC_DRM interface of the VGC.	
*/
void VGC_DRM_PLAYREADY_Term ( void );

VGC_DRM_STATUS VGC_DRM_PLAYREADY_CreateObject(VGC_DRM_HANDLE *m_objHandle);
VGC_DRM_STATUS VGC_DRM_PLAYREADY_DestroyObject(VGC_DRM_HANDLE m_objHandle);
VGC_DRM_STATUS VGC_DRM_PLAYREADY_AssignLicenseByIdentifier(VGC_DRM_HANDLE m_objHandle, uint8_t *identifier, uint32_t identifier_len);
VGC_DRM_STATUS VGC_DRM_PLAYREADY_SetCustomData(VGC_DRM_HANDLE obj_handle, const uint8_t *custom_data, uint32_t custom_data_len);
VGC_DRM_STATUS VGC_DRM_PLAYREADY_SetProperty(VGC_DRM_HANDLE obj_handle, const uint8_t * header, uint32_t header_len, const uint8_t * key_id, uint32_t key_id_len);
VGC_DRM_STATUS VGC_DRM_PLAYREADY_GetProperty (VGC_DRM_HANDLE obj_handle, VGC_DRM_PR_GET_PROPERTY property, uint8_t * value, uint32_t *len);
VGC_DRM_STATUS VGC_DRM_PLAYREADY_GetStatus ( VGC_DRM_HANDLE obj_handle, uint32_t *status_flags, uint32_t *reserved );
VGC_DRM_STATUS VGC_DRM_PLAYREADY_Prepare ( VGC_DRM_HANDLE obj_handle );

#ifdef __cplusplus
}
#endif


#endif

