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
  * provision_api.h
  * ============================
  *
  * @Author - Anto Pradiph
  * @Created date - 18-02-2021
  *
  * @brief - This file contains the APIs to be exposed from provision module to other modules
  */
#ifndef PROV_MGR_API_H
#define PROV_MGR_API_H

#define PROVISON_PLATFORM_ERROR_OK                                      (0)

/*******************************************************************************
        Many of these error codes are same as the ones defined in XPROV Helper
        spec.So mapping is avoided to prevent unnecessary api call
********************************************************************************/
#define PROVISON_PLATFORM_ERROR_CODE_START                              PROVISON_PLATFORM_ERROR_CODE_PENDING_FOR_SERVER_UPDATE
#define PROVISON_PLATFORM_ERROR_CODE_PENDING_FOR_SERVER_UPDATE          (1U)
#define PROVISON_PLATFORM_ERROR_CODE_MANUFACTURER_ID_MISMATCH           (2U)
#define PROVISON_PLATFORM_ERROR_CODE_MODELID_MISMATCH                   (3U)
#define PROVISON_PLATFORM_ERROR_CODE_HWID_MISMATCH                      (4U)
#define PROVISON_PLATFORM_ERROR_CODE_CAID_MISMATCH                      (5U)
#define PROVISON_PLATFORM_ERROR_CODE_MAC_MISMATCH                       (6U)
#define PROVISON_PLATFORM_ERROR_CODE_CAID_DECRYPT_FAILED                (7U)
#define PROVISON_PLATFORM_ERROR_CODE_MAC_DECRYPT_FAILED                 (8U)
#define PROVISON_PLATFORM_ERROR_CODE_ESN_DECRYPT_FAILED                 (9U)
#define PROVISON_PLATFORM_ERROR_CODE_DRM_DECRYPT_FAILED                 (10U)
#define PROVISON_PLATFORM_ERROR_CODE_DRM_CRC_FAILED                     (11U)
#define PROVISON_PLATFORM_ERROR_CODE_DRM_WRITE_FAILED                   (12U)
/**** Error code returned if platform API call fails  ****/
#define PROVISON_PLATFORM_ERROR_CODE_API_ERROR                          (20U)
#define PROVISON_PLATFORM_ERROR_CODE_SYSTEM_ERROR                       (21U)
#define PROVISON_PLATFORM_REQ_PROV_TYPE_NOT_MATCHING                    (22U)

#define PROVISON_PLATFORM_ERROR_UPDATE_OK                               (100)

#define PROVISON_PLATFORM_ERROR_UNDEFINED                               (255U)
#define PROVISON_PLATFORM_ERROR_CODE_END                                PROVISON_PLATFORM_ERROR_UNDEFINED

#define PROVISON_PLATFORM_ERROR_CODE_UNKNOWN                            (99U)

/***** Implementation specific Network error codes ****/
#define PROVISON_NW_ERROR_CODE_SPECIFIC_START                           PROVISON_NW_ERROR_CODE_SYSTEM_ERROR
#define PROVISON_NW_ERROR_CODE_SYSTEM_ERROR                             (300U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_MAX_RETRY_EXCEEDED               (301U)
#define PROVISON_NW_ERROR_CODE_SEND_SRVR_PROV_STAT_MAX_RETRY_EXCEEDED   (302U)
#define PROVISON_NW_ERROR_CODE_SPECIFIC_END                             PROVISON_NW_ERROR_CODE_SEND_SRVR_PROV_STAT_MAX_RETRY_EXCEEDED

/***** Generic Network error codes ****/
#define PROVISON_NW_ERROR_CODE_GENERIC_GET_START                        PROVISON_NW_ERROR_CODE_GET_DRM_BAD_REQUEST
#define PROVISON_NW_ERROR_CODE_GET_DRM_BAD_REQUEST                      (1400U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_FORBIDDEN                        (1403U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_ERROR_NOT_FOUND                  (1404U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_TIMEDOUT                         (1408U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_INTERNAL_SERVER_ERROR            (1500U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_BAD_GATEWAY                      (1502U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_SERVICE_UNAVAILABLE              (1503U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_NO_NW                            (1504U)
#define PROVISON_NW_ERROR_CODE_GET_DRM_COULD_NOT_CONNECT                (1505U)
#define PROVISON_NW_ERROR_CODE_GENERIC_GET_END                          PROVISON_NW_ERROR_CODE_GET_DRM_COULD_NOT_CONNECT

#define PROVISON_NW_ERROR_CODE_GENERIC_SET_START                        PROVISON_NW_ERROR_CODE_SET_PROV_STAT_BAD_REQUEST
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_BAD_REQUEST                (2400U)
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_FORBIDDEN                  (2403U)
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_ERROR_NOT_FOUND            (2404U)
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_TIMEDOUT                   (2408U)
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_INTERNAL_SERVER_ERROR      (2500U)
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_BAD_GATEWAY                (2502U)
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_SERVICE_UNAVAILABLE        (2503U)
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_NO_NW                      (2504U)
#define PROVISON_NW_ERROR_CODE_SET_PROV_STAT_COULD_NOT_CONNECT          (2505U)
#define PROVISON_NW_ERROR_CODE_GENERIC_SET_END                          PROVISON_NW_ERROR_CODE_SET_PROV_STAT_COULD_NOT_CONNECT

/***** Platform specific server error codes ****/
#define PROVISON_NW_ERROR_CODE_SPECIFIC_SERVER_START                    PROVISON_NW_ERROR_CODE_UNKOWN_REQUEST_TYPE_DEF
#define PROVISON_NW_ERROR_CODE_UNKOWN_REQUEST_TYPE_DEF                  (512U)
#define PROVISON_NW_ERROR_CODE_UNKOWN_MANUFACTURER_ID_DEF               (513U)
#define PROVISON_NW_ERROR_CODE_UNKOWN_HARDWARE_ID_DEF                   (514U)
#define PROVISON_NW_ERROR_CODE_UNKOWN_CA_ID_DEF                         (515U)
#define PROVISON_NW_ERROR_CODE_UNKOWN_ETH_MAC_DEF                       (516U)
#define PROVISON_NW_ERROR_CODE_CA_ID_DECRYPT_FAIL_DEF                   (517U)
#define PROVISON_NW_ERROR_CODE_ETH_MAC_DECRYPT_FAIL_DEF                 (518U)
#define PROVISON_NW_ERROR_CODE_DRM_BINARY_DECRYPT_FAIL_DEF              (519U)
#define PROVISON_NW_ERROR_CODE_DRM_INTEGRITY_FAIL_DEF                   (520U)
#define PROVISON_NW_ERROR_CODE_CRC32_INVALID                            (521U)
#define PROVISON_NW_ERROR_CODE_PAYLOAD_SIZE_INVALID                     (522U)
#define PROVISON_NW_ERROR_CODE_SERVER_UNKNOWN_ERROR_DEF                 (599U)
#define PROVISON_NW_ERROR_CODE_SPECIFIC_SERVER_END                      PROVISON_NW_ERROR_CODE_SERVER_UNKNOWN_ERROR_DEF

#define PROVISON_GN_ERROR_CODE_SYSTEM_ERROR                             (600U)           // system level failures like not able to get matching handle etc...

#define PROVISION_GET_DRM_NW_ERROR_OFFSET                               (1000)
#define PROVISION_SET_PROV_STAT_NW_ERROR_OFFSET                         (2000)

#define PROVISION_STATUS_STRING_LEN_MAX                                 (50)
#define PROVISION_ERROR_CODE_STRING_LEN_MAX                             (15)
#define NOTIFICATION_CLIENT_NAME_LEN_MAX                                (60)
#define MAX_NO_OF_NOTIFICATION_CLIENT                                   (5)
typedef enum
{
    PROVISIONING_STATUS_OK,
    PROVISIONING_STATUS_WAITING_FOR_SERVER,
    PROVISIONING_STATUS_IN_PROGRESS,
    PROVISION_STATUS_STARTING,
    PROVISIONING_STATUS_NOT_OK,
    PROVISIONING_STATUS_UNKNOWN
}PROVISIONING_STATUS;

typedef enum
{
    PROVISION_STATUS_FAILED = -1,
    PROVISION_STATUS_SUCCESS = 0
}PROVISION_STATUS;

typedef enum _APP_STATE
{
    PROVISION_APP_STATE_KILLED = 0x00,
    PROVISION_APP_STATE_ACTIVE_IN_PROGRESS,
    PROVISION_APP_STATE_ACTIVE,
    PROVISION_APP_STATE_SUSPEND_IN_PROGESS,
    PROVISION_APP_STATE_SUSPENDED,
    PROVISION_APP_STATE_KILL_IN_PROGRESS
}PROVISION_APP_STATE;

typedef enum _PROVISION_INFO_APP_ID
{
    PROVISION_INFO_APP_INVALID,
    PROVISION_INFO_APP_YOUTUBE,
    PROVISION_INFO_APP_AMAZON,
    PROVISION_INFO_APP_NETFLIX,
    PROVISION_INFO_APP_WPEBROWSER,
    PROVISION_INFO_APP_MAX
} PROVISION_INFO_APP_ID;



typedef struct _ottapp_prov_info
{
     PROVISIONING_STATUS status;
     UBYTE error_code[15];
}ottapp_prov_info;

typedef void (*PROVSTAT_NOTIFICATION_CB)(uint8_t* app_name, uint8_t* status, uint8_t* error_code);

typedef struct _notiification_client_info
{
     uint8_t* client_name[NOTIFICATION_CLIENT_NAME_LEN_MAX];
     PROVSTAT_NOTIFICATION_CB callback;
}NOTIFICATION_CLIENT_INFO;


/**
 * @brief   Provision_GetStatus       Provision interface to client to get provision Status and error code.
 * @param   provisoning_name                input provision name
 *.@ ottapp_prov_info                             ouput ( provision status, provision error code)
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */

PROVISION_STATUS APIProvisionGetStatus(const uint8_t* provisoning_name, ottapp_prov_info* ott_info);

/******************************************************************************
 * @brief   Initiates the provisioning process
 *
 * @param   app_name - provisioning name input
 *
 * @return  PROVISION_STATUS_FAILED - on failure
 *          PROVISION_STATUS_SUCCESS - success
 ******************************************************************************/
PROVISION_STATUS PROVISION_ManualTrigger(uint8_t* app_name);

/******************************************************************************
 * @brief   Notifies the provisiong status
 *
 * @param   app_name - provisioning name input
 *          status - status of provisioning
 *          error_code - errror applicable on failure
 *
 * @return  PROVISION_STATUS_FAILED - on failure
 *          PROVISION_STATUS_SUCCESS - success
 ******************************************************************************/
void Provision_NotifyStatus(uint8_t* app_name, uint32_t status, uint32_t error_code);

/******************************************************************************
 * @brief   Registers the OTT APP callback for provision status notification
 *
 * @param   client_name - Name of the client
 *          call_back - registered callback
 *
 *
 * @return  None
 ******************************************************************************/
void Provision_RegisterClient(uint8_t* client_name, PROVSTAT_NOTIFICATION_CB call_back);

/******************************************************************************
 * @brief   Checks if provision is going to start within the x secs(x -read from config)
 *
 * @param   app_name - app name [in]
 *          prov_starting_immediate [out] - TRUE if provision is going to start within x secs
 *
 * @return  PROVISION_STATUS_FAILED - on failure
 *          PROVISION_STATUS_SUCCESS - on  success
 ******************************************************************************/
PROVISION_STATUS APIProvisionCheckIfProvisionStarting(const uint8_t* app_name, BOOLEAN* prov_starting_immediate);

/******************************************************************************
 * @brief   Sets application state witht the provisioning module
 *
 * @param   app_id(in) - OTT app id
 *          app_state (in)- state of OTT app
 *
 * @return  NOT_OK - on failure
 *          OK - success
 ******************************************************************************/
void APIProvisionSetOTTAppState(PROVISION_INFO_APP_ID app_id,PROVISION_APP_STATE app_state,uint8_t* app_name);


#endif /*PROV_MGR_API_H*/
