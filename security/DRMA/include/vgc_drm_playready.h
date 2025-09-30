/*
	Copyright © 2014-2018 by Cisco Systems, Inc. All rights reserved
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
* @mainpage VGC CONTENT API - VideoGuard DRM API
*
*
* @author Michael Burns
* @date 30/12/2012
* @version 1.0.0
*
*
* @file vgc_drm_playready.h

* @brief VideoGuard DRM Client API

*
* This file contains the definitions and functions of the VideoGuard DRM Client
*
*/
#include <stdint.h>
#include "vgc_drm.h"
#include "vgc_common.h"
#include "vgc_drm_status.h"
#include "vgc_drm.h"
#include "vgc_in.h"

/**
* @addtogroup VGC_PLAYREADY_DECLARATION VGC DRM Definitions
* @{
**/
/** @addtogroup VGC_DRM_PLAYREADY_TDEFS  Type Definitions
*  @{
*/

/** @brief VGC DRM PLAYREADY content properties */
typedef enum eVGC_DRM_PR_GET_PROPERTY 
{
	DRM_PR_CGP_DECRYPTORSETUP = 5 /*this value matches the playready value CGP_DECRYPTORSETUP */
} VGC_DRM_PR_GET_PROPERTY;
	
/** @}
* End of  VGC_DRM_PLAYREADY_TDEFS group belonging
*/


/** @}
* End of VGC_DRM_PLAYREADY_DECLARATION group belonging
**/

/** @addtogroup VGC_DRM_PLAYREADY_FUNCTIONS Functions
*@{
*/

#ifdef __cplusplus
extern "C" 
{
#endif

/*****************************************************************************\
Functions prototypes
The following functions divided into logical groups represented by classes.
\*****************************************************************************/


/** @addtogroup VGC_PLAYREADY_InterfaceControl InterfaceControl Class
*@{
*/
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

/*===========================================================================*/
/**  @brief Creates an instance of the PlayReady object and returns its handle to the client.
VGC allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_CreateObject (OUT VGC_DRM_HANDLE *obj_handle);

/*===========================================================================*/
/**  @brief Destroys the specified instance of the PlayReady object.
VGC_DRM releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_DRM_STATUS_OK if the object was destroyed or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_DestroyObject (VGC_DRM_HANDLE obj_handle);

/*===========================================================================*/
/**  @brief AssignLicenseByIdentifier method of the PlayReady class
This method sets the license identifier property for the PlayReady object.  
This method is synchronous.

@param[in] obj_handle - handle of the PlayReady object to which the license identifier has to be set.
@param[in] lic_identifier - license identifier of the license that this content object has to be linked with.
@param[in] len - length of the license identifier

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_AssignLicenseByIdentifier (VGC_DRM_HANDLE 			obj_handle, 
                                                            IN_ARRAY const uint8_t 	*lic_identifier, 
                                                            IN uint32_t 			len);

/*===========================================================================*/
/**  @brief SetProperty method of the PlayReady class.
This method sets a PlayReady content property. This method is synchronous.
The KID is set for live streaming with key rotation, in which case the header is
the PlayReady object from the stream and contains the embedded license store.

@param[in] obj_handle - handle of the PlayReady object.
@param[in] header     – the content header.
@param[in] header_len – the length of the content header in bytes.
@param[in] key_id     – the key identifier [KID]. Optional. Set to NULL if not supplied
@param[in] key_id_len - length of the key identifier in bytes. 

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_SetProperty (VGC_DRM_HANDLE 			obj_handle,
                                              IN_ARRAY const uint8_t 	*header, 
											  IN uint32_t 				header_len,
											  IN_ARRAY const uint8_t 	*key_id, 
											  IN uint32_t 				key_id_len);

/*===========================================================================*/
/**  @brief GetProperty method of the PlayReady class.
This method gets a PlayReady content property. This method is synchronous.
Currently only supports getting the PlayReady DRM_CGP_DECRYPTORSETUP property.
The value returned is encoded by PlayReady

@param[in] obj_handle - handle of the PlayReady object.
@param[in] property   – the property type. See \ref VGC_DRM_PR_GET_PROPERTY for possible values 
@param[out] value – the property value as a byte-array.
@param[in/out] len - length of the property in bytes. if length is to small the required length is returned.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the len is to small
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_GetProperty (VGC_DRM_HANDLE 				obj_handle, 
                                              IN VGC_DRM_PR_GET_PROPERTY 	property, 
                                              OUT_ARRAY uint8_t 			*value, 
                                              IN_OUT uint32_t 				*len);

/*===========================================================================*/
/**  @brief Prepare method of the PlayReady class.
This method causes VGC to prepare for playback including acquiring license from server if required.
This method is asynchronous and upon completion will notify the client via callback

@param[in] obj_handle - handle of the PlayReady object which is to be prepared.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_Prepare (VGC_DRM_HANDLE obj_handle);

/*===========================================================================*/
/**  @brief This method retrieves the Status property of the PlayReady class.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_STATUS for possible values
@param[out] reserved - pointer to the "uint32_t" variable that receives the reserved value.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_GetStatus (VGC_DRM_HANDLE obj_handle, OUT VGC_DRM_STATUS *status_flags, OUT uint32_t *reserved);

/*===========================================================================*/
/**  @brief This method sets the custom data for playready.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] custom_data - pointer to the custom data we wish to set.
@param[in] custom_data_len - length of the buffer containing the custom data.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_SetCustomData (VGC_DRM_HANDLE obj_handle, const uint8_t *custom_data, uint32_t custom_data_len);
#ifdef __cplusplus
}
#endif

/** @}
* End of VGC_DRM_PLAYREADY_FUNCTIONS group belonging
**/

#endif
