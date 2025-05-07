/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * provision_platform.h
  * ============================
  *
  * @Author - Anto Pradiph
  * @Created date - 18-02-2021
  *
  * @brief This file contains the the declarations for platform module
  */
#ifndef PROV_MGR_PLATFORM_H
#define PROV_MGR_PLATFORM_H

#define XPROV_CALLBACK_RETURN_STATUS_OK        (0)
#define XPROV_CALLBACK_RETURN_STATUS_NOT_OK    (-1)
#define XPROV_PROVISIONING_NOT_INITIALIZED     (0)
#define XPROV_PROVISIONING_INITIALIZED         (1)
#define XPROV_CHALLENGE_STRING_LENGTH_MAX      (256)      /* encrypted CA_ID 8 bytes and encrypted eth MAC ID 6 bytes */
#define XPROV_BLOB_STATUS_STRING_LENGTH_MAX    (1*1024)
#define XPROV_SERVER_PAYLOAD_LENGTH_MAX        (256)      /* encrypted CA_ID 8 bytes and encrypted eth MAC ID 6 bytes */

/**************************DRM binary format for reference *************************

 XPROV_MANUFACTURER_ID_LENGTH           (1)
 XPROV_HARDWARE_ID_LENGTH               (1)
 XPROV_RESERVED_1_BYTES_LENGTH          (2)
 XPROV_ENCRYPTED_CA_ID_LENGTH           (8)
 XPROV_ENCRYPTED_ETH_MAC_LENGTH         (6)
 XPROV_ENCRYPTED_ESN_LENGTH             (42)
 XPROV_DRM_FILE_LENGTH                  (8192)
 XPROV_RESERVED_2_BYTES_LENGTH          (4)
 XPROV_CRC_BYTES_LENGTH                 (4)

 ACTUAL_DRM_STRUCT_LENGTH                       (XPROV_MANUFACTURER_ID_LENGTH +\
                                         XPROV_HARDWARE_ID_LENGTH+\
                                         XPROV_RESERVED_1_BYTES_LENGTH+\
                                         XPROV_ENCRYPTED_CA_ID_LENGTH+\
                                         XPROV_ENCRYPTED_ETH_MAC_LENGTH+\
                                         XPROV_ENCRYPTED_ESN_LENGTH+\
                                         XPROV_DRM_FILE_LENGTH+\
                                         XPROV_RESERVED_2_BYTES_LENGTH+\
                                         XPROV_CRC_BYTES_LENGTH)
***********************************************************************************/
#define DRM_STRUCT_LENGTH_MAX               (10*1024)
#define REPORT_PROV_STAT_RESPONSE_LENGTH_MAX    (100)


#define CALLBACK_TO_THE_SERVER_NOT_REQUIRED    (0)
#define CALLBACK_TO_THE_SERVER_REQUIRED        (1)

#define INSRT_FILE_LINE __FILE__,(long)__LINE__ /* Added to avoid warning in debug */
typedef enum _xprov_notification_type
{
    XPROV_NOTIFICATION_TYPE_PROVISION_STATUS,
    XPROV_NOTIFICATION_TYPE_CHALLENGE,
    XPROV_NOTIFICATION_TYPE_SET_BLOB_STATUS,
    XPROV_NOTIFICATION_TYPE_SET_SRVR_PROV_STATUS,
    XPROV_NOTIFICATION_TYPE_GET_SRVR_PAYLOAD,
    XPROV_NOTIFICATION_TYPE_RESET,
    XPROV_NOTIFICATION_TYPE_UPDATE_STATUS
}XPROV_NOTIFICATION_TYPE;

/**
 * @brief   Provision_PlatformInit initializes
 *
 * @param   thread_priority - priority of the rpov lib threads
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformInit(uint32_t  thread_priority);

/**
 * @brief   Provision_PlatformTerm does platform related termination
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformTerm(void);

/*
 * @brief   Provision_PlatformGetChallenge          Retrieve the challenge required for fetching the provisioning information
 * @param   provisioning_name       pointer to provisioning name
 * @return  PROVISION_STATUS_SUCCESS  on Success
     *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformGetChallenge(uint8_t* provisioning_name);

/**
 * @brief   Provision_PlatformGetStatus       Retrieve Provisioning status
 *
 * @param   provisioning_name       pointer to provisioning name
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformGetStatus(uint8_t* provisioning_name);

/**
 * @brief   Provision_SetSrvrProvStatus    Store the status of provisioning information
 * @param   provisioning_name       pointer to provisioning name
 * @param   server_response_code                 HTTP status code returned by the server
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_SetSrvrProvStatus(uint8_t* provisioning_name,uint32_t serverResponseCode);

/**
 * @brief   Provision_GetSrvrProvPayload         Retrieve the provisioning information
 * @param   provisioning_name                       pointer to provisioning name
 * @param   payloadSize                                 size of the payload to be sent to the server
 * @param   provisioning_payload                    Provisioning information
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_GetSrvrProvPayload(uint8_t* provisioning_name);

/**
 * @brief   Provision_PlatformSetBlob              Store the provided provisioning information
 * @param   provisioning_name                      pointer to provisioning name
 * @param   payloadSize                                Size of the provisioning information.
 * @param   server_response_code                 HTTP status code returned by the server
 * @param   provisioning_payload                    Provisioning information
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *              PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformSetBlob(unsigned char *provisioning_name,
                                                uint32_t payloadSize,
                                                uint32_t server_response_code,
                                                unsigned char *provisioning_payload);

/**
 * @brief   provision_platformReset  Reset the provisioning information stored to factory defaults
 * @param   provisioning_name       pointer to provisioning name
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_PlatformReset(uint8_t* provisioning_name);

#endif /*PROV_MGR_PLATFORM_H*/
