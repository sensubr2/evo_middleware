/*
   Copyright (c) Cisco 2016

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _AVCU_CDM_TEST_SERVER_API_H_
#define _AVCU_CDM_TEST_SERVER_API_H_

/** @brief Create a CDM instance. This is a synchronous API.
 *  @param[in]  avcuSessionHandle handle for AVCU session
 *  @param[out] pCdmInstanceHandle handle to the new CDM instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS   AVCU_CDM_Test_API_CreateInstance(uint32_t avcuSessionHandle, AVCU_CDM_API_InstanceCallback cb, AVCU_CDM_API_INSTANCE_HANDLE *pCdmInstanceHandle);

/** @brief Destroy a CDM instance. This is a synchronous API.
 *  @param[in] cdmInstanceHandle handle to the CDM instance to be destroyed
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR if failed
 *  @retval #AVCU_CDM_API_STATUS_NOT_SUPPORTED if the api is not supported.
 */
SYSTEM_STATUS AVCU_CDM_Test_API_DestroyInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle);

/** @brief Create a decrypter for the CDM instance
 *  @param[in] cdmInstanceHandle handle to the CDM instance
 *  @param[in] mediaKeySystem - Media Key system
 *  @param[in] initData - Initialization data consists of container-specific data used for Key Request generation
 *  @param[in] initDataLen - Size of the initialization data
 *  @param[in] appData - Carries application-specific data with the Key Request
 *  @param[in] appDataLen - Size of the app data
 *  @param[out] pCdmDecrypterHandle handle to the CDM decrypter instance
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_CreateDecrypterInstance(AVCU_CDM_API_INSTANCE_HANDLE cdmInstanceHandle,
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
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - A callback from CDM once it generates the Key Request and it handles
 *                                  KeyMessage, KeyReady and KeyError events
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_GenerateKey(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                        const void *userData,
                                        AVCU_CDM_API_SessionCallback sessionCallback);


/**
 * @brief Update the key  received as a response to the key request.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 * @param[in] userData            - User Data
 * @param[in] sessionCallback     - Callback to be called when response to AVCU_CDM_API_MediaKeyUpdate has been received
 * @param[in] licenseResponseData - License Response data (key, policy) to be used by CDM for decryption
 * @param[in] responseDataLen     - Size of the response data
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_MediaKeyUpdate(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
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
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_MediaKeyClose(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle);


/**
 * @brief Remove the media key session.
 *
 * Any resources associated with this media key session is released. Any persistent data
 * shall now be removed.
 *
 * @param[in] cdmDecrypterHandle  - CDM decrypter handle - Session/Decrypter handle for specific initData
 *  @retval #AVCU_CDM_API_STATUS_OK if completed successfully
 *  @retval #AVCU_CDM_API_STATUS_ERROR/AVCU_CDM_API_STATUS_IO_ERROR/AVCU_CDM_API_STATUS_OS_FAILURE if failed
 */
SYSTEM_STATUS AVCU_CDM_Test_API_MediaKeyRemove(AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle);

#endif /* #ifndef _AVCU_CDM_TEST_SERVER_API_H_ */
