/*
    Copyright (c) NDS Limited 2007

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef VGC_AI_H_
#define VGC_AI_H_

/**
 * @mainpage VGC AI API - VideoGuard Application Integrity Verification Client API
 *
 * @author Julia Rabinovich
 * @date 30/05/2009
 * @version 6.0.0
 *
 * @file vgc_ai.h

 * @brief VideoGuard Application Integrity Client API


 * This file contains the definitions and functions of the VideoGuard Application Integrity Client
 *
 */

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include "vgc_platform.h"
#include "vgc_common.h"
#include "vgc_in.h"

/**
 * @defgroup VGC_AI_DECLARATION Common Declarations
  * @{
 **/

/**
 * @defgroup VGC_AI_STATUS Return values
 * @{
 */
#define VGC_AI_STATUS_OK							(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_NONE,0))     /*!< Success status for the VGC */
#define VGC_AI_STATUS_NOT_READY						(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE,1))		/*!< Object not ready*/
#define VGC_AI_STATUS_INSUFFICIENT_BUFFER_SIZE		(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE,2))		/*!< Provided buffer is too small */
#define VGC_AI_STATUS_PROPERTY_NOT_AVAILABLE		(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE,3))		/*!< Object Property is not available on this platform*/
#define VGC_AI_STATUS_NOT_IMPLEMENTED				(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE, 10))	/*!< Function not yet implemented */
#define VGC_AI_STATUS_OBJECT_NOT_FOUND				(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE, 20))	/*!< Object was not found */
#define VGC_AI_STATUS_OUT_OF_RESOURCES				(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE, 30))	/*!< No more resources are available */
#define VGC_AI_STATUS_INVALID_REQUEST				(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE, 40))	/*!< One or more request parameters is invalid */
#define VGC_AI_STATUS_CARD_ERROR					(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE, 50))	/*!< The request failed due to card problem */
#define VGC_AI_STATUS_FAIL							(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE,100)) /*!< Failure status for the VGC */
#define VGC_AI_STATUS_FEATURE_NOT_SUPPORTED			(SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID,VGC_IF_AI,SEVERITY_SEVERE,3))		/*!< Object Property is not available on this platform*/
/** @}
* End of VGC_AI_STATUS group belonging
*/

/**
 * @defgroup VGC_AI_DEFS Common declarations
 * @{
 */
typedef uint32_t VGC_AI_STATUS;			/*!<  @brief VGC AI interface return status */
typedef uint32_t VGC_AI_Handle;			/*!<  @brief VGC AI interface handle type */
#define VGC_AI_MD5_HASH_LENGTH		16	/*!<  @brief size of MD5 hash result */
/** @}
* End of VGC_AI_DEFS group belonging
*/

/** @}
    * End of VGC_AI_DECLARATION group belonging
    **/


/** @defgroup VGC_AI_FUNCTIONS Functions
*@{
*/


/** @addtogroup VGC_AI_InterfaceControl InterfaceControl Class
*@{
*/




/*===========================================================================*/
/**  @brief Init method of the VGC_AI Interface_Control class.
This method initializes the VGC_AI interface of the VGC.
@retval #VGC_AI_STATUS_OK if the initialization was done successfully, or
@retval #VGC_AI_STATUS_FAIL if the initialization failed.
*/
VGC_AI_STATUS VGC_AI_Init(void);


/*===========================================================================*/
/**  @brief Term method of the VGC_AI Interface_Control class.
This method terminates the VGC_AI interface of the VGC.
@retval #VGC_AI_STATUS_OK
*/
VGC_AI_STATUS VGC_AI_Term(void);

/** @}
    * End of VGC_AI_InterfaceControl group belonging
    */




/** @addtogroup VGC_AI_Generic Generic Class
*@{
*/




/*===========================================================================*/
/**  @brief CheckApplicationCertificate method
Validates the signature of the application certificate.
If this signature is correct client must extract the public key from the certificate
and use in the VGC_AI_CheckApplicationSignature function call

@param[in] data - pointer to the array of "uint8_t" type with data value.
@param[in] data_size - contains the size of the data array.
@param[in] security_field - pointer to the array of "uint8_t" type with security_field value.
@param[in] security_field_size - contains the size of the security_field array.

@retval #VGC_AI_STATUS_OK if the operation completed successfully, or
@retval #VGC_AI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_AI_STATUS_FAIL if the operation failed.
*/
VGC_AI_STATUS VGC_AI_CheckApplicationCertificate(IN_ARRAY uint8_t *data, uint32_t data_size,IN_ARRAY uint8_t *security_field, uint32_t security_field_size);


/*===========================================================================*/
/**  @brief CheckApplicationSignature method
Checks application signature with provided public key.

@param[in] data - pointer to the array of "uint8_t" type with data value.
@param[in] data_size - contains the size of the data array.
@param[in] signature - pointer to the array of "uint8_t" type with signature value.
@param[in] signature_size - contains the size of the signature array.
@param[in] public_key - pointer to the array of "uint8_t" type with public_key value.

@retval #VGC_AI_STATUS_OK if the operation completed successfully, or
@retval #VGC_AI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_AI_STATUS_FAIL if the operation failed.
*/
VGC_AI_STATUS VGC_AI_CheckApplicationSignature(IN_ARRAY uint8_t *data, uint32_t data_size, IN_ARRAY uint8_t *signature, uint32_t signature_size,IN_ARRAY uint8_t *public_key);


/*===========================================================================*/
/**  @brief CalculateMd5Hash  method
Calculates MD5 hash of the supplied data

@param[in] data - pointer to the array of "uint8_t" type with data value.
@param[in] data_size - contains the size of the data array.
@param[in] result - pointer to the buffer receiving the result. Buffer is allocated by the caller and its size must be at least #VGC_AI_MD5_HASH_LENGTH

@retval #VGC_AI_STATUS_OK if the operation completed successfully, or
@retval #VGC_AI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_AI_STATUS_FAIL if the operation failed.
*/
VGC_AI_STATUS VGC_AI_CalculateMd5Hash (IN_ARRAY uint8_t *data, uint32_t data_size, OUT_ARRAY uint8_t *result);

/** @}
    * End of VGC_AI_Generic group belonging
    */




/** @addtogroup CHECK_SOFTWARE_SIGNATURE_CLASSES Software Download Signature Validation
  *  @{
  */


/** @addtogroup VGC_AI_SoftwareDownload SoftwareDownload Class

This object validates the signature of the image provided in one or more chunks.
*@{
*/



/*===========================================================================*/
/**  @brief Creates an instance of the SoftwareDownload object and returns its handle to the client.
VGC allocates and owns the memory for this object. The client must destroy the object
when it is no longer needed.

@param[out] obj_handle - pointer to the object handle to be returned to a client.

@retval #VGC_AI_STATUS_OK if the object is created successfully, or
@retval #VGC_AI_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
*/
VGC_AI_STATUS VGC_AI_SoftwareDownload_CreateObject(VGC_AI_Handle* obj_handle);


/*===========================================================================*/
/**  @brief Destroys the specified instance of the SoftwareDownload object.
VGC_AI releases all the resources used by this object.

@param[in] obj_handle - handle of the object to be destroyed.

@retval #VGC_AI_STATUS_OK if the object was destroyed or
@retval #VGC_AI_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
*/
VGC_AI_STATUS VGC_AI_SoftwareDownload_DestroyObject(VGC_AI_Handle obj_handle);


/*===========================================================================*/
/**  @brief This method sets the Info property of the SoftwareDownload object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] num_chunks - contains the num_chunks value for this request.
@param[in] security_field - pointer to the array of "uint8_t" type with security_field value.
@param[in] security_field_size - contains the size of the security_field array.

@retval #VGC_AI_STATUS_OK if the operation completed successfully, or
@retval #VGC_AI_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_AI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_AI_STATUS_FAIL if the operation failed.
*/
VGC_AI_STATUS VGC_AI_SoftwareDownload_SetInfo(VGC_AI_Handle obj_handle, uint32_t num_chunks, IN_ARRAY uint8_t *security_field, uint32_t security_field_size);


/*===========================================================================*/
/**  @brief This method sets the Chunk property of the SoftwareDownload object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.
@param[in] chunk_index - contains the chunk_index value for this request.
@param[in] chunk_data - pointer to the array of "uint8_t" type with chunk_data value.
@param[in] chunk_data_size - contains the size of the chunk_data array.

@retval #VGC_AI_STATUS_OK if the operation completed successfully, or
@retval #VGC_AI_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_AI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_AI_STATUS_FAIL if the operation failed.
*/
VGC_AI_STATUS VGC_AI_SoftwareDownload_SetChunk(VGC_AI_Handle obj_handle, uint32_t chunk_index, IN_ARRAY uint8_t *chunk_data, uint32_t chunk_data_size);


/*===========================================================================*/
/**  @brief CheckSignature method of the SoftwareDownload class.
This method checks the Signature valueon the SoftwareDownload object.

@param[in] obj_handle - handle of the object on which this operation has to be performed.

@retval #VGC_AI_STATUS_OK if the operation completed successfully, or
@retval #VGC_AI_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_AI_STATUS_INVALID_REQUEST if one or more parameters are invalid or
@retval #VGC_AI_STATUS_FAIL if the operation failed.
*/
VGC_AI_STATUS VGC_AI_SoftwareDownload_CheckSignature(VGC_AI_Handle obj_handle);

/** @}
    * End of VGC_AI_SoftwareDownload group belonging
    */


/** @}
    * End of group belonging
    */
/* CHECK SOFTWARE SIGNATURE CLASSES */

 /** @}
    * End of VGC_AI_FUNCTIONS group belonging
    **/

#include "vgc_out.h"
#endif /* VGC_AI_H*/


