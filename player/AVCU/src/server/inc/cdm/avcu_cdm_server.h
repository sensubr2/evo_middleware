/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _AVCU_CDM_SERVER_H_
#define _AVCU_CDM_SERVER_H_

#include "avcu_cdm_common.h"
#include "avcu_cdm_ipc_common.h"
#include <ipc_common.h>

typedef enum MEDIA_KEY_SESSION_TYPE_t
{
   AVCU_CDM_MEDIA_KEY_TYPE_UNDEF,
   AVCU_CDM_MEDIA_KEY_TYPE_TEMPORARY,
   AVCU_CDM_MEDIA_KEY_TYPE_PERSISTENT_USAGE_RECORD,
   AVCU_CDM_MEDIA_KEY_TYPE_PERSISTENT_LICENSE,
   AVCU_CDM_MEDIA_KEY_TYPE_LAST
}MEDIA_KEY_SESSION_TYPE;

typedef struct AVCU_CDM_LICENSE_REQUEST_t
{
   char **kids;
   uint32_t numKids;
   MEDIA_KEY_SESSION_TYPE type;
}AVCU_CDM_LICENSE_REQUEST;


typedef struct AVCU_CDM_LICENSE_RESPONSE_t
{
   char **kids;
   char **keys;
   uint32_t numKids;
   MEDIA_KEY_SESSION_TYPE type;
}AVCU_CDM_LICENSE_RESPONSE;

SYSTEM_STATUS AVCU_CDM_Server_Init(void);


/** @brief Create a CDM instance.
 *  @param[in]  avcuSessionHandle handle for AVCU session
 *  @param[out] pCdmInstanceHandle handle to the new CDM instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_Server_CreateInstance(uint32_t avcuSessionHandle, AVCU_CDM_API_InstanceCallback cdmInstanceCallback, AVCU_CDM_API_INSTANCE_HANDLE *pInstanceHandle);


/** @brief Destroy a CDM instance.
 *  @param[in] cdmInstanceHandle handle to the CDM instance to be destroyed
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_Server_DestroyInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle);


/** @brief Create a CDM session instance for the corresponding CDM decrypter.
 *  @param[in] cdmInstanceHandle handle to the CDM instance
 *  @param[in] mediaKeySystemHandle - Media Key system
 *  @param[in] initDataHandle - Initialization data consists of container-specific data used for Key Request generation
 *  @param[in] appDataHandle - Carries application-specific data with the Key Request
 *  @param[out] pCdmDecrypterHandle handle to the CDM decrypter instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_Server_CreateDecrypterInstance(const AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                      const uint8_t* pEventData,
                                                      uint16_t msg_size,
                                                      AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle);

/**
 * @brief Generate a key request.
 *
 * CDM Decrypter shall request the Key system for a license using the Key Ids in the initData. The message
 * shall contain all the init data, media key, app data etc.
 *
 * @param[in] message  - Message containing the key information for CDM.
 * @param[in] msg_size - message size
 */
void AVCU_CDM_Server_GenerateKey(const uint8_t* message, uint16_t msg_size);

/**
 * @brief Generate a key request without sending a response over IPC.
 *
 * @param[in] cdmDecrypterHandle - handle identifying the session to remove.
 * @param[in] sessionCallBack - session callback to set
 * @retval #AVCU_CDM_API_STATUS_OK if successful
 * @retval #AVCU_CDM_API_STATUS_ERROR in the event of an error
 */
SYSTEM_STATUS AVCU_CDM_Server_GenerateKeyNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                const void *userData,
                                                AVCU_CDM_API_SessionCallback sessionCallback);

SYSTEM_STATUS AVCU_CDM_Server_ServiceCertSetNonIpc(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                                         AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                                         const void *userData,
                                                                         AVCU_CDM_API_SessionCallback sessionCallback,
                                                                         AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo);

SYSTEM_STATUS AVCU_CDM_Server_ServiceCertUpdateNonIpc(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                                        AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                        const void *userData,
                                                        AVCU_CDM_API_SessionCallback sessionCallback,
                                                        AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                                        uint32_t httpCode);

void AVCU_CDM_Server_ProvisionResponseUpdate(const uint8_t* message, uint16_t msg_size);

SYSTEM_STATUS AVCU_CDM_Server_ProvisionResponseUpdateNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                            const uint8_t *provisionResponseData,
                                            uint32_t    provisionResponseDataLen);

SYSTEM_STATUS AVCU_CDM_Server_MediaKeyUpdateNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          const void *userData,
                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                            const uint8_t *licenseResponseData,
                                            uint32_t    responseDataLen);

/**
 * @brief Update the key  received as a response to the key request.
 *
 * @param[in] message  - Message containing the key information for CDM.
 * @param[in] msg_size - message size
 */
void AVCU_CDM_Server_MediaKeyUpdate(const uint8_t* message, uint16_t msg_size);

/**
 * @brief Close the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * should not be released or cleared.
 *
 * @param[in] message  - Message containing the key information for CDM.
 * @param[in] msg_size - message size
 */
void AVCU_CDM_Server_MediaKeyClose(const uint8_t* message, uint16_t msg_size);

/**
 * @brief Remove the media key session without sending a response over IPC.
 *
 * @param[in] cdmDecrypterHandle - handle identifying the session to close.
 *
 * @retval #AVCU_CDM_API_STATUS_OK if successful
 * @retval #AVCU_CDM_API_STATUS_ERROR in the event of an error
 */
SYSTEM_STATUS AVCU_CDM_Server_MediaKeyCloseNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle);

/**
 * @brief Remove the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * shall now be removed.
 *
 * @param[in] message  - Message containing the key information for CDM.
 * @param[in] msg_size - message size
 */
void AVCU_CDM_Server_MediaKeyRemove(const uint8_t* message, uint16_t msg_size);

/**
 * @brief Remove the media key session without sending a response over IPC.
 *
 * @param[in] cdmDecrypterHandle - handle identifying the session to remove.
 *
 * @retval #AVCU_CDM_API_STATUS_OK if successful
 * @retval #AVCU_CDM_API_STATUS_ERROR in the event of an error
 */
SYSTEM_STATUS AVCU_CDM_Server_MediaKeyRemoveNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle);

/**
 * @brief Get the AVCU_CDM instance associated with an AVCU session handle
 * @param[in] avcuSessionHandle the AVCU session handle to match an AVCU_CDM instance with
 * @retval AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL if the AVCU session handle is not matched
 * @retval A valid AVCU_CDM instance handle if the AVCU session handle is matched
 */
AVCU_CDM_API_INSTANCE_HANDLE AVCU_CDM_Server_GetInstanceHandleForAvcuSession(uint32_t avcuSessionHandle);

/** @brief Decrypt data for the AVCU session
 *  @param[in]  avcuSessionHandle - AVCU session handle
 *  @param[in]  kid               - key id for sample to be decrypted
 *  @param[in]  pCiphertext       - encrypted data
 *  @param[in]  ciphertextLen     - encrypted data length
 *  @param[in]  iv                - initialization vector for sample
 *  @param[out] pCleartext - pointer clear text (decrypted data)
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if not found/failed
 */
SYSTEM_STATUS AVCU_CDM_Server_DecryptData(  uint32_t        avcuSessionHandle,
                                            const ACVU_CDM_RAW_DATA *pKeyId,
                                            uint8_t   *pCiphertext,
                                            const uint32_t  ciphertextLen,
                                            const ACVU_CDM_RAW_DATA *pInitVector,
                                            uint8_t         *pCleartext);

SYSTEM_STATUS AVCU_CDM_Server_DecryptSubsampleData(  uint32_t        avcuSessionHandle,
                                            const ACVU_CDM_RAW_DATA *pKeyId,
                                            uint8_t   *pCiphertext,
                                            const uint32_t  ciphertextLen,
                                            const ACVU_CDM_RAW_DATA *pInitVector,
                                            uint8_t         *pCleartext,
                                            AVCU_CDM_API_SUBSAMPLE_INFO subsample_info);


/** @brief Destroy the Decryptor Factory Instance */
SYSTEM_STATUS AVCU_CDM_DestroyFactoryInstance( void );

/** @brief Update the decrypter with device instance for the given decrypter handle
 *  @param[in]  cdmDecrypterHandle - CDM decrypter handle 
 *  @param[in]  deviceInstance     - Contigous memory device instance
 *  @retval #AVCU_CDM_API_STATUS_OK if set the decrypter successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 */
SYSTEM_STATUS AVCU_CDM_Server_UpdateDecrypterDeviceInstance(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                            uint32_t                      deviceInstance);

/**
 * @brief Calls the CDM Session Instance to decrypt a chunk.
 *
 * If decryption is successful then next_iv will be set to point to a variable
 * containing the next IV to use.
 *
 * @param[in] cdmDecrypterHandle - CDM decrypter handle
 * @param[in] sectionInfoFlag Section flags as received from ABR library.
 * @param[in] buffer Pointer to the buffer containing the data to decrypt.
 * @param[in] bufferLen Size of the buffer in bytes.
 * @param[in] keyId Pointer to the buffer containing the KeyId to use for decryption.
 * @param[in] keyIdLen Size of the KeyId in bytes.
 * @param[in/out] iv Initialisation vector to use when decrypting.  If decryption
 *                   is successful this will be set to the next initialisation vector
 *                   to use.
 *
 * @retval #AVCU_CDM_API_STATUS_OK if the decryption is successful.
 *         #AVCU_CDM_API_STATUS_ERROR in the event of a failure.
 */
SYSTEM_STATUS AVCU_CDM_Server_SessionDecrypt(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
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
SYSTEM_STATUS AVCU_CDM_Server_SessionGetDecryptionParams(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                         AVCU_CDM_API_SESSION_DECRYPTION_PARAMS * decryption_params);
/**
 * @brief To handle secure stop services.
 *
 * Various secure stop services are handled by CDM based on the serivce type.
 *
 * @param[in] message  - Message containing the secure stop service type and required output arguments for CDM.
 * @param[in] msg_size - message size
 */

SYSTEM_STATUS AVCU_CDM_Server_HandleSecureStop_Services(const uint8_t* message, uint16_t msg_size);

AVCU_CDM_API_SessionCallback AVCU_CDM_Server_Get_SessionCallback(uint32_t avcuSessionHandle);

SYSTEM_STATUS AVCU_CDM_Server_SetCacheDirectory(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle, SYSTEMLOCATOR_Handle cacheDirLocatorHandle);

void * AVCU_CDM_Server_Get_SessionCallbackData(uint32_t avcuSessionHandle);

SYSTEM_STATUS AVCU_CDM_Server_SetServiceCert(
                                          AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                          AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                          AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo);

SYSTEM_STATUS AVCU_CDM_Server_UpdateServiceCert( AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
                                              AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                             AVCU_CDM_API_SERVICE_CERT_INFO *serviceCertificateInfo,
                                             uint32_t httpCode);

SYSTEM_STATUS AVCU_CDM_Server_DownloadKeyNonIpc(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                            const void *userData,
                                                            AVCU_CDM_API_SessionCallback sessionCallback,
                                                            const uint8_t * keyUri);

/**  @brief Intialize and open the OME crypto session for SMP.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_CDM_SERVER_INTERNAL_OpenOEMCryptoSession (void);

/**  @brief Close and Terminate OEM crypto session for SMP.
 *  @retval #AVCU_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS AVCU_CDM_SERVER_INTERNAL_CloseOEMCryptoSession (void);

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
SYSTEM_STATUS AVCU_CDM_SERVER_INTERNAL_CopyClearBuffer (
                    uint32_t stream_type, const uint8_t *InBuffer, size_t buffer_size, void *OutBuffer);

/**  @brief Check whether any CDM instance and cdm decrypter session is exists or not.
 *  @retval #AVCU_CDM_API_STATUS_SESSION_AVAILABLE if cdm session exists, other status value if an error occurred.
 */
AVCU_BOOL AVCU_CDM_Server_IsCDMSessionAvailable(void);

#endif /*_AVCU_CDM_SERVER_H_*/
