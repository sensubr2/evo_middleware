/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef AVCU_CDM_API_H_
#define AVCU_CDM_API_H_

#include "system_exception.h"
#include "systemobject.h"
#include "systemlocator.h"

#define AVCU_CDM_API_ID (8) /*!< @brief File id for avcu_api.h for creating specific statuses */

typedef void(*AVCU_CDM_API_SESSION_CB_FUNC) (void);

/** Error status definitions for entire AVCU components. Values are explicit and
in hexadecimal for easy reference when appear in DIAG traces. */
#ifndef AVCU_CDM_COMP_ID
#define AVCU_CDM_COMP_ID (100U)
#endif
#define AVCU_CDM_ERR_STAT(val, severity) (SYSTEM_MAKE_COMPONENT_STATUS(AVCU_CDM_COMP_ID, AVCU_CDM_API_ID, (severity), (val))) /*!< @brief RMF return status values */

/** @brief AVCU_CDM_API success return values. */
#define AVCU_CDM_API_STATUS_OK              (SYSTEM_MAKE_COMPONENT_STATUS(AVCU_CDM_COMP_ID, AVCU_CDM_API_ID, SEVERITY_NONE,0))

/** @brief AVCU_CDM_API failure return values. */
#define AVCU_CDM_API_STATUS_ERROR                           AVCU_CDM_ERR_STAT(0x1U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_NOT_SUPPORTED                   AVCU_CDM_ERR_STAT(0x2U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_IO_ERROR                        AVCU_CDM_ERR_STAT(0x3U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_OS_FAILURE                      AVCU_CDM_ERR_STAT(0x4U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_OS_TIMEOUT                      AVCU_CDM_ERR_STAT(0x5U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_QUOTA_EXCEEDED                  AVCU_CDM_ERR_STAT(0x6U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_KEYSYSTEM_NOT_SUPPORTED         AVCU_CDM_ERR_STAT(0x7U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_KEY_NOT_SUPPORTED               AVCU_CDM_ERR_STAT(0x8U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_DRM_LICENSE_EXPIRED             AVCU_CDM_ERR_STAT(0x9U, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_DRM_LICENSE_NOT_FOUND           AVCU_CDM_ERR_STAT(0xAU, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_DRM_LICENSE_REALTIME_EXPIRED    AVCU_CDM_ERR_STAT(0xBU, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_DRM_RIGHTS_NOT_AVAILABLE        AVCU_CDM_ERR_STAT(0xCU, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_DRM_LIC_KEY_DECODE_FAILURE      AVCU_CDM_ERR_STAT(0xDU, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_DRM_COPY_PROTECTION_FAILURE     AVCU_CDM_ERR_STAT(0xEU, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_KEY_DOWNLOAD_FAILED             AVCU_CDM_ERR_STAT(0xFU, SEVERITY_SEVERE)
#define AVCU_CDM_API_STATUS_SESSION_AVAILABLE               AVCU_CDM_ERR_STAT(0x10U, SEVERITY_SEVERE)

/* Default license type */
#define AVCU_CDM_LICENSE_TYPE_DEFAULT       0xFF

/* Defined to 3 because we can have atmost 3 CDM instances active at the same time (Main, PiP, Split screen (if supported)) */
#define MAX_NUMBER_OF_CDM_INSTANCES 3U

/* Support upto 10 simultaneous decrypter sessions */
#define MAX_CDM_DECRYPTER_SESSION   30U

typedef enum  {
/*0*/    AVCU_CDM_API_EventType_UNDEF,
/*1*/    AVCU_CDM_API_EventType_KeyMessage,
/*2*/    AVCU_CDM_API_EventType_KeyReady,
/*3*/    AVCU_CDM_API_EventType_KeyError,
/*4*/    AVCU_CDM_API_EventType_ProvisionMessage,
/*5*/    AVCU_CDM_API_EventType_ProvisioningFetchError,
/*6*/    AVCU_CDM_API_EventType_ProvisioningUpdateError,
/*7*/    AVCU_CDM_API_EventType_LicenseFetchError,
/*8*/    AVCU_CDM_API_EventType_ServiceCertificateRequest,
/*9*/    AVCU_CDM_API_EventType_ServiceCertificateError,
/*10*/   AVCU_CDM_API_EventType_DownloadKey,
/*11*/   AVCU_CDM_API_EventType_LicenseRequestCancelled,
/*12*/   AVCU_CDM_API_EventType_LAST_VALUE
}AVCU_CDM_API_EventType;

typedef struct ACVU_CDM_RAW_DATA_TYPE_Tag
{
    uint8_t     *pData;
    uint32_t    size;
} ACVU_CDM_RAW_DATA;

typedef struct
{
    uint8_t inPlaceSupported;
    uint32_t blockSizeMin;
    uint32_t blockSizeMax;
    uint32_t blockSizeStep;
    uint32_t blockAddressAlignment;
} AVCU_CDM_API_SESSION_DECRYPTION_PARAMS;

typedef enum  {
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_TURN_SECURE_STOP            = 0U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_IS_SUPPORT_SERCURE_STOP     = 1U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_COMMIT_SECURE_STOP          = 2U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_SECURE_STOP             = 3U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_RESET_SECURE_STOPS          = 4U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_SECURE_STOP_IDs         = 5U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_DRM_STORE_HASH          = 6U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_GET_KEY_STORE_HASH          = 7U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_DELETE_DRM_STORE            = 8U,
    AVCU_CDM_API_SECURE_STOP_ServiceType_DRM_DELETE_KEY_STORE            = 9U
}AVCU_CDM_API_SECURE_STOP_ServiceType;

/* Subsample type : First or last Subsample */
typedef enum  AVCU_CDM_API_SUBSAMPLE_TYPE_tag {
    AVCU_CDM_API_SUBSAMPLE_TYPE_INTERMEDIATE    = 0U,
    AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST           = 1U,
    AVCU_CDM_API_SUBSAMPLE_TYPE_LAST            = 2U,
    AVCU_CDM_API_SUBSAMPLE_TYPE_FIRST_AND_LAST  = 3U
}AVCU_CDM_API_SUBSAMPLE_TYPE;

/* Subsample Information : Used for AVCU_CDM_API_DecryptSubSampleData */
typedef struct AVCU_CDM_API_SUBSAMPLE_INFO_tag
{
    AVCU_CDM_API_SUBSAMPLE_TYPE sample_type;
    bool                        is_clear;
    bool                        is_video;
    bool                        is_secure;
    uint32_t                    SecureRegionOffset;
    uint32_t                    output_length;
    uint32_t                    block_offset;
} AVCU_CDM_API_SUBSAMPLE_INFO;

/* Information : Used for AVCU_CDM_API_SetServiceCertificate */
typedef struct AVCU_CDM_API_SERVICE_CERT_INFO
{
    ACVU_CDM_RAW_DATA serviceCertificateData;
} AVCU_CDM_API_SERVICE_CERT_INFO;

typedef struct AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA
{
    AVCU_CDM_API_EventType pEventType;
    uint32_t errorCode; /*It have http error or cdm status error code.It is valid only in case of AVCU_CDM_API_EventType_ServiceCertificateError*/
} AVCU_CDM_API_SERVICE_CERT_RESPONSE_DATA;

/** @brief Handle to the CDM Instance */
typedef uint32_t    AVCU_CDM_API_INSTANCE_HANDLE;
typedef uint32_t    AVCU_CDM_API_DECRYPTER_HANDLE;
#define AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL         (0xFFFFFFFFU)   /*!< @brief Illegal handle. */

typedef void (* AVCU_CDM_API_SessionCallback)(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                const void *userData,
                                                AVCU_CDM_API_EventType eventType,
                                                const uint8_t *eventData,
                                                uint32_t eventLen);

typedef void (* AVCU_CDM_API_SecureStopCallback)(
                                                uint32_t  miscValue,
                                                const void *userData,
                                                AVCU_CDM_API_SECURE_STOP_ServiceType serviceType,
                                                const uint8_t *eventData,
                                                uint32_t eventLen);

/** @brief License error callback
 *
 * @param[in] cdmInstanceHandle - CDM instance this notification has been sent for.
 * @param[in] exception         - Error reason.
 * @param[in] objectHandle      - Object conveying additional data associated with the error. This must be released with SYSTEMOBJECT_Delete()
 *                                once client is done with the object.
 */
typedef void (* AVCU_CDM_API_InstanceCallback)(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                               SYSTEM_EXCEPTION_Type exception,
                                               SYSTEMOBJECT_HANDLE objectHandle);

/**  @brief Initialize the CDM interface.
 *  @retval #AVCU_API_STATUS_OK if completed successfully
 *  @retval #AVCU_API_STATUS_ERROR if failed
 */
SYSTEM_STATUS   AVCU_CDM_API_Init(void);

/**  @brief Terminate the CDM interface.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   AVCU_CDM_API_Term(void);


/** @brief Create a CDM instance. This is a synchronous API.
 *  @param[in]  avcuSessionHandle handle for AVCU session
 *  @param[out] pCdmInstanceHandle handle to the new CDM instance
 *  @param[in] instanceCallback callback handler that will be notified of licence
 *      error / status notifications.
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS   AVCU_CDM_API_CreateInstance(uint32_t avcuSessionHandle,
                                            AVCU_CDM_API_INSTANCE_HANDLE *pCdmInstanceHandle,
                                            AVCU_CDM_API_InstanceCallback instanceCallback);

/** @brief Destroy a CDM instance. This is a synchronous API.
 *  @param[in] cdmInstanceHandle handle to the CDM instance to be destroyed
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_API_DestroyInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle);

/** @brief Destroy a CDM instance & associated resource
 *  @param[in] avcuSessionHandle handle of AVCU session
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 */
SYSTEM_STATUS AVCU_CDM_Server_CleanUp (uint32_t sessionHandle);

/** @brief Set AVCU session.
 *  @param[in] cdmInstanceHandle handle of CDM instance
 *  @param[in] avcuSessionHandle handle of AVCU session (Valid AVCU session handle: To set
 *                                                  AVCU_API_SESSION_HANDLE_ILLEGAL: To unset)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_API_SetAVCUSession(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                            uint32_t avcuSessionHandle);

/** @brief Set AVCU session callback.
 *  @param[in] cdmInstanceHandle handle of CDM instance
 *  @param[in] userData            - User Data
 *  @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 */

SYSTEM_STATUS AVCU_CDM_API_RegisterSessionCallback(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                       void *userData,
                                       AVCU_CDM_API_SessionCallback
                                       sessionCallback);

/** @brief Create a CDM decrypter  instance for the corresponding CDM instance. This is a synchronous API.
 *  @param[in] cdmInstanceHandle handle to the CDM instance
 *  @param[in] mediaKeySystem - Media Key system
 *  @param[in] initData - Initialization data consists of container-specific data used for Key Request generation
 *  @param[in] initDataLen - Size of the initialization data
 *  @param[in] appData - Carries application-specific data with the Key Request
 *  @param[in] appDataLen - Size of the app data
 *  @param[out] pCdmDecrypterHandle handle to the CDM decrypter instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_API_CreateDecrypterInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                    const uint8_t *mediaKeySystem,
                                                    const uint8_t *initData,
                                                    uint32_t    initDataLen,
                                                    const uint8_t *appData,
                                                    uint32_t    appDataLen,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle);

/**
 * @brief Generate a key request.
 *
 * CDM Decrypter shall request the Key system for a license using the Key Ids in the initData.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] ui8LDL              - Limited Duration License - whether the license request is limitted or standard
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 * @retval #PLAYER_API_STATUS_OK returned
 * @retval #PLAYER_API_STATUS_NOT_IMPLEMENTED
 * @retval #PLAYER_API_STATUS_FAILURE on a failure.
 */

SYSTEM_STATUS AVCU_CDM_API_GenerateKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                       uint8_t ui8LDL,
                                       const void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback);

/**
 * @brief Service Certificate Update request.
 * Service certificate needs to be set with CDM.Also CDM Decrypter shall request the Key system for a
 * license using the Key Ids in the initData.Currently it is supported only for widevine.
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 * @param[in] httpCode            - Incase server return http error response.
 * @param[in] serviceCertificateInfo - It contains the service certicate which needs to be set to CDM.
 * @retval #AVCU_CDM_API_STATUS_OK returned on sucess
 * @retval #AVCU_CDM_API_STATUS_ERROR on a failure.
 */

SYSTEM_STATUS AVCU_CDM_API_UpdateServiceCert( AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                              AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                             AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                             uint32_t httpCode);

/**
 * @brief Service Certificate Set request
 * Service certificate needs to be set with CDM. Currently it is supported only for widevine.
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 * @param[in] serviceCertificateInfo - It contains the service certicate which needs to be set to CDM.
 * @retval #AVCU_CDM_API_STATUS_OK returned on sucess
 * @retval #AVCU_CDM_API_STATUS_ERROR on a failure.
 */

SYSTEM_STATUS AVCU_CDM_API_SetServiceCert(
                                          AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                          AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo);
 /**
 * @brief Update the povisioning response received as a response to the provisioning request.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] provisionResponseData - Provisioning Response data to be used by CDM for acquring license challenge
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 * @param[in] responseDataLen - Size of the response data
 * @retval #AVCU_CDM_API_STATUS_OK returned
 * @retval #AVCU_CDM_API_STATUS_ERROR on a failure.
 */
SYSTEM_STATUS AVCU_CDM_API_ProvisionResponseUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                          AVCU_CDM_API_SessionCallback sessionCallback,
                                          const uint8_t *provisionResponseData,
                                          uint32_t    provisionResponseDataLen);

/**
 * @brief Update the key  received as a response to the key request.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] licenseResponseData - License Response data (key, policy) to be used by CDM for decryption
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 * @param[in] responseDataLen - Size of the response data
 * @retval #PLAYER_API_STATUS_OK returned
 * @retval #PLAYER_API_STATUS_NOT_IMPLEMENTED
 * @retval #PLAYER_API_STATUS_FAILURE on a failure.
 */
SYSTEM_STATUS AVCU_CDM_API_MediaKeyUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                          AVCU_CDM_API_SessionCallback sessionCallback,
                                          const uint8_t *licenseResponseData,
                                          uint32_t    responseDataLen);

/**
 * @brief Close the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * should not be released or cleared.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @retval #PLAYER_API_STATUS_OK returned
 * @retval #PLAYER_API_STATUS_NOT_IMPLEMENTED
 * @retval #PLAYER_API_STATUS_FAILURE on a failure.
 */
SYSTEM_STATUS AVCU_CDM_API_MediaKeyClose(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle);

/**
 * @brief Remove the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * shall now be removed.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @retval #PLAYER_API_STATUS_OK returned
 * @retval #PLAYER_API_STATUS_NOT_IMPLEMENTED
 * @retval #PLAYER_API_STATUS_FAILURE on a failure.
 */
SYSTEM_STATUS AVCU_CDM_API_MediaKeyRemove(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
            const void *userData,
            AVCU_CDM_API_SessionCallback sessionCallback );

/**
 * @brief Get the AVCU_CDM instance associated with an AVCU session handle
 * @param[in] avcuSessionHandle the AVCU session handle to match an AVCU_CDM instance with
 * @retval AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL if the AVCU session handle is not matched
 * @retval A valid AVCU_CDM instance handle if the AVCU session handle is matched
 */
AVCU_CDM_API_INSTANCE_HANDLE AVCU_CDM_API_GetInstanceHandleForAvcuSession(uint32_t avcuSessionHandle);

/** @brief Decrypt data for the AVCU session
 *  @param[in]  avcuSessionHandle - AVCU session handle
 *  @param[in]  kid               - Key id for sample to be decrypted
 *  @param[in]  pCiphertext       - encrypted data
 *  @param[in]  CiphertextLen     - encrypted data length
 *  @param[in]  iv                - initialization vector for sample
 *  @param[out] pCleartext        - pointer clear text (decrypted data)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS AVCU_CDM_API_DecryptData( uint32_t                    avcuSessionHandle,
                                        const ACVU_CDM_RAW_DATA     *kid,
                                        uint8_t               *pCiphertext,
                                        const uint32_t              CiphertextLen,
                                        const ACVU_CDM_RAW_DATA     *iv,
                                        uint8_t                     *pCleartext);

/** @brief Decrypt subsample data for the AVCU session
 *  @param[in]  avcuSessionHandle - AVCU session handle
 *  @param[in]  kid               - Key id for sample to be decrypted
 *  @param[in]  pCiphertext       - encrypted data
 *  @param[in]  CiphertextLen     - encrypted data length
 *  @param[in]  iv                - initialization vector for sample
 *  @param[in]  subsample_info    - subsample info : first/ last sample, clear/encrypted
 *  @param[out] pCleartext        - pointer clear text (decrypted data)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS AVCU_CDM_API_DecryptSubSampleData( uint32_t                    avcuSessionHandle,
                                        const ACVU_CDM_RAW_DATA     *kid,
                                        uint8_t               *pCiphertext,
                                        const uint32_t              CiphertextLen,
                                        const ACVU_CDM_RAW_DATA     *iv,
                                        AVCU_CDM_API_SUBSAMPLE_INFO subsample_info,
                                        uint8_t                     *pCleartext);


/** @brief Update the decrypter with device instance for the given decrypter handle
 *  @param[in]  cdmDecrypterHandle - CDM decrypter handle
 *  @param[in]  deviceInstance     - Contigous memory device instance
 *  @retval #AVCU_CDM_API_STATUS_OK if set the decrypter successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 */
SYSTEM_STATUS AVCU_CDM_API_UpdateDecrypterDeviceInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                         uint32_t                      deviceInstance);

/**
* @brief Returns the number of Key Systems supported.
*
* @param[out] NbKeySystemsSupported : Number of key system supported.
* @retval PLAYER_API_STATUS_OK on success. PLAYER_API_STATUS_FAILURE in case of error.
*/
SYSTEM_STATUS AVCU_CDM_API_GetNumberKeySystemsSupported(uint32_t* NbKeySystemsSupported);

/**
* @brief Returns the SYSTEMSTRING from the list of key systems supported indexed by KeySystemIndex. The SYSTEMSTRING belongs to the MW
*               and needs to be cloned if retained by the client.
*
* @param[in] KeySystemIndex -  Index of the key system to get. This index must be a value between 0 and NbKeySystemsSupported - 1.
*                                 NbKeySystemsSupported is obtained using the API PLAYER_API_AVCU_CDM_GetNumberKeySystemsSupported().
* @param[out] KeySystem_p : Pointer to a SYSTEMSTRING Handle containing the requested key system value. This handle belongs to the MW.
* @retval PLAYER_API_STATUS_OK on success. PLAYER_API_STATUS_FAILURE in case of error.

*/
SYSTEM_STATUS AVCU_CDM_API_GetKeySystemByIndex(uint32_t KeySystemIndex, SYSTEMSTRING_Handle * KeySystem_p);

/**
 * @brief Calls the CDM Session Instance to decrypt a chunk.
 *
 * If decryption is successful then next_iv will be set to point to a variable
 * containing the next IV to use.
 *
 * @param[in] sectionInfoFlag Section info flag as received from ABR library.
 * @param[in] buffer Pointer to the buffer containing the data to decrypt.
 * @param[in] bufferLen Size of the buffer in bytes.
 * @param[in] keyId Pointer to the buffer containing the KeyId to use for decryption.
 * @param[in] keyIdLen Size of the KeyId in bytes.
 * @param[in/out] iv Initialisation vector to use when decrypting.  This will be
 *                   set to the next initialisation vector to be used if decryption
 *                   is successful.
 *
 * @retval #AVCU_CDM_API_STATUS_OK if the decryption is successful.
 *         #AVCU_CDM_API_STATUS_ERROR in the event of a failure.
 */
SYSTEM_STATUS AVCU_CDM_API_SessionDecrypt(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          int sectionInfoFlag,
                                          uint8_t * buffer,
                                          uint32_t bufferLen,
                                          const uint8_t * keyId,
                                          uint32_t keyIdLen,
                                          uint8_t * iv);

/**
 * @brief Calls the CDM Session Instance to get the decryption parameters.
 *
 * @param[in]  cdmDecrypterHandle - CDM decrypter handle
 * @param[out] inPlaceSupported non-zero if in-place decryption is supported, 0 otherwise.
 * @param[out] blockSizeMin Crypto drivers minimum data chunk size.
 * @param[out] blockSizeMax Crypto drivers maximum data chunk size.
 * @param[out] blockSizeStep Crypto drivers data chunk granularity.
 * @param[out] blockAddressAlignment Crypto drivers alignment restrictions.
 * @retval #AVCU_CDM_API_STATUS_OK if successful
 *         #AVCU_CDM_API_STATUS_ERROR in the event of an error
 */
SYSTEM_STATUS AVCU_CDM_API_SessionGetDecryptionParams(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                      AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryption_params);

/**
 * @brief Sets cache directory.
 *
 * @param[in] cdmInstanceHandle Handle to the CDM instance
 * @param[in] avcuSessionHandle Systemlocator with path to the cache directory
 * @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 * @retval #AVCU_CDM_API_STATUS_ERROR if failed
 * @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_API_SetCacheDirectory(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                             SYSTEMLOCATOR_Handle cacheDirLocatorHandle);

SYSTEM_STATUS AVCU_CDM_API_DownloadKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                       const void *userData,
                                       AVCU_CDM_API_SessionCallback sessionCallback,
                                       const uint8_t* keyUri);

/**
 * @brief Close CDM leftover for the context.
 * As OEM Crypto session is part of CDM and should not expose to AVCU session,
 * so, OEM crypto session close call is kept in this function.
 * In future, what ever CDM cleanup needed for a context can be added here
 *
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_CDM_API_CleanUpCDMLeftOver (void);

/**
 * @brief To copy clear Audio/Video to secure contig memory for SMP.
 *
 * @param[in]  stream_type - Stream type (Audio/video/Subtitle)
 * @param[in]  InBuffer - input data from heap/shared memory.
 * @param[in]  buffer_size - input buffer size.
 * @param[out] OutBuffer - output buffer (opaque handle).
 * @retval #AVCU_CDM_API_STATUS_OK if successful
 *         #AVCU_CDM_API_STATUS_ERROR in the event of an error
 */
SYSTEM_STATUS AVCU_CDM_API_CopyClearBuffer (
                    uint32_t stream_type, const uint8_t *InBuffer, size_t buffer_size, void *OutBuffer);

#endif
