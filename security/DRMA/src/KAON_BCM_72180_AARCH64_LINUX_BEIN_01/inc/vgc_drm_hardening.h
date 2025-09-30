/*
    Copyright © 2018-2019 by Synamedia. All rights reserved
*/

#ifndef VGC_DRM_HARDENING
#define VGC_DRM_HARDENING

#include "vgc_drm.h"

/*! VGC DRM HARDENING API - VideoGuard DRM Hardening API
*
******************
  @image html Synamedia_Logo.png

  @section Document Information & Copyright

        Document Title: VideoGuard DRM API   @n
        Document Number: VGDRM-API-2015    @n
        Revision: 4.00 @n
        Release date: 6 May 2019  @n
        Classification: Confidential    @n
        Restricted to: Synamedia & Approved Recipients  @n@n
        &copy;2019 Synamedia. All rights reserved. @n@n

  @section Scope
        This API describes the VideoGuard DRM hardening application programming interface (API) between the VG DRM and high-level components.
        The VG DRM is the resident VideoGuard DRM software component. The VideoGuard Client (VGC) is a VG DRM client library providing the ability to communicate with the VG DRM Hardening modules from other processes.

*/

/** End of Main Page */

/**
* @addtogroup VGC_DRM_HARDENING_DECLARATION VGC DRM Hardening Definitions
* @{
**/

/** @addtogroup VGC_DRM_HARDENING_CONST Constants
*  @{
*/
#define VGC_DRM_HARDENING_ENCRYPTION_BLOCK_SIZE 16
#define VGC_DRM_HARDENING_IV_SIZE               16
#define VGC_DRM_HARDENING_MAX_CLEAR_KEYS        2
/** @}
*  @cond End of  VGC_DRM_HARDENING_CONST group belonging @endcond
*/

/** @addtogroup VGC_DRM_HARDENING_SERVICES_DEFS  Type Definitions of the hardening services vgdrm support
*  @{
*/

/** @brief VGC DRM Hardening services - used to signal to VGDRM the hardening service requierd*/
typedef enum VGC_DRM_HARDENING_SERVICE
{
    VGC_DRM_HRDN_SERVICE_INVALID,
    VGC_DRM_HRDN_SERVICE_PLAYREADY,
    VGC_DRM_HRDN_SERVICE_NETFLIX,
    VGC_DRM_HRDN_SERVICE_CLEARKEY,
    VGC_DRM_HRDN_SERVICE_DTCP,
    VGC_DRM_HRDN_SERVICE_WIDEVINE,
    VGC_DRM_HRDN_SERVICE_LAST      // not for use
} VGC_DRM_HARDENING_SERVICE;

/** @}
*  @cond End of  VGC_DRM_HARDENING_SERVICES_DEFS group belonging @endcond
*/

/** @addtogroup VGC_DRM_HARDENING_KEY_DEFS  Type Definitions of the hardening key types supported by VGDRM
*  @{
*/
/** @brief VGC DRM Hardening key type. used in order to perform hardening operations*/
typedef enum VGC_DRM_HARDENING_KEY_TYPE
{
    VGC_DRM_HARDENING_KEY_INVALID,
    VGC_DRM_HARDENING_KEY_NETFLIX_AUTH,             // used for encrypt / decrypt / sign of Netflix content using Netflix keys
    VGC_DRM_HARDENING_KEY_NETFLIX_STORAGE,          // used to encrypt / decrypt Netflix data that will be stored on the device
    VGC_DRM_HARDENING_KEY_NETFLIX_WRAPPING,         // Netflix session key
    VGC_DRM_HARDENING_KEY_NETFLIX_RAM_PROTECTION,   // Netflix key for encrypting session data / keys
    VGC_DRM_HARDENING_KEY_WIDEVINE,
    VGC_DRM_HARDENING_KEY_PLAYREADY_SECURE_STOP,    // used to protect the secure stop state information that netflix saves to the file system
    VGC_DRM_HARDENING_KEY_LAST                      // not for use
} VGC_DRM_HARDENING_KEY_TYPE;
/** @}
*  @cond End of  VGC_DRM_HARDENING_KEY_TYPE_DEFS group belonging @endcond
*/

/** @addtogroup VGC_DRM_ALGORITHM_TYPE_DEFS  Type Definitions of the VGC DRM algoritm types
*  @{
*/

/** @brief VGC DRM algorithm types */
typedef enum
{
    VGC_DRM_ALGORITHM_TYPE_AES_CTR = 0,
    VGC_DRM_ALGORITHM_TYPE_AES_CBC,    /* No padding */
    VGC_DRM_ALGORITHM_TYPE_AES_CBC_PKCS7
} VGC_DRM_ALGORITHM_TYPE;

/** @}
*  @cond End of VGC_DRM_ALGORITHM_TYPE_DEFS group belonging @endcond
*/

/** @addtogroup VGC_DRM_SUBSAMPLE_FLAGS   Type Definitions of the VGC DRM sub-sample flags
*  @{
*/

/** @brief VGC DRM sub-sample flags bitmap */
#define VGC_DRM_SUBSAMPLE_FLAGS_NONE  0x00000000U  /*!< @brief No sub-sample flags are set*/
#define VGC_DRM_SUBSAMPLE_FLAGS_FIRST 0x00000001U  /*!< @brief The first sub-sample in the sample */
#define VGC_DRM_SUBSAMPLE_FLAGS_LAST  0x00000002U  /*!< @brief The last sub-sample in the sample */

/** @}
*  @cond End of VGC_DRM_SUBSAMPLE_FLAGS  group belonging @endcond
*/

/** @brief VGC DRM HARDENING chunks parameters */
typedef struct
{
    uint32_t version;               /*!< @brief version of this struct*/
    uint32_t src_device_instance;   /*!< @brief CDI device instance of the src buffer that will be used in call to VGC_DRM_HARDENING_HardwareDecrypt. */
    uint32_t dest_device_instance;  /*!< @brief CDI device instance of the dest buffer that will be used in call to VGC_DRM_HARDENING_HardwareDecrypt. */
    uint8_t is_device_instance_set;
} VGC_DRM_HARDENING_CONTENT_PARAMS;

/** @brief VGC DRM HARDENING parameters associated with intermediate buffer for content processing V1 */
typedef struct VGC_DRM_HARDENING_INTERMEDIATE_BUFFER_V1
{
    uint32_t version;          /*!< @brief version of this struct. Currently the only value supported is 1 */
    uint32_t device_instance;  /*!< @brief CDI device instance of the intermediate buffer that will be passed to the Crypto DMA driver. */
    uint8_t  *p_buffer;        /*!< @brief pointer to the intermediate buffer */
    uint32_t size;             /*!< @brief size in bytes of the intermediate buffer */
} VGC_DRM_HARDENING_INTERMEDIATE_BUFFER_V1;

/** @brief VGC DRM HARDENING parameters associated with intermediate buffer for content processing */
typedef union VGC_DRM_HARDENING_INTERMEDIATE_BUFFER
{
    uint32_t version;          /*!< @brief version of this struct*/
    VGC_DRM_HARDENING_INTERMEDIATE_BUFFER_V1 v1;
} VGC_DRM_HARDENING_INTERMEDIATE_BUFFER;

/** @addtogroup VGC_DRM_HDCP_STATE   Type Definitions of the VGC DRM HDCP state
*  @{
*/

/** @brief device HDCP state */
#define VGC_DRM_HDCP_STATE_NOT_ENGAGED              0x00000000U  /*!< @brief HDCP is not engaged */
#define VGC_DRM_HDCP_STATE_ENGAGED                  0x00000001U  /*!< @brief HDCP is engaged */

/** @}
*  @cond End of VGC_DRM_HDCP_STATE  group belonging @endcond
*/

/** @addtogroup VGC_DRM_HDCP_CAPABILITY_FLAGS   Type Definitions of the VGC DRM HDCP capability flags
*  @{
*/

/** @brief device HDCP capability bitmap */
#define VGC_DRM_HDCP_CAPABILITY_NO_OUTPUT           0x00000000U  /*!< @brief The device does not have HDCP output */
#define VGC_DRM_HDCP_CAPABILITY_SUPPORT_OUTPUT      0x00000001U  /*!< @brief The device has HDCP output */
#define VGC_DRM_HDCP_CAPABILITY_SUPPORT_SRM         0x00000002U  /*!< @brief The device supports SRM update */

/** @}
*  @cond End of VGC_DRM_HDCP_CAPABILITY_FLAGS  group belonging @endcond
*/

/** @addtogroup VGC_DRM_ANALOG_CAPABILITY_FLAGS   Type Definitions of the VGC DRM analog capability flags
*  @{
*/

/** @brief device analog capability bitmap */
#define VGC_DRM_ANALOG_CAPABILITY_NO_OUTPUT          0x00000000U  /*!< @brief The device does not have analog output */
#define VGC_DRM_ANALOG_CAPABILITY_SUPPORT_OUTPUT     0x00000001U  /*!< @brief The device has analog output */
#define VGC_DRM_ANALOG_CAPABILITY_CAN_DISABLE_OUTPUT 0x00000002U  /*!< @brief The device can be disable analog output */
#define VGC_DRM_ANALOG_CAPABILITY_SUPPORT_CGMSA      0x00000004U  /*!< @brief The device supports CGMS-A */

/** @}
*  @cond End of VGC_DRM_ANALOG_CAPABILITY_FLAGS  group belonging @endcond
*/

/** @addtogroup VGC_DRM_ANALOG_OUTPUT_RESTRICTION_TYPES   Type Definitions of the VGC DRM analog output restrictions types
*  @{
*/

/** @brief device analog output restriction types */
typedef enum VGC_DRM_ANALOG_RESTRICTION_TYPE
{
    VGC_DRM_ANALOG_RESTRICTION_INVALID,
    VGC_DRM_ANALOG_RESTRICTION_DISABLE_OUTPUT,      /*!< @brief The device must disable analog video output */
    VGC_DRM_ANALOG_RESTRICTION_APPLY_CGMSA,         /*!< @brief The device must apply CGMA-A with the specified control bits */
    VGC_DRM_ANALOG_RESTRICTION_LAST                 /*!< @brief Not for use */
} VGC_DRM_ANALOG_RESTRICTION_TYPE;

/** @}
*  @cond End of VGC_DRM_ANALOG_OUTPUT_RESTRICTION_TYPES  group belonging @endcond
*/

/** @defgroup VGC_DRM_HARDENING_FUNCTIONS DRM Hardening Functions
*@{
*/
#ifdef __cplusplus
extern "C"
{
#endif

/*===========================================================================*/
/**  @brief Init method of the VGC_DRM_HARDENING Interface_Control class.
This method initializes the VGC_DRM_HARDENING interface of the VGC.
@retval #VGC_DRM_STATUS_OK if the initialization was done successfully, or
@retval #VGC_DRM_STATUS_FAIL if the initialization failed.
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_Init(void);

/*===========================================================================*/
/**  @brief Term method of the VGC_DRM_HARDENING Interface_Control class.
This method terminates the VGC_DRM_HARDENING interface of the VGC.
@retval #VGC_DRM_STATUS_OK
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_Term(void);

/*===========================================================================*/
/**  @brief This function creates a hardening object. Typically the object is needed for using third-party technology
            such as PlayReady, or DTCP, where the technology in the client is secured using VGDRM
@param[out] obj_handle  - pointer to the object handle to be returned to a client.

@retval #VGC_DRM_STATUS_OK if the object is created successfully, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there were not enough resources to create the requested object.
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_CreateObject(OUT VGC_DRM_HANDLE *obj_handle);

/*===========================================================================*/
/**  @brief This function destroys a hardening object.

@param[in]  obj_handle  - handle of the object to be destroyed.

@retval     VGC_DRM_STATUS_OK if the object was destroyed or
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed.
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_DestroyObject(VGC_DRM_HANDLE obj_handle);

/*===========================================================================*/
/**  @brief This function configures a VGDRM hardening resource. Typically the resource is needed for using third-party technology
            such as PlayReady, or DTCP, where the technology in the client is secured using VGDRM.
            this function should be called only once per  hardening object.
@param[in]  obj_handle  - handle of the object on which this operation has to be performed.
@param[in]  service     - the hardening service which is being set. the value must be one of the values defined in \ref VGC_DRM_HARDENING_SERVICE

@retval     VGC_DRM_STATUS_OK               - the hardening service was set successfully
@retval     VGC_DRM_STATUS_NOT_SUPPORTED    - the hardening service requested isn't supported
@retval     VGC_DRM_STATUS_NOT_AVAILABLE    - the hardening data for service is not available
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND - the hardening object doesn't exist.
@retval     VGC_DRM_STATUS_FAIL             - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SetService(VGC_DRM_HANDLE obj_handle, int32_t service);

/*===========================================================================*/
/**  @brief This function prepares a VGDRM hardening resource.
            such as PlayReady, or DTCP, where the technology in the client is secured using VGDRM.
            this function should be called after \ref VGC_DRM_SetHardeningService and only once per hardening object.
            It is also a prerequisite for all other hardening API's
@param[in]  obj_handle   - a Hardening object handle.

@retval     VGC_DRM_STATUS_OK               - the hardening resource was prepared successfully
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND - the hardening object does not exist
@retval     VGC_DRM_STATUS_FAIL             - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_PrepareService(VGC_DRM_HANDLE obj_handle);

/*===========================================================================*/
/**  @brief This function return the length of the identifier of the service set in the hardening object.
            this function should be called only after a successful call to \ref VGC_DRM_PrepareHardeningService.
@param[in]  obj_handle              - a Hardening object handle.
@param[out] p_hardening_id_length   - length of the hardening ID in bytes.

@retval     VGC_DRM_STATUS_OK               - the hardening identifier length is returned.
@retval     VGC_DRM_STATUS_NOT_SUPPORTED    - the hardening service doesn't have an ID
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND - the hardening object does not exist
@retval     VGC_DRM_STATUS_FAIL             - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_GetIdentifierLength(VGC_DRM_HANDLE obj_handle, OUT uint32_t *p_hardening_id_length);

/*===========================================================================*/
/**  @brief This function return the identifier of the service set in the hardening object.
            this function should be called only after a successful call to \ref VGC_DRM_PrepareHardeningService.
@param[in]  obj_handle              - a Hardening object handle.
@param[out] p_hardening_id          - a buffer of size hardening_id_length to contain the hardening service ID.
@param[in]  hardening_id_length     - length of the hardening ID in bytes.

@retval     VGC_DRM_STATUS_OK                       - the hardening identifier is returned.
@retval     VGC_DRM_STATUS_NOT_SUPPORTED            - the hardening service doesn't have an ID
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND         - the hardening object does not exist
@retval     VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE - the length of the buffer is to small
@retval     VGC_DRM_STATUS_FAIL                     - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_GetIdentifier(VGC_DRM_HANDLE obj_handle, OUT uint8_t *p_hardening_id,  uint32_t hardening_id_length);

/*===========================================================================*/
/**  @brief This function return the length of hardening key for external use according to the hardening_key_type.
            this function should be called only after a successful call to \ref VGC_DRM_PrepareHardeningService.
            NOTE: not all hardening keys will be available via this API.
@param[in]  obj_handle              - a Hardening object handle.
@param[in]  hardening_key_type      - the type of hardening key. the key must be a value from VGC_DRM_HARDENING_KEY_TYPE
@param[out] p_hardening_key_length  - length of the key.

@retval     VGC_DRM_STATUS_OK               - the hardening key length was returned
@retval     VGC_DRM_STATUS_NOT_SUPPORTED    - the hardening key requested isn't supported
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval     VGC_DRM_STATUS_FAIL             - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_GetKeyLength(VGC_DRM_HANDLE obj_handle,  VGC_DRM_HARDENING_KEY_TYPE hardening_key_type, OUT uint32_t *p_hardening_key_length);

/*===========================================================================*/
/**  @brief This function return a hardening key for external use according to the hardening_key_type.
            this function should be called only after a successful call to \ref VGC_DRM_PrepareHardeningService.
            NOTE: not all hardening keys will be available via this API.
@param[in]  obj_handle             - a Hardening object handle.
@param[in]  hardening_key_type     - the type of hardening key to retrieve. the key must be a value from \ref VGC_DRM_HARDENING_KEY_TYPE
@param[out] p_hardening_data       - the hardening key.
@param[in]  hardening_data_length  - length of the hardening key to retrieve.

@retval     VGC_DRM_STATUS_OK                       - the hardening key was returned.
@retval     VGC_DRM_STATUS_NOT_SUPPORTED            - the hardening key requested isn't supported
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND         - the object does not exist.
@retval     VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE - the length of the hardening key buffer is to small
@retval     VGC_DRM_STATUS_FAIL                     - in any other failure case.
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_GetKey(VGC_DRM_HANDLE obj_handle,  VGC_DRM_HARDENING_KEY_TYPE hardening_key_type, OUT uint8_t *p_hardening_key,  uint32_t hardening_key_length);

/*===========================================================================*/
/**  @brief This function signs data using a algorithm and key associated with the objects service.
            this function should be called only after a successful call to \ref VGC_DRM_PrepareHardeningService.
@param[in]  obj_handle       - a Hardening object handle.
@param[in]  key_type         - key to use for this operation. the key must be a value from \ref VGC_DRM_HARDENING_KEY_TYPE
@param[in]  p_data           - data to sign
@param[in]  data_len         - length of data to sign in bytes
@param[out] p_signature      - buffer allocated by caller to contain signature
@param[in]  signature_len    - length of signature buffer in bytes

@retval     VGC_DRM_STATUS_OK                       - buffer signed successfully
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND         - the object does not exist
@retval     VGC_DRM_STATUS_NOT_SUPPORTED            - the key_type to use isn't supported
@retval     VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE - the length of the signature buffer is to small
@retval     VGC_DRM_STATUS_FAIL                     - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SignData(VGC_DRM_HANDLE obj_handle,  VGC_DRM_HARDENING_KEY_TYPE key_type,  uint8_t const *p_data,  uint32_t data_len, OUT uint8_t *p_signature,  uint32_t signature_len);

/*===========================================================================*/
/**  @brief This function verifies a signature. this is done by signing a data buffer using a algorithm and key associated with the objects service and
            then comparing it to the input signature.
            this function should be called only after a successful call to \ref VGC_DRM_PrepareHardeningService.
@param[in]  obj_handle       - a Hardening object handle.
@param[in]  key_type         - key to use for this operation. the key must be a value from \ref VGC_DRM_HARDENING_KEY_TYPE
@param[in]  p_data           - data to sign
@param[in]  data_len         - length of data to sign in bytes
@param[in]  p_signature      - signature to verify
@param[in]  signature_len    - length of signature buffer in bytes
@param[out] p_signature_ok   - boolean with signature check result. true if the length and content of the calculated signature match the provided signature.

@retval     VGC_DRM_STATUS_OK               - signature check was completed
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval     VGC_DRM_STATUS_NOT_SUPPORTED    - the key_type to use isn't supported
@retval     VGC_DRM_STATUS_FAIL             - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_VerifyData(VGC_DRM_HANDLE obj_handle,
        VGC_DRM_HARDENING_KEY_TYPE key_type,
        uint8_t const *p_data,
        uint32_t data_len,
        uint8_t const *p_signature,
        uint32_t signature_len,
        OUT uint32_t *p_signature_ok);

/*===========================================================================*/
/**  @brief This function encrypts a buffer using an algorithm and key associated with the objects service. Cipher data size may be
            longer then the plain text data if encryption algorithm requires padding. this function should be called only after a
            successful call to \ref VGC_DRM_PrepareHardeningService.
@param[in]  obj_handle        - a Hardening object handle.
@param[in]  key_type          - key to use for this operation. this will be used if the service has more then one key
                                associated with this operation. The key must be a value from \ref VGC_DRM_HARDENING_KEY_TYPECan be \ref HARDENING_KEY_INVALID if the service only has a
                                single key the key must be a value from \ref HARDENING_KEY_TYPE.
@param[in]  p_clear_data      - data to encrypt
@param[in]  clear_data_len    - length of data to encrypt in bytes
@param[in]  iv                - initialization vector, can be NULL. If iv is NULL and crypto algorithm requires an IV DRM return VGC_DRM_STATUS_INVALID_REQUEST.
@param[out] p_cipher_data     - encrypted data buffer to be provided by the caller. size of the buffer MUST be
                                \ref HARDENING_ENCRYPTION_BLOCK_SIZE greater then the data_len.
@param[in/out]  p_cipher_len  - in: length of data to encrypt in bytes, out: actual length of cipher data in bytes.

@retval     VGC_DRM_STATUS_OK                       - successful
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND         - the object does not exist
@retval     VGC_DRM_STATUS_NOT_SUPPORTED            - the key_type to use isn't supported
@retval     VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE - the length of the cipher data buffer is to small
@retval     VGC_DRM_STATUS_INVALID_REQUEST          - the IV is NULL when crypto algorithm needs it
@retval     VGC_DRM_STATUS_FAIL                     - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_EncryptData(VGC_DRM_HANDLE obj_handle,  VGC_DRM_HARDENING_KEY_TYPE key_type,  uint8_t const *p_clear_data, uint32_t clear_data_len, uint8_t const iv[VGC_DRM_HARDENING_IV_SIZE], IN_OUT uint8_t *p_cipher_data, OUT uint32_t *p_cipher_len);

/*===========================================================================*/
/**  @brief This function decrypts a buffer using an algorithm and key associated with the objects service.
            this function should be called only after a successful call to \ref VGC_DRM_PrepareHardeningService.
@param[in]     obj_handle       - a Hardening object handle.
@param[in]     key_type         - key to use for this operation. This will be used if the service has more then one key
                                  associated with this operation. Can be \ref HARDENING_KEY_INVALID if the service only has a
                                  single key the key must be a value from \ref HARDENING_KEY_TYPE.
@param[in]     p_cipher_data    - encrypted data
@param[in]     cipher_data_len  - length of data to decrypt in bytes.
@param[in]     iv               - initialization vector, can be NULL. If iv is NULL and crypto algorithm requires an IV DRM return VGC_DRM_STATUS_INVALID_REQUEST.
@param[out]    p_clear_data     - data decrypted buffer to be provided by the caller. length should be the same as p_cipher_data.
@param[in/out] p_clear_data_len - in: length of the buffer to contain the decrypted data (minimum the size of the cipher) in bytes
                                  out:length of the decrypted data (data_length - padding)in bytes.

@retval     VGC_DRM_STATUS_OK                       - successful
@retval     VGC_DRM_STATUS_OBJECT_NOT_FOUND         - the object does not exist
@retval     VGC_DRM_STATUS_NOT_SUPPORTED            - the key_type to use isn't supported
@retval     VGC_DRM_STATUS_INSUFFICIENT_BUFFER_SIZE - the length of the clear data buffer is to small
@retval     VGC_DRM_STATUS_INVALID_REQUEST          - the IV is NULL when crypto algorithm needs it
@retval     VGC_DRM_STATUS_FAIL                     - in any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_DecryptData(VGC_DRM_HANDLE obj_handle,  VGC_DRM_HARDENING_KEY_TYPE key_type, uint8_t const *p_cipher_data, uint32_t cipher_data_len, uint8_t const iv[VGC_DRM_HARDENING_IV_SIZE], OUT uint8_t *p_clear_data, IN_OUT uint32_t *p_clear_data_len);

/*===========================================================================*/
/**  @brief SetContentProperties method of the hardening class.
used to set parameters required for processing content chunk. Should be called at least once, before the first call to VGC_DRM_HARDENING_HardwareDecrypt or
any other 3rd party content processing API. VGC saves the parameters for any later chunk processing.
Client should not call this routine while content processing is in progress. This method is synchronous.

@param[in] obj_handle - handle of the content object.
@param[in] params  -  parameters that should be used to process the chunk.

@retval #VGC_DRM_STATUS_OK if chunk processing is possible, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SetContentProperties(VGC_DRM_HANDLE obj_handle, VGC_DRM_HARDENING_CONTENT_PARAMS *params);

/*===========================================================================*/
/**  @brief This function is an optional API that only needs to be used in a platform with CDI where
            the intermediate memory for content processing must be owned by a contiguous memory device [CMD].
            It allows setting the CMD device instance; the pointer to the buffer and the size of the buffer.
            Typically an intermediate buffer would be needed when the content is encrypted with a third-party
            DRM using a CENC sub-sample encryption scheme, and the sub-samples must be gathered into an
            intermediate buffer by VGDRM before decrypting with the Crypto DMA device.
            This is used in Widevine hardening service and must be called in CDI before the Widevine application
            runs. The middleware must not deallocate the memory until after the hardening object is destroyed
            which must only occur after the Widevine application is closed. In order to support simultaneous
            decryption of multiple streams, it is possible to call the API multiple times, on the same object,
            each time passing a different buffer. In this case, the CDM device instance can be the same for
            each buffer. This function is synchronous. It should not be called simultaneously from multiple threads.

@param[in] obj_handle            - handle of a hardening object.
@param[in] p_intermediate_buffer - pointer to a structure containing parameters for the intermediate buffer.

@retval #VGC_DRM_STATUS_OK if the intermediate buffer was set successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DRM_STATUS_OUT_OF_RESOURCES if there was not enough resources to set the buffer, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SetIntermediateBuffer(VGC_DRM_HANDLE obj_handle,
        const VGC_DRM_HARDENING_INTERMEDIATE_BUFFER *p_intermediate_buffer);

/*===========================================================================*/
/**  @brief This function is used to set a 16-byte clear key to the driver key-table to be subsequently used to decrypt
            using the cryptoDMA driver.
            This function should be called only after a successful call to \ref VGC_DRM_PrepareHardeningService.
            NOTE: The implementation of VGC_DRM_HARDENING_HardwareDecrypt, VGC_DRM_HARDENING_SetClearKey and
            VGC_DRM_HARDENING_UnsetClearKey have a common locking semaphore. This means that at any given time
            only a single call to one of the API`s can execute.
@param[in]  obj_handle   - a hardening object handle
@param[in]  algorithm    - the algorithm to use. The possible values are defined in \ref VGC_DRM_ALGORITHM_TYPE
@param[in]  p_clear_key  - a pointer to the 16-byte clear key to be set
@param[out] p_key_handle - a handle that represents the key in the key table

@retval VGC_DRM_STATUS_OK               - successful
@retval VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval VGC_DRM_STATUS_INVALID_REQUEST  - an invalid parameter was detected
@retval VGC_DRM_STATUS_FAIL             - on any other failure
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SetClearKey(VGC_DRM_HANDLE obj_handle,
        VGC_DRM_ALGORITHM_TYPE algorithm,
        IN_ARRAY uint8_t const *p_clear_key,
        OUT uint32_t *p_key_handle);

/*===========================================================================*/
/**  @brief This function is used to remove a key from the driver key-table that was set for decryption
            using the cryptoDMA driver. This function should be called only after a successful call to
            \ref VGC_DRM_HARDENING_SetClearKey.
            NOTE: The implementation of VGC_DRM_HARDENING_HardwareDecrypt, VGC_DRM_HARDENING_SetClearKey and
            VGC_DRM_HARDENING_UnsetClearKey have a common locking semaphore. This means that at any given time
            only a single call to one of the API`s can execute.
@param[in]  obj_handle - a hardening object handle
@param[in]  key_handle - a handle that represents the key in the key table that was set in a call to
                         \ref VGC_DRM_HARDENING_SetClearKey

@retval VGC_DRM_STATUS_OK               - successful
@retval VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval VGC_DRM_STATUS_INVALID_REQUEST  - the key handle is invalid
@retval VGC_DRM_STATUS_FAIL             - on any other failure

===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_UnsetClearKey(VGC_DRM_HANDLE obj_handle, uint32_t key_handle);

/*===========================================================================*/
/**  @brief This function decrypts data using the cryptoDMA engine with the key that is referenced by the
            provided key handle. This function should be called after a successful call to
            \ref VGC_DRM_HARDENING_SetClearKey.
            NOTE: The implementation of VGC_DRM_HARDENING_HardwareDecrypt, VGC_DRM_HARDENING_SetClearKey and
            VGC_DRM_HARDENING_UnsetClearKey have a common locking semaphore. This means that at any given time
            only a single call to one of the API`s can execute.
            NOTE: This function does not support any padding scheme. It is deprecated in favor of
            VGC_DRM_HARDENING_GenericHardwareDecrypt
@param[in]  obj_handle     - a hardening object handle
@param[in]  key_handle     - a handle that represents the key in the key table that was set in a call to
                             \ref VGC_DRM_HARDENING_SetClearKey
@param[in]  p_ciphertext   - the encrypted data
@param[in]  ciphertext_len - when the algorithm is AES-CBC, it must be a multiple of the block size which is 16 bytes
@param[in]  iv             - the initialization vector. When the algorithm is AES-CTR, this is expected to be the
                             counter value for the first block to decrypt
                             In order to support progressive decryption of content, the implementation will save
                             the IV [CBC] or counter [CTR] for decryption of the next content fragment, and will use
                             this value when the IV argument is NULL. Therefore the caller must provide the IV
                             when starting decryption, but can pass a NULL for subsequent fragments. An error will
                             be returned in the case that the IV argument is NULL and the implementation does not
                             have a value saved.
@param[out] p_cleartext    - a pointer to a data buffer for the clear data. The size of the buffer must be at least
                             equal to the size of the encrypted data. For in-place decryption, the pointer may point
                             to the memory containing the encrypted data. It is assumed that the DMA engine supports
                             in-place decryption. An error will be returned in case the DMA engine does not support
                             in-place decryption

@retval VGC_DRM_STATUS_OK               - successful
@retval VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval VGC_DRM_STATUS_INVALID_REQUEST  - an invalid parameter was detected
@retval VGC_DRM_STATUS_NOT_SUPPORTED    - in-place DMA is not supported
@retval VGC_DRM_STATUS_FAIL             - on any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_HardwareDecrypt(VGC_DRM_HANDLE obj_handle,
        uint32_t key_handle,
        IN_ARRAY uint8_t const *p_ciphertext,
        uint32_t ciphertext_len,
        IN_ARRAY uint8_t const iv[VGC_DRM_HARDENING_IV_SIZE],
        OUT_ARRAY uint8_t *p_cleartext);

/*===========================================================================*/
/**  @brief This function decrypts data using the cryptoDMA engine with the key that is referenced by the
            provided key handle. This function should be called after a successful call to
            \ref VGC_DRM_HARDENING_SetClearKey.
            NOTE: The implementation of VGC_DRM_HARDENING_GenericHardwareDecrypt, VGC_DRM_HARDENING_SetClearKey
            and VGC_DRM_HARDENING_UnsetClearKey have a common locking semaphore. This means that at any given time
            only a single call to one of the API`s can execute.
            NOTE: This function replaces VGC_DRM_HARDENING_HardwareDecrypt for all new projects
@param[in]  obj_handle      - a hardening object handle
@param[in]  key_handle      - a handle that represents the key in the key table that was set in a call to
                              \ref VGC_DRM_HARDENING_SetClearKey
@param[in]  p_ciphertext    - the encrypted data
@param[in]  ciphertext_len  - when the algorithm is AES-CBC, it must be a multiple of the block size which is 16 bytes
@param[in]  iv              - the initialization vector. When the algorithm is AES-CTR, this is expected to be the
                              counter value for the first block to decrypt.
                              In order to support progressive decryption of a content sample, the implementation will
                              save the IV [CBC] or counter [CTR] for decryption of the next sub-sample, and will use
                              this value when the sub-sample flag VGC_DRM_SUBSAMPLE_FLAGS_FIRST is not set. An error will
                              be returned in the case that the VGC_DRM_SUBSAMPLE_FLAGS_FIRST is not set and the
                              implementation does not have a value saved.
@param[in]  subsample_flags - Flags applicable to the current sub-sample being decrypted. The sub-sample flag
                              VGC_DRM_SUBSAMPLE_FLAGS_FIRST must be set when the content to be decrypted is the first
                              sub-sample in a sample. The VGC_DRM_SUBSAMPLE_FLAGS_LAST must be set when the content to
                              be decrypted is the last sub-sample in a sample. Both flags must be set when the content
                              to be decrypted is the full sample
                              See \ref VGC_DRM_SUBSAMPLE_FLAGS
@param[out] p_cleartext     - a pointer to a data buffer for the clear data. The size of the buffer must be at least
                              equal to the size of the encrypted data. For in-place decryption, the pointer may point
                              to the memory containing the encrypted data. It is assumed that the DMA engine supports
                              in-place decryption. An error will be returned in case the DMA engine does not support
                              in-place decryption
@param[out] cleartext_len   - the length of the clear data. For algorithms VGC_DRM_ALGORITHM_TYPE_AES_CTR and
                              VGC_DRM_ALGORITHM_TYPE_AES_CBC, the length will be the same as for the cipher text.
                              For VGC_DRM_ALGORITHM_TYPE_AES_CBC_PKCS7, the length is the actual length without padding.
                              In this case, padding only applies when the sub-sample flag
                              VGC_DRM_SUBSAMPLE_FLAGS_LAST is set.

@retval VGC_DRM_STATUS_OK               - successful
@retval VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval VGC_DRM_STATUS_INVALID_REQUEST  - an invalid parameter was detected
@retval VGC_DRM_STATUS_NOT_SUPPORTED    - in-place DMA is not supported
@retval VGC_DRM_STATUS_FAIL             - on any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_GenericHardwareDecrypt(VGC_DRM_HANDLE obj_handle,
        uint32_t key_handle,
        IN_ARRAY uint8_t const *p_ciphertext,
        uint32_t ciphertext_len,
        IN_ARRAY uint8_t const iv[VGC_DRM_HARDENING_IV_SIZE],
        uint32_t subsample_flags,
        OUT_ARRAY uint8_t *p_cleartext,
        uint32_t *p_cleartext_len);

/*===========================================================================*/
/**  @brief Function prototype for the analog output restrictions callback.
@param[in]  restriction       - The  analog output restriction that the device must apply.
                                See \ref VGC_DRM_ANALOG_OUTPUT_RESTRICTION_TYPES
@param[in]  restriction_value - An integer value associated with the restriction.
                                The CGMS-A value that needs to be applied when the restriction is \ref VGC_DRM_ANALOG_RESTRICTION_APPLY_CGMSA
===============================================================================================================*/
typedef void VGC_DRM_HARDENING_AnalogRestrictionNotify(uint32_t restriction, uint32_t restriction_value);

/*===========================================================================*/
/**  @brief This function sets the callback function for notification of an analog output restriction.

@param[in]  obj_handle - Handle of the object for which the notification function is to be set
@param[in]  p_notify   - Pointer to the VGC_DRM_HARDENING_AnalogRestrictionNotify function.
                         Calling with a NULL pointer would cause a notification function, that was previously set, to be removed

@retval #VGC_DRM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DRM_STATUS_OBJECT_NOT_FOUND if an invalid object handle was passed, or
@retval #VGC_DRM_STATUS_FAIL if the operation failed.
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SetAnalogRestrictionNotify(VGC_DRM_HANDLE obj_handle, VGC_DRM_HARDENING_AnalogRestrictionNotify *p_notify);

/*===========================================================================*/
/**  @brief This function sets the HDCP capability of the device.
            The HDCP version is the maximum value that the device can enforce.
            For example, when HDCP version 1.4 is supported, the major version would be 1, and the minor version would be 4
@param[in]  obj_handle             - A hardening object handle
@param[in]  hdcp_capability_flags  - Flags that describe the HDCP capability of the device
                                     See \ref VGC_DRM_HDCP_CAPABILITY_FLAGS
@param[in]  max_hdcp_major_version - The major number of the maximum HDCP version supported by the device.
                                     The value is only relevant if HDCP is supported
@param[in]  max_hdcp_minor_version - The minor number of the maximum HDCP version supported by the device.
                                     The value is only relevant if HDCP is supported

@retval VGC_DRM_STATUS_OK               - successful
@retval VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval VGC_DRM_STATUS_FAIL             - on any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SetHdcpCapability(VGC_DRM_HANDLE obj_handle,
        uint32_t hdcp_capability_flags,
        uint32_t max_hdcp_major_version,
        uint32_t max_hdcp_minor_version);

/*===========================================================================*/
/**  @brief This function sets the analog capability of the device as a set of flags.
@param[in]  obj_handle              - A hardening object handle
@param[in]  analog_capability_flags - Flags that describe the analog capability of the device
                                      See \ref VGC_DRM_ANALOG_CAPABILITY_FLAGS

@retval VGC_DRM_STATUS_OK               - successful
@retval VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval VGC_DRM_STATUS_FAIL             - on any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SetAnalogCapability(VGC_DRM_HANDLE obj_handle,
        uint32_t analog_capability_flags);

/*===========================================================================*/
/**  @brief This function sets the HDCP status of the device. The HDCP version is minimum value of all HDCP outputs
            currently negotiated for output by the device, whether this be HDMI, or wireless or something else.
            For example, when HDCP version 1.4 is used, the major version would be 1, and the minor version would be 4
@param[in]  obj_handle                 - A hardening object handle
@param[in]  current_state              - Whether HDCP is engaged or not. See \ref VGC_DRM_HDCP_STATE
@param[in]  current_hdcp_major_version - The major number of the minimum HDCP version currently used by the device.
                                         The value is only relevant if the state is VGC_DRM_HDCP_STATE_ENGAGED
@param[in]  current_hdcp_minor_version - The minor number of the minimum HDCP version currently used by the device.
                                         The value is only relevant if the state is VGC_DRM_HDCP_STATE_ENGAGED
@param[in]  current_srm_version        - The current version of HDCP SRM file loaded by the HDCP driver.
                                         The value is only relevant if HDCP SRM update is supported
                                         See \ref VGC_DRM_HDCP_CAPABILITY_FLAGS

@retval VGC_DRM_STATUS_OK               - successful
@retval VGC_DRM_STATUS_OBJECT_NOT_FOUND - the object does not exist
@retval VGC_DRM_STATUS_FAIL             - on any other failure case
===============================================================================================================*/
VGC_DRM_STATUS VGC_DRM_HARDENING_SetHdcpStatus(VGC_DRM_HANDLE obj_handle,
        uint32_t current_state,
        uint32_t current_hdcp_major_version,
        uint32_t current_hdcp_minor_version,
        uint32_t current_srm_version);

/** @}
*  @cond End of VGC_DRM_FUNCTIONS group belonging @endcond
**/
#ifdef __cplusplus
}
#endif
#endif //VGC_DRM_HARDENING
