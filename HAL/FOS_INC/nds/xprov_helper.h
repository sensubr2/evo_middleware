/*
Copyright ((c)) NDS Limited 2005-2023

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 2
*/

/*
FOS header file for the provisioning helper helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XPROV_HELPER_H__
#define __NDS_OSI_XPROV_HELPER_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/select.h>

/* Definitions and types. */
/* Provisioning type size definitions. */
#define XPROV_NAME_SIZE    (64U)

/* Provisioning status definitions. */
#define XPROV_PROVISIONING_STATUS_OK                           (0U)
#define XPROV_PROVISIONING_STATUS_WAITING_FOR_SERVER           (1U)
#define XPROV_PROVISIONING_STATUS_MANUFACTURER_ID_MISMATCH     (2U)
#define XPROV_PROVISIONING_STATUS_MODELID_MISMATCH             (3U)
#define XPROV_PROVISIONING_STATUS_HWID_MISMATCH                (4U)
#define XPROV_PROVISIONING_STATUS_CAID_MISMATCH                (5U)
#define XPROV_PROVISIONING_STATUS_MAC_MISMATCH                 (6U)
#define XPROV_PROVISIONING_STATUS_CAID_DECRYPT_FAILED          (7U)
#define XPROV_PROVISIONING_STATUS_MAC_DECRYPT_FAILED           (8U)
#define XPROV_PROVISIONING_STATUS_ESN_DECRYPT_FAILED           (9U)
#define XPROV_PROVISIONING_STATUS_DRM_DECRYPT_FAILED           (10U)
#define XPROV_PROVISIONING_STATUS_DRM_CRC_FAILED               (11U)
#define XPROV_PROVISIONING_STATUS_DRM_WRITE_FAILED             (12U)
#define XPROV_PROVISIONING_STATUS_UNKNOWN_REQUEST_TYPE         (13U)
#define XPROV_PROVISIONING_STATUS_UNKNOWN_MANUFACTURER_TYPE    (14U)
#define XPROV_PROVISIONING_STATUS_UNKNOWN_HW_ID                (15U)
#define XPROV_PROVISIONING_STATUS_UNKNOWN_CA_ID                (16U)
#define XPROV_PROVISIONING_STATUS_UNKNOWN_ETH_MAC_DEF          (17U)
#define XPROV_PROVISIONING_STATUS_PAYLOAD_SIZE_INVALID         (18U)
#define XPROV_PROVISIONING_STATUS_CRC32_INVALID                (19U)
#define XPROV_PROVISIONING_STATUS_DRM_NEED_UPDATE              (20U)
#define XPROV_PROVISIONING_STATUS_UNKNOWN                      (65535U)

/* Interface version definitions. */
#define XPROV_INTERFACE_V0    (0x00000001U)

/* Provisioning server status. definitions. */
#define XPROV_SERVER_STATUS_OK                           (200U)
#define XPROV_SERVER_STATUS_UNKNOWN_REQUEST_TYPE         (512U)
#define XPROV_SERVER_STATUS_UNKNOWN_MANUFACTURER_TYPE    (513U)
#define XPROV_SERVER_STATUS_UNKNOWN_HARDWARE_ID          (514U)
#define XPROV_SERVER_STATUS_UNKNOWN_CA_ID                (515U)
#define XPROV_SERVER_STATUS_UNKNOWN_ETH_MAC_DEF          (516U)
#define XPROV_SERVER_STATUS_CA_ID_DECRYPT_FAIL           (517U)
#define XPROV_SERVER_STATUS_ETH_MAC_DECRYPT_FAIL         (518U)
#define XPROV_SERVER_STATUS_BINARY_DECRYPT_FAIL          (519U)
#define XPROV_SERVER_STATUS_DRM_INTEGRITY_FAIL           (520U)
#define XPROV_SERVER_STATUS_CRC32_INVALID                (521U)
#define XPROV_SERVER_STATUS_PAYLOAD_SIZE_INVALID         (522U)
#define XPROV_SERVER_STATUS_SERVER_UNKNOWN_ERROR         (599U)

typedef int32_t (*xprov_confirmReset_fp)(const unsigned char *provisioningName);

typedef int32_t (*xprov_notifyChallenge_fp)(const unsigned char *provisioningName,
                                            const unsigned char *challenge,
                                            uint32_t challengeSize);

typedef int32_t (*xprov_provisioning_blobset_fp)(const unsigned char *provisioningName,
                                                 uint32_t status,
                                                 uint32_t initiateCallback,
                                                 uint32_t callbackPayloadSize,
                                                 const unsigned char *callbackPayload);

typedef int32_t (*xprov_provisioning_status_fp)(const unsigned char *provisioningName,
                                                uint32_t status);

typedef int32_t (*xprov_server_status_fp)(const unsigned char *provisioningName,
                                          uint32_t status);

typedef int32_t (*xprov_payload_ready_fp)(const unsigned char *provisioningName,
                                          const uint32_t serverPayloadSize,
                                          const unsigned char *serverPayload);

typedef int32_t (*xprov_provisioning_update_fp)(const unsigned char *provisioningName,
                                                const uint32_t updateStatus);

/* xprov_notifyChallenge structure */
typedef struct xprov_notifyChallenge_cdi
{
    xprov_notifyChallenge_fp  challenge;
} xprov_notifyChallenge;

/* xprov_notifyReset structure */
typedef struct xprov_notifyReset_cdi
{
    xprov_confirmReset_fp  confirmProvisioningReset;
} xprov_notifyReset;

/* xprov_notifyBlobSet structure */
typedef struct xprov_notifyBlobSet_cdi
{
    xprov_provisioning_blobset_fp  provisioningBlobSet;
} xprov_notifyBlobSet;

/* xprov_notifyProvisioningStatus structure */
typedef struct xprov_notifyProvisioningStatus_cdi
{
    xprov_provisioning_status_fp  provisioningStatus;
} xprov_notifyProvisioningStatus;

/* xprov_notifyServerStatus structure */
typedef struct xprov_notifyServerStatus_cdi
{
    xprov_server_status_fp  serverStatus;
} xprov_notifyServerStatus;

/* xprov_notifyServerPayload structure */
typedef struct xprov_notifyServerPayload_cdi
{
    xprov_payload_ready_fp  payloadReady;
} xprov_notifyServerPayload;

/* xprov_notifyProvisioningUpdate structure */
typedef struct xprov_notifyProvisioningUpdate_cdi
{
    xprov_provisioning_update_fp  provisioningUpdate;
} xprov_notifyProvisioningUpdate;

typedef int32_t (*xprov_provision_status_fp)(const unsigned char *provisioningName,
                                             xprov_notifyProvisioningStatus statusCb);

typedef int32_t (*xprov_reset_fp)(const unsigned char *provisioningName,
                                  xprov_notifyReset resetCb);

typedef int32_t (*xprov_get_challenge_fp)(const unsigned char *provisioningName,
                                          xprov_notifyChallenge challengeCb);

typedef int32_t (*xprov_set_blob_fp)(const unsigned char *provisioningName,
                                     uint32_t payloadSize,
                                     uint32_t serverResponseCode,
                                     const unsigned char *provisioningPayload,
                                     xprov_notifyBlobSet blobHandledCb);

typedef int32_t (*xprov_get_server_payload_fp)(const unsigned char *provisioningName,
                                               xprov_notifyServerPayload payloadReadyCb);

typedef int32_t (*xprov_set_server_status_fp)(const unsigned char *provisioningName,
                                              uint32_t serverResponseCode,
                                              xprov_notifyServerStatus serverStatusCb);

typedef int32_t (*xprov_get_provisioning_update_fp)(const unsigned char *provisioningName,
                                                    xprov_notifyProvisioningUpdate updateCb);

/* xprov_api structure */
typedef struct xprov_api_cdi
{
    xprov_provision_status_fp         provisionStatus;
    xprov_get_challenge_fp            provisionChallenge;
    xprov_reset_fp                    provisionReset;
    xprov_set_blob_fp                 provisionBlob;
    xprov_set_server_status_fp        provisionServerStatus;
    xprov_get_server_payload_fp       serverPayload;
    xprov_get_provisioning_update_fp  provisioningUpdateInfo;
} xprov_api;

/* XProv_info structure */
typedef struct XProv_info_cdi
{
    unsigned char  provisioningName[XPROV_NAME_SIZE];
    xprov_api      api;
} XProv_info;

typedef int32_t (*xprov_get_provisioning_types_fp)(uint8_t *nrProvTypes);

typedef int32_t (*xprov_get_provisioning_info_fp)(XProv_info *provInfo,
                                                  uint8_t nrProvTypes);

/* XProvisionerInterfaceV0 structure */
typedef struct XProvisionerInterfaceV0_cdi
{
    uint32_t                         features;
    xprov_get_provisioning_types_fp  getProvisionTypes;
    xprov_get_provisioning_info_fp   getProvisioningInfo;
} XProvisionerInterfaceV0;

int32_t xprovisioner_initialize(const int priority);

int32_t xprovisioner_terminate(void);

int32_t xprovisioner_get_interface_versions(uint32_t *versions);

int32_t xprovisioner_get_interface(const uint32_t interfaceVersion,
                                   void *ptrInterface);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XPROV_HELPER_H__ */
/* End of File. */
