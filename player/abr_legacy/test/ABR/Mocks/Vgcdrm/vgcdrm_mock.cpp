/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include <iostream>
#include <string.h>

#include "AbrCommon.h"

#include "vgc_drm_playready.h"
#include "vgcdrm_mock.h"

#define MOCK_OBJECT_HANDLE_VALUE 42

static VGC_DRM_ClientNotify *pt_vgc_drm_client_notify;
static uint8_t custom_data[128];
static VGC_DRM_HANDLE f_object;
static uint32_t f_statusFlags;

char * mock_get_custom_data(void)
{
    return (char *)custom_data;
}
/**  @brief Init method of the VGC_DRM Interface_Control class.
	This method initializes the VGC_DRM interface of the VGC.
	@retval #VGC_CONTENT_STATUS_OK if the initialization was done successfully, or
	@retval #VGC_CONTENT_STATUS_FAIL if the initialization failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_Init ( void ) {
    LOG_MESSAGE(__FUNCTION__);
    return VGC_DRM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Term method of the VGC_DRM Interface_Control class.
	This method terminates the VGC_DRM interface of the VGC.
*/
void VGC_DRM_PLAYREADY_Term ( void ) {
    LOG_MESSAGE(__FUNCTION__);
}


/*===========================================================================*/
/**  @brief VGC_DRM_PLAYREADY_CreateObject method of the License class.
This method creates a License object.

@param[out] obj_handle - pointer to the license object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_CreateObject(VGC_DRM_HANDLE *obj_handle) {
    LOG_MESSAGE(__FUNCTION__);
    *obj_handle = MOCK_OBJECT_HANDLE_VALUE;
    LOG_MESSAGE(__FUNCTION__ + " set object handle to " + abr::porting::lexical_cast<abr::porting::string>(MOCK_OBJECT_HANDLE_VALUE));
    return VGC_DRM_STATUS_OK;
}

/**  @brief Destroys the specified instance of the PlayReady object.
 * VGC_DRM releases all the resources used by this object.
 * 
 * @param[in] obj_handle - handle of the object to be destroyed.
 * 
 * @retval #VGC_DRM_STATUS_OK if the object was destroyed or
 * @retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
 */
VGC_DRM_STATUS VGC_DRM_PLAYREADY_DestroyObject(VGC_DRM_HANDLE obj_handle) {
    VGC_DRM_STATUS result = VGC_DRM_STATUS_FAIL;
    LOG_MESSAGE(__FUNCTION__);
    if (obj_handle != MOCK_OBJECT_HANDLE_VALUE) {
        LOG_MESSAGE(__FUNCTION__ +  " attempt to destroy invalid handle" );
    } else {
        result = VGC_DRM_STATUS_OK;
    }
    return result;
}

/*===========================================================================*/
/**  @brief VGC_DRM_PLAYREADY_AssignLicenceByIdentifier method of the License class.

@param[in] obj_handle - the license object handle.
@param[in] identifier - contains the license token received via VGC_DRM_License_GetIdentifier.
@param[in] identifier_len - contains the token length.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid token was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_AssignLicenseByIdentifier(VGC_DRM_HANDLE obj_handle, uint8_t *identifier, uint32_t identifier_len) {
    LOG_MESSAGE(__FUNCTION__ + 
                " m_objHandle = " + abr::porting::lexical_cast<abr::porting::string>(obj_handle) + 
                " identifier_len = " +abr::porting::lexical_cast<abr::porting::string>(identifier_len) 
                + " identifier = ");
    for (uint32_t i=0; i<identifier_len; i++)
    {
        LOG_MESSAGE( "[" + abr::porting::lexical_cast<abr::porting::string>( (int)*(identifier+i) ) + "]");
    }

    VGC_DRM_STATUS st = VGC_DRM_STATUS_OK;

    if (MOCK_OBJECT_HANDLE_VALUE != obj_handle) {
        LOG_ERROR(__FUNCTION__ + " ## ERROR ## Received obj_handle " + abr::porting::lexical_cast<abr::porting::string>(obj_handle) + " was expecting " + abr::porting::lexical_cast<abr::porting::string>( MOCK_OBJECT_HANDLE_VALUE ));
        st = VGC_DRM_STATUS_FAIL;
    }

    return VGC_DRM_STATUS_OK;
}

/*===========================================================================*/
/**  @brief VGC_DRM_PLAYREADY_SetProperty method.
This method sets and retrieves PlayReady specific properties from a licence object.

@param[in] obj_handle - license handle for which the sublicense index is to be retrieved
@param[in] header
@param[in] header_len
@param[in] key_id
@param[in] key_id_len

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_SetProperty(VGC_DRM_HANDLE obj_handle, const uint8_t * header, uint32_t header_len, const uint8_t * key_id, uint32_t key_id_len)
{
    LOG_MESSAGE(__FUNCTION__);
    VGC_DRM_STATUS st = VGC_DRM_STATUS_OK;

    if (MOCK_OBJECT_HANDLE_VALUE != obj_handle) {
        LOG_ERROR(__FUNCTION__ + " ## ERROR ## Received obj_handle " + abr::porting::lexical_cast<abr::porting::string>(obj_handle) + " was expecting " + abr::porting::lexical_cast<abr::porting::string>( MOCK_OBJECT_HANDLE_VALUE ));
        st = VGC_DRM_STATUS_FAIL;
    }

    return st;
}

/*===========================================================================*/
/**  @brief VGC_DRM_License_PRSetProperty method of the License class.
This method sets and retrieves PlayReady specific properties from a licence object.

@param[in] obj_handle - license handle for which the sublicense index is to be retrieved
@param[in] property
@param[out] value
@param[in/out] len

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_GetProperty (VGC_DRM_HANDLE obj_handle, VGC_DRM_PR_GET_PROPERTY property, uint8_t * value, uint32_t *len)
{
    LOG_MESSAGE(__FUNCTION__);

    VGC_DRM_STATUS st = VGC_DRM_STATUS_OK;

    if (MOCK_OBJECT_HANDLE_VALUE != obj_handle) {
        LOG_ERROR(__FUNCTION__ + " ## ERROR ## Received obj_handle " + abr::porting::lexical_cast<abr::porting::string>(obj_handle) + " was expecting " + abr::porting::lexical_cast<abr::porting::string>( MOCK_OBJECT_HANDLE_VALUE ));
        st = VGC_DRM_STATUS_FAIL;
    }
    else if (property == DRM_PR_CGP_DECRYPTORSETUP)
    {
        value[0] = 's';
        value[1] = 'u';
        value[2] = 'c';
        value[3] = 'c';
        value[4] = 'e';
        value[5] = 's';
        value[6] = 's';
        value[7] = '\0';

        *len = 8;
    }
    else
    {
        st = VGC_DRM_STATUS_INVALID_REQUEST;
    }

    return st;
}

/*===========================================================================*/
/**  @brief This method retrieves the Status property of the License object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_LICENSE_STATUS for possible values
@param[out] reserved - pointer to the "uint32_t" variable that receives the reserved value.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_GetStatus ( VGC_DRM_HANDLE obj_handle, uint32_t *status_flags, uint32_t *reserved )
{
    LOG_MESSAGE(__FUNCTION__);

    VGC_DRM_STATUS st = VGC_DRM_STATUS_OK;

    *status_flags = f_statusFlags;

    if (MOCK_OBJECT_HANDLE_VALUE != obj_handle) {
        LOG_ERROR(__FUNCTION__ + " ## ERROR ## Received obj_handle " + abr::porting::lexical_cast<abr::porting::string>(obj_handle) + " was expecting " + abr::porting::lexical_cast<abr::porting::string>( MOCK_OBJECT_HANDLE_VALUE ));
        st = VGC_DRM_STATUS_FAIL;
    }

    return st;
}

/*===========================================================================*/
/**  @brief Prepare method of the License class.
This method causes VGC DRM to process the license. This is done according to the
operation set via VGC_DRM_License_SetOperation. This call is non-blocking and the
processing is performed asynchronously. When processing is finished, VGC DRM will
call the object notification routine set via VGC_DRM_SetObjectClientNotify.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_Prepare ( VGC_DRM_HANDLE obj_handle )
{
    LOG_MESSAGE(__FUNCTION__);

    VGC_DRM_STATUS st = VGC_DRM_STATUS_OK;

    if (MOCK_OBJECT_HANDLE_VALUE != obj_handle) {
        LOG_ERROR(__FUNCTION__ + " ## ERROR ## Received obj_handle " + abr::porting::lexical_cast<abr::porting::string>(obj_handle) + " was expecting " + abr::porting::lexical_cast<abr::porting::string>( MOCK_OBJECT_HANDLE_VALUE ));
        st = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
    }

    return st;
}

/*===========================================================================*/
/**  @brief VGC_DRM_PLAYREADY_SetCustomData method of the License class.
This method causes VGC DRM to set custom data.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] custom_data_in - custom data to set.
@param[in] custom_data_len - length in bytes of the custom data.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_PLAYREADY_SetCustomData(VGC_DRM_HANDLE obj_handle, const uint8_t *custom_data_in, uint32_t custom_data_len)
{
    LOG_MESSAGE(__FUNCTION__);

    VGC_DRM_STATUS st = VGC_DRM_STATUS_OK;

    if (MOCK_OBJECT_HANDLE_VALUE != obj_handle) {
        LOG_ERROR(__FUNCTION__ + " ## ERROR ## Received obj_handle " + abr::porting::lexical_cast<abr::porting::string>(obj_handle) + " was expecting " + abr::porting::lexical_cast<abr::porting::string>( MOCK_OBJECT_HANDLE_VALUE ));
        st = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
    } else {
        memset(custom_data, 0, sizeof(custom_data));
        memcpy(custom_data, custom_data_in, custom_data_len);
    }

    return st;
}

/*===========================================================================*/
/**  Mock for VGC_DRM_SetObjectClientNotify method

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_DRM_ClientNotify function; a NULL pointer removes the notification function.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_NOT_SUPPORTED if requested object type does not support client notifications, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_SetObjectClientNotify (VGC_DRM_HANDLE obj_handle, VGC_DRM_ClientNotify *pNotify) {
    LOG_MESSAGE(__FUNCTION__);

    VGC_DRM_STATUS st = VGC_DRM_STATUS_OK;

    if (MOCK_OBJECT_HANDLE_VALUE != obj_handle) {
        LOG_ERROR(__FUNCTION__ + " ## ERROR ## Received obj_handle " + abr::porting::lexical_cast<abr::porting::string>(obj_handle) + " was expecting " + abr::porting::lexical_cast<abr::porting::string>( MOCK_OBJECT_HANDLE_VALUE ));
        st = VGC_DRM_STATUS_OBJECT_NOT_FOUND;
    } else {
        pt_vgc_drm_client_notify = pNotify;
        f_object = obj_handle;
    }

    return st;
}

void changeStatus(uint32_t newFlags, bool notify) {
    f_statusFlags = newFlags;
    if (notify) {
        LOG_MESSAGE(__FUNCTION__ + " *** Notify status change on handle " + abr::porting::lexical_cast<abr::porting::string>( f_object ) ) ;
        pt_vgc_drm_client_notify(f_object);
    }
}

void resetStatus() {
    f_statusFlags = 0;
}

