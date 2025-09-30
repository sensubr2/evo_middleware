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

#ifndef VGC_DRM_CONTENT_H_
#define VGC_DRM_CONTENT_H_

/**
* @mainpage VGC CONTENT API - VideoGuard DRM API
*
*
* @author Moti Glick
* @date 25/12/2011
* @version 1.0.0
*
*
* @file vgc_content.h

* @brief VideoGuard DRM Client API

*
* This file contains the definitions and functions of the VideoGuard DRM Client
*
*/
#include "systemtime.h"
#include "system_common.h"
#include "vgc_drm.h"
#include "vgc_common.h"
#include "vgc_drm_status.h"
#include "vgc_drm.h"
#include "vgc_in.h"

/**
* @addtogroup VGC_CONTENT_DECLARATION VGC DRM Definitions
* @{
**/
/** @addtogroup VGC_DRM_CONTENT_TDEFS  Type Definitions
*  @{
*/

/**
* @add to group VGC_DRM_CONTENT_OPERATION values
* @{
*/
#define VGC_DRM_CONTENT_OPERATION_INTERNAL			0x0		/*!< @brief the operation used by this content object is set by DRM according to its internal logic*/
#define VGC_DRM_CONTENT_OPERATION_DECRYPT 			0x1 	/*!< @brief this content object is used for decrypting chunks */
#define VGC_DRM_CONTENT_OPERATION_ENCRYPT	 		0x2		/*!< @brief this content object is used for encrypting chunks*/

/** @}
* End of VGC_DRM_CONTENT_OPERATION group belonging
*/

/** @brief VGC DRM CONTENT drivers parameters */
typedef struct  
{
	uint8_t	inplace_supported;		/*!< @brief Do drivers support in-place operation?  Possible values for this 
											variable are either #VGC_YES or #VGC_NO 
									*/
	uint32_t data_size_min;			/*!< @brief Crypto drivers minimum data chunk size */
	uint32_t data_size_max; 		/*!< @brief Crypto drivers maximum data chunk size */
	uint32_t data_size_granularity; /*!< @brief Crypto drivers data chunk granularity*/
	uint32_t alignment;				/*!< @brief Crypto drivers alignment restrictions */
}VGC_DRM_CONTENT_DRIVERS_PARAMS;

/** @brief VGC DRM CONTENT operation parameters */
typedef struct  
{
	uint8_t	num_op_required;				/*!< @brief The number of cryptographic operations required for this 
													content.  Possible values for this variable are 0, 1 or 2. 
													If the value is 0, then no encryption/decryption will be done
													on the content. 
													If more than one crypto operation will be done on the content, 
													an additional buffer will be needed for processing the content
													in the API VGC_DRM_CONTENT_ProcessChunk.  If in-place is being 
													used, the additional pointer still must be passed to 
													VGC_DRM_CONTENT_ProcessChunk, but it can be an identical pointer
													to src and dest.
											*/
	uint32_t required_params;				/*!< @brief bitmask of the required parameters DRM need in order to perform 
													chunk processing. see ref \VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK
													for possible values
											*/
	uint8_t license_info_type;						/*!< @brief The type of the license info. See \ref 
													VGC_DRM_CONTENT_LIC_INFO_TYPE for possible values.
											*/
	uint8_t iv_length;						/*!< @brief length of the IV required for the crypto operation. should be used only 
													if IV required flag is on in required_params. 
											*/
	uint8_t padding_enabled;				/*!< @brief May the encryption algorithm add padding? Possible values for this 
													variable are either #VGC_YES or #VGC_NO.
													If the value is VGC_NO, then in the callback of VGC_DRM_CONTENT_OperationNotify, the dest_length
													parameter must be equivalent to the length parameter passed in the call to VGC_DRM_CONTENT_ProcessChunk 
											*/
}VGC_DRM_CONTENT_OPERATION_PARAMS;

/** @brief VGC DRM CONTENT chunks parameters */
typedef struct  
{
	uint32_t version;						/*!< @brief version of this struct*/
	uint32_t valid_mask;					/*!< @brief mask of valid parameters in this struct. see \ref VGC_DRM_CONTENT_VALID_CHUNK_PARAMS*/
	void*	 src_device_instance;			/*!< @brief CDI device instance of the src buffer that will be used in call to VGC_DRM_CONTENT_ProcessChunk. */
	void*	 intermediate_device_instance;	/*!< @brief CDI device instance of the intermediate buffer that will be used in call to VGC_DRM_CONTENT_ProcessChunk. */
	void*	 dest_device_instance;			/*!< @brief CDI device instance of the dest buffer that will be used in call to VGC_DRM_CONTENT_ProcessChunk. */
	uint32_t chunk_flags;					/*!< @brief flags indicating the content and usage of this part within an ABR chunk. See \ref VGC_DRM_CONTENT_CHUNK_FLAG */
	uint8_t  polarity;						/*!< @brief polarity of this chunk. see \ref VGC_DRM_CONTENT_CHUNK_POLARITY*/
	uint32_t dtcp_flags;					/*!< @brief flags indicating the content and usage of this part in DTCP streaming. See \ref VGC_DRM_CONTENT_DTCP_FLAG */
}VGC_DRM_CONTENT_CHUNKS_PARAMS;

/** @}
* End of  VGC_DRM_CONTENT_TDEFS group belonging
*/

/**
* @addtogroup VGC_DRM_CONTENT_VALID_CHUNK_PARAMS bit mask declarations
* @{
*/
/*the following definitions are bitmap*/
#define VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_SRC_DI			0x00000001U  /*!< @brief device instance for src buffer is valid */
#define VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_INTERMEDIATE_DI	0x00000002U  /*!< @brief device instance for interm buffer is valid */
#define VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_DEST_DI			0x00000004U  /*!< @brief device instance for dest buffer is valid */
#define VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_POLARITY			0x00000008U  /*!< @brief polarity parameter is valid and should be used */
#define VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_FLAGS			0x00000010U  /*!< @brief chunk flags parameter is valid and should be used */

#define VGC_DRM_CONTENT_VALID_CHUNK_PARAMS_ONE_TIME_SET		0x80000000U  /*!< @brief the parameters set in this call should be used only when 
																					 processing the coming chunk */
/** @}
* End of VGC_DRM_CONTENT_VALID_CHUNK_PARAMS group belonging
*/

/**
* @addtogroup VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK bit mask declarations
* @{
*/
/*the folowing definitions are bitmap*/
#define VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_NONE				0x00000000U  /*!< @brief no parameter is needed for chunk processing */
#define VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_POLARITY			0x00000001U  /*!< @brief chunk polarity must be supplied for chunk processing */
#define VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_FLAGS				0x00000002U  /*!< @brief chunk flags (see ref \VGC_DRM_CONTENT_CHUNK_FLAG) must 
																						be supplied for chunk processing */
#define VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_IV				0x00000004U  /*!< @brief Initial vector must be supplied for chunk processing */
#define VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK_LIC_INFO			0x00000008U  /*!< @brief licesne info (for exact type see value of license_info_type) 
																						must be supplied for chunk processing */
/** @}
* End of VGC_DRM_CONTENT_CHUNK_REQ_PARAMS_MASK group belonging
*/

/**
* @addtogroup VGC_DRM_CONTENT_OPERATION_STATUS values
* @{
*/

#define VGC_DRM_CONTENT_OPERATION_STATUS_OK						0x0UL			/*!< @brief chunk processed Success status*/
#define VGC_DRM_CONTENT_OPERATION_STATUS_FAILED					0x1UL			/*!< @brief chunk processed failure status*/
#define VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO				0x80000000UL	/*!< @brief new license info is available*/
#define VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE			0x40000000UL	/*!< @brief new license body is available*/
#define VGC_DRM_CONTENT_OPERATION_STATUS_OK_NEW_INFO			(VGC_DRM_CONTENT_OPERATION_STATUS_OK | VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO)			/*!< @brief chunk processed Success status and new license info is available*/
#define VGC_DRM_CONTENT_OPERATION_STATUS_FAILED_NEW_INFO        (VGC_DRM_CONTENT_OPERATION_STATUS_FAILED | VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO)		/*!< @brief operation failed, but new license info is available */
#define VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR				0x4UL			/*!< @brief operation failed as the license status_flags indicate an authentication error */ 
#define VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR_NEW_INFO	(VGC_DRM_CONTENT_OPERATION_STATUS_AUTH_ERROR | VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO)	/*!< @brief failed as the license status_flags indicate an authentication error
																																							but new license info is available*/ 
#define VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR			0x8UL			/*!< @brief ProcessChunk operation failed due to a device error*/
#define VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR_NEW_INFO	(VGC_DRM_CONTENT_OPERATION_STATUS_DEVICE_ERROR | VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO)	/*!< @brief ProcessChunk operation failed due to a device error
																																							but new license info is available*/

/** @}
* End of VGC_DRM_CONTENT_OPERATION_STATUS group belonging
*/

/**
* @addtogroup VGC_DRM_CONTENT_OPERATION_ID values
* @{
*/

#define VGC_DRM_CONTENT_OPERATION_ID_PREPARE 		0x1		/*!< @brief Prepare operation*/
#define VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK	0x2		/*!< @brief ProcessChunk operation*/
#define VGC_DRM_CONTENT_OPERATION_ID_FREE 			0x3		/*!< @brief Free operation*/
/** @}
* End of VGC_DRM_CONTENT_OPERATION_ID group belonging
*/

/**
* @addtogroup VGC_DRM_CONTENT_LIC_INFO_TYPE values - updated list, not new!
* @{
*/

#define VGC_DRM_CONTENT_LIC_INFO_TYPE_NONE		 		0x00		/*!< @brief No info is needed or supplied*/
#define VGC_DRM_CONTENT_LIC_INFO_TYPE_SUB_LICENSE 		0x01		/*!< @brief info type is sublicense index*/
#define VGC_DRM_CONTENT_LIC_INFO_TYPE_DRM_HEADER		0x02		/*!< @brief info type is DRM header for DRM link protection*/
#define VGC_DRM_CONTENT_LIC_INFO_TYPE_AC_IN_BAND 		0x04		/*!< @brief info type is Access criteria which comes in band*/
#define VGC_DRM_CONTENT_LIC_INFO_TYPE_LICENSE 			0x08		/*!< @brief info type is license body*/
#define VGC_DRM_CONTENT_LIC_INFO_TYPE_DTCP_HEADER 		0x10		/*!< @brief info type is DTCP header for DTCP export*/
/** @}
* End of VGC_DRM_CONTENT_LIC_INFO_TYPE group belonging
*/

/**
* @addtogroup VGC_DRM_CONTENT_CHUNK_FLAG values
* @{
*/
#define VGC_DRM_CONTENT_CHUNK_FLAG_NONE 			0x0 	/*!< @brief no flags relevant for this chunk */
#define VGC_DRM_CONTENT_CHUNK_FLAG_FIRST	 		0x1		/*!< @brief this is the first part of an ABR chunk*/
#define VGC_DRM_CONTENT_CHUNK_FLAG_LAST				0x2		/*!< @brief this is the last part of an ABR chunk*/
/** @}
* End of VGC_DRM_CONTENT_CHUNK_FLAG group belonging
*/

/**
* @addtogroup VGC_DRM_CONTENT_DTCP_FLAG values
* @{
*/
#define VGC_DRM_CONTENT_DTCP_FLAG_NONE 			0x0 	/*!< @brief no flags relevant for this chunk */
#define VGC_DRM_CONTENT_DTCP_FLAG_NEW_HTTP_GET 	0x1		/*!< @brief this is the first chunk after new GET request
															  Note: this flag in not persistent and will apply only to the next call to VGC_DRM_CONTENT_ProcessChunk. 
															  It allows VGC DRM to satisfy the DTCP requirement that the content key is updated for each new HTTP 
															  request / response on the same connection*/
/** @}
* End of VGC_DRM_CONTENT_DTCP_FLAG group belonging
*/
/**
* @addtogroup VGC_DRM_CONTENT_CHUNK_POLARITY values
* @{
*/
#define VGC_DRM_CONTENT_CHUNK_POLARITY_NONE 0x00
#define VGC_DRM_CONTENT_CHUNK_POLARITY_EVEN 0x01
#define VGC_DRM_CONTENT_CHUNK_POLARITY_ODD  0x02
/** @}
* End of VGC_DRM_CONTENT_CHUNK_POLARITY group belonging
*/



/** @}
* End of VGC_DRM_CONTENT_DECLARATION group belonging
**/

/** @addtogroup VGC_DRM_CONTENT_FUNCTIONS Functions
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


/** @addtogroup VGC_CONTENT_InterfaceControl InterfaceControl Class
*@{
*/

/*===========================================================================*/
/**  @brief Init method of the VGC_DRM Interface_Control class.
This method initializes the VGC_DRM interface of the VGC.
@retval #VGC_CONTENT_STATUS_OK if the initialization was done successfully, or
@retval #VGC_CONTENT_STATUS_FAIL if the initialization failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_Init ( void );
/*===========================================================================*/
/**  @brief Term method of the VGC_DRM Interface_Control class.
This method terminates the VGC_DRM interface of the VGC.
@retval #VGC_CONTENT_STATUS_OK
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_Term ( void );

/*===========================================================================*/
/**  @brief VGC DRM CONTENT generic prototype for Client chunk processed Notification Callback.
This callback is called by the VGC_CONTENT in order to notify its
client about finish of encrypt or decrypt operation. 
The client is not allowed to use the context of this callback for calling
any VGC DRM functions or its own functions that may take significant
time to process or block. The callback must return immediately.

@param[in] obj_handle - handle of the object on which this operation has been performed.
@param[in] operation_id - id of the operation. See \ref VGC_DRM_CONTENT_OPERATION_ID for possible values
@param[in] op_status - status of the operation. See \ref VGC_DRM_CONTENT_OPERATION_STATUS for possible values
@param[in] cookie - if operation is VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK, this is the cookie
					passed to VGC_DRM_CONTENT_ProcessChunk, otherwise this is NULL
@param[in] dest_length - if operation is VGC_DRM_CONTENT_OPERATION_ID_PROCESS_CHUNK, this is the length
					of the data in the destination.  Note that if the padding_possible field of the 
					VGC_DRM_CONTENT_OPERATION_PARAMS was VGC_NO, then this length must be equivalent
					to the length parameter passed in the call to VGC_DRM_CONTENT_ProcessChunk.  Otherwise
					the value here must be less than or equal to the value of length parameter passed in the call 
					to VGC_DRM_CONTENT_ProcessChunk.
@param[in] next_iv - IV that should be used for next continues chunk processing. Length of IV is determined by calling VGC_DRM_CONTENT_GetDrmParameters. 
					This can be NULL if IV is not required. 
*/
typedef VGC_DRM_STATUS VGC_DRM_CONTENT_OperationNotify ( VGC_DRM_HANDLE obj_handle, uint32_t operation_id, uint32_t op_status, uint32_t cookie, uint32_t dest_length, uint8_t* next_iv );

/** @}
* End of VGC_CONTENT_InterfaceControl group belonging
*/

/** @addtogroup VGC_DRM_License License Class
*@{
*/
/*===========================================================================*/
/**  @brief Creates an instance of the content object and returns its handle to the client.
VGC allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed. This is a synchronous routine.  

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_CreateObject ( OUT VGC_DRM_HANDLE *obj_handle );

/*===========================================================================*/
/**  @brief Destroys the specified instance of the content object.
VGC_DRM releases all the resources used by this object. This is a synchronous routine.  

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_DRM_STATUS_OK if the object was destroyed or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_DestroyObject ( VGC_DRM_HANDLE obj_handle );

/*===========================================================================*/
/**  @brief SetOperationNotify method
This method sets the SetOperationNotify property. This is a synchronous routine.  

@param[in] obj_handle - handle of the object to which the notification function has to be set.
@param[in] pNotify - pointer to the VGC_DRM_CONTENT_OperationNotify function; a NULL pointer removes the notification function.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_SetOperationNotify ( VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_OperationNotify* pNotify );

/*===========================================================================*/
/**  @brief AssignLicenseByIdentifier method
This method sets the license identifier property.  This method is syncrhonous.

@param[in] obj_handle - handle of the object to which the license identifier has to be set.
@param[in] lic_identifier - license identifier of the license that this content object has to be linked with.
@param[in] length - length of the license identifier

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_AssignLicenseByIdentifier ( VGC_DRM_HANDLE obj_handle, const uint8_t *lic_identifier, uint32_t length);

/*===========================================================================*/
/**  @brief Prepare method
This method prepares for content processing, including opening the relevant 
devices. This method is asyncrhonous and upon completion will notify the client 
via the callback it set in its call to VGC_DRM_CONTENT_SetOperationNotify
(Note: callback will only be called if this function returned 
VGC_DRM_STATUS_OK).

@param[in] obj_handle - handle of the object to which the license identifier has to be set.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_Prepare ( VGC_DRM_HANDLE obj_handle);

/*===========================================================================*/
/**  @brief Free method
This method undoes any of the preparations for content processing, including 
closing the relevant devices. This method is asyncrhonous and upon completion 
will notify the client via the callback it set in its call to
VGC_DRM_CONTENT_SetOperationNotify (Note: callback will only be called if 
this function returned VGC_DRM_STATUS_OK).

@param[in] obj_handle - handle of the object to which the license identifier has to be set.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_Free( VGC_DRM_HANDLE obj_handle);

/*===========================================================================*/
/**  @brief This method retrieves the Status property of the content object.
This method is synchronous.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[out] status_flags - pointer to the "uint32_t" variable that receives the status_flags value. See \ref VGC_DRM_STATUS for possible values
@param[out] reserved - pointer to the "uint32_t" variable that receives the reserved value.

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
/**/
VGC_DRM_STATUS VGC_DRM_CONTENT_GetStatus ( VGC_DRM_HANDLE obj_handle, OUT uint32_t *status_flags, OUT uint32_t *reserved );

/*===========================================================================*/
/**  @brief GetLicenseInfo method of the content class.
used to get current license info. should be called if operation notification 
status is #VGC_DRM_CONTENT_OPERATION_STATUS_[OK/FAILED]_NEW_INFO. This method is synchronous.

@param[in] obj_handle - handle of the content object.
@param[out] info_body - buffer receiving the license information. Maximum length is VGC_DRM_LICENSE_INFO_LEN.
@param[in/out] length - in: length of the allocated space pointed to by index 
						out: length of the actual info body 

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
/************* OBSOLETE - do not use this function *********************************/
VGC_DRM_STATUS VGC_DRM_CONTENT_GetLicenseInfo(VGC_DRM_HANDLE obj_handle, uint8_t* info_body, uint32_t *length);

/*===========================================================================*/
/**  @brief GetLicenseInfoByType method of the content class.
Used to get current license info. Should be called if operation notification 
status has one or more of the following bits set:
VGC_DRM_CONTENT_OPERATION_STATUS_NEW_LICENSE
VGC_DRM_CONTENT_OPERATION_STATUS_NEW_INFO
This method is synchronous.
This method replaces the method VGC_DRM_CONTENT_GetLicenseInfo

@param[in] obj_handle - handle of the content object.
@param[in] info_info - type of the requested license info See \ref VGC_DRM_CONTENT_LIC_INFO_TYPE for possible values.
@param[out] info_body - buffer receiving the license information. Maximum length is VGC_DRM_LICENSE_INFO_LEN unless type is VGC_DRM_CONTENT_LIC_INFO_TYPE_LICENSE. 
						if so max length is VGC_DRM_MAX_STATUS_LICENSE_BODY_LEN.
@param[in/out] length - in: length of the allocated space pointed to by index 
						out: length of the actual info body 

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE if the supplied buffer is too small, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_GetLicenseInfoByType(VGC_DRM_HANDLE obj_handle, uint8_t info_type, OUT_ARRAY uint8_t* info_body, IN_OUT uint32_t *length);

/*===========================================================================*/
/**  @brief SetLicenseInfo method of the Content class.
used to set current license info. This method is synchronous and must be called even if chunk processing is not needed.

@param[in] obj_handle - handle of the content object.
@param[in] info_body - License information body.
@param[in] length - length of the information body pointed to by info_body 

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_SetLicenseInfo(VGC_DRM_HANDLE obj_handle, const uint8_t *info_body, uint32_t length);

/*===========================================================================*/
/**  @brief GetDrmParameters method of the Content class. 
used to get the properties of crypto operation.  This method is syncrhonous.

@param[in] obj_handle - handle of the content object.
@param[out] p_drv_params - properties of the CryptoDMA drivers. see #VGC_DRM_CONTENT_DRIVERS_PARAMS for more details.
@param[out] p_op_params - properties of the required operation. see #VGC_DRM_CONTENT_OPERATION_PARAMS for more details.

@retval #VGC_DRM_STATUS_OK if information is available, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval	#VGC_DRM_STATUS_PROPERTY_NOT_AVAILABLE if one of the parameters is not available, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_GetDrmParameters(VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params, VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params);

/*===========================================================================*/
/**  @brief SetChunksProperties method of the Content class.
used to set parameters required for processing chunk. Should be called at least once, before the first call to  VGC_DRM_CONTENT_ProcessChunk. 
VGC saves the parameters for any later chunk processing. Most of the flags are persistent and will be used for all chunks process after setting the flags 
using this routine. some flags are non-persistent and will be used only when processing the first chunk after set. 
The indication of which flag is non-persistent can be found in the flags description. 
Whenever called again, the valid information override the existing information in VGC. 
Client should call this routine only after all calls to VGC_DRM_CONTENT_ProcessChunk for that specific object handle have returned. This method is synchronous.

@param[in] obj_handle - handle of the content object.
@param[in] params  -  parameters that should be used to process the chunk.

@retval #VGC_DRM_STATUS_OK if chunk processing is possible, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_SetChunksProperties(VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_CHUNKS_PARAMS* params);

/*===========================================================================*/
/**  @brief set the operation to be used by DRM when processing chunks using this content object.
Note: if not called, default value of  VGC_DRM_CONTENT_OPERATION_INTERNAL will be used. 
this method will have no affect if called after calling VGC_DRM_CONTENT_Prepare therefor it must be called before, if at all.

@param[in] obj_handle - handle of the content object.
@param[in] operation - contains the operation value for this request. See \ref VGC_DRM_CONTENT_OPERATION for possible values

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_SetOperation ( IN VGC_DRM_HANDLE obj_handle, int32_t operation );

/*===========================================================================*/
/**  @brief This method retrieves a fresh IV which may be used for processing a content chunk (in which case it must be passed as a parameter to VGC_DRM_CONTENT_ProcessChunk).
This is required only if there is no IV received from processing the previous chunk.
This should be called only if "required_params" implies that IV is required and there is no IV from other source (e.g. within the stream like in OTT).

@param[in] obj_handle - handle of the content object.
@param[out] iv - buffer allocated by caller receiving the iv. length of this buffer should be same as "iv_length"

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_GetFreshIV ( VGC_DRM_HANDLE obj_handle, OUT_ARRAY uint8_t *iv );

/*===========================================================================*/
/**  @brief ProcessChunk method of the Content class.
used to process a content chunk. This method is asynchronous and upon completion will notify the client 
via the callback it set in its call to VGC_DRM_CONTENT_SetOperationNotify. Chunk processing is done based 
on inputs received in previous calls to VGC_DRM_CONTENT_SetChunksProperties and VGC_DRM_CONTENT_SetLicenseInfo

@param[in] obj_handle - handle of the content object.
@param[in] src - content chunk to process
@param[in] intermediate - pointer to a buffer, allocated by caller, where the content can be located during processing. 
					This can be the same as the source if #inplace_supported is #VGC_YES. 
					If it's not the same as src, it shouldn't overlap. This may be used 
					only if #num_op_required is more then 1.
@param[in] dest - pointer to a buffer, allocated by caller, where the content should be located after processing. 
					This can be the same as the source if #inplace_supported is #VGC_YES. 
				  	If it's not the same as src, it shouldn't overlap.
@param[in] length -	length of the content chunk. this length applies to all three buffers, src, interm and dest.
@param[in] cookie - data used by the caller to synchronize the response. will be used when notification is called.
@param[in] iv - Initial vector that should be used for chunk processing. Length of IV is determine by calling VGC_DRM_CONTENT_GetDrmParameters. 
				This can be NULL if IV is not required. 

@retval #VGC_DRM_STATUS_OK if chunk processing is possible, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_NOT_ALLOWED if operation is not allowed by DRM, or
@retval #VGC_DRM_STATUS_INVALID_CONFIGURATION if some valid bits are missing in the chunks properties (so there needs to be another call to VGC_DRM_CONTENT_SetChunksProperties) , or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_CONTENT_ProcessChunk(VGC_DRM_HANDLE obj_handle, const uint8_t* src, uint8_t* intermediate, uint8_t* dest, uint32_t length, 
											uint32_t cookie, uint8_t* iv);

#ifdef __cplusplus
}
#endif

/** @}
* End of VGC_CONTENT_FUNCTIONS group belonging
**/

#include  "vgc_out.h"
#endif
