#include <stdint.h>
/*
    Copyright © 2018-2019 by Synamedia. All rights reserved

  P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef H_VGC_DRM_STATUS
#define H_VGC_DRM_STATUS

/**
* @mainpage VGC DRM status - VideoGuard DRM API
*
*
* @author Moti Glick
* @date 20/01/2011
* @version 1.0.0
*
*
* @file vgc_drm_status.h

* @brief VideoGuard DRM Client objects status flags

*
* This file contains the definitions of the VideoGuard DRM Client objects status flags
*
*/

/**
* @addtogroup VGC_DRM_DECLARATION VGC DRM Definitions
* @{
**/

/**
* @addtogroup VGC_DRM_STATUS_FLAGS_DECLARATION Status Flag Definitions
* @{
**/

/** @addtogroup VGC_DRM_SESSION_STATUS_FLAGS  Session Object Status Flags
*  @{
*/
#define VGC_DRM_SESSION_STATUS_FLAGS_OK                     0x00000001U /*!< @brief session is successfully established*/
#define VGC_DRM_SESSION_STATUS_FLAGS_ERROR                  0x00000000U /*!< @brief session establishment has failed. In this case the other bits specify the exact reason for this*/
#define VGC_DRM_SESSION_STATUS_FLAGS_USR_CRED_ERROR         0x00000002U /*!< @brief user credentials are not assigned or not setup properly*/
#define VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR              0x00000004U /*!< @brief server communication can't be performed due to connection problem*/
#define VGC_DRM_SESSION_STATUS_FLAGS_INVALID_CRED_ERROR     0x00000008U /*!< @brief session establishment has failed due to invalid user credentials*/
#define VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR       0x00000010U /*!< @brief session can't be established without the security device, which is not found or malfunctioning*/
#define VGC_DRM_SESSION_STATUS_FLAGS_DEVICE_PROBLEM         0x00000020U /*!< @brief Internal device problem*/
#define VGC_DRM_SESSION_STATUS_FLAGS_NUM_OF_DEVICES_EXCEED  0x00000040U /*!< @brief session can't be established because to much device of the same domain has opened session with server*/
#define VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR         0x00000080U /*!< @brief session operation (I.e. creation or usage of internal SAC, proximity check) failed b/c of security error (i.e. signature not match)*/
#define VGC_DRM_SESSION_STATUS_FLAGS_PROXIMITY_ERROR        0x00000100U /*!< @brief previously called VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR*/
#define VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR          VGC_DRM_SESSION_STATUS_FLAGS_PROXIMITY_ERROR /*!< @brief obsolete*/
#define VGC_DRM_SESSION_STATUS_FLAGS_HOME_NETWORK_ERROR     0x00000200
/* note that there is purposely not a VGC_DRM_SESSION status for DRMM_SESSION_STATUS_PEER_NOT_READY_ERROR 0x00000200 as this error will happen only on sac4 session, and there is no VGC sac4 session */
#define VGC_DRM_SESSION_STATUS_FLAGS_SERVER_ERROR           0x00000400U /*!< @brief Backend headend server failed to respond.  */
#define VGC_DRM_SESSION_STATUS_FLAGS_OUT_OF_RESOURCES       0x00000800U /*!< @brief There are not enough resources for this session to function properly. */
#define VGC_DRM_SESSION_STATUS_FLAGS_SERVER_BUSY            0x00001000U /*!< @brief Server is busy. */
#define VGC_DRM_SESSION_STATUS_FLAGS_CHECK_ACTIVATION       0x00004000U /*!< @brief DRM was deactivated. Consult DSAM activation object for details. */
#define VGC_DRM_SESSION_STATUS_NO_DEVICE_CERTIFICATE_ERROR  0x00020000U /*!< @brief raised on tee vendor missing ceritficate error*/

/* obsolete statuses */
#define VGC_DRM_SESSION_STATUS_SERVER_ERROR                 VGC_DRM_SESSION_STATUS_FLAGS_SERVER_ERROR       /*!< @brief obsolete*/
#define VGC_DRM_SESSION_STATUS_OUT_OF_RESOURCES             VGC_DRM_SESSION_STATUS_FLAGS_OUT_OF_RESOURCES   /*!< @brief obsolete*/
#define VGC_DRM_SESSION_STATUS_SERVER_BUSY                  VGC_DRM_SESSION_STATUS_FLAGS_SERVER_BUSY        /*!< @brief obsolete*/
#define VGC_DRM_SESSION_STATUS_CHECK_ACTIVATION             VGC_DRM_SESSION_STATUS_FLAGS_CHECK_ACTIVATION   /*!< @brief obsolete*/

/** @}
* @cond End of  VGC_DRM_SESSION_STATUS_FLAGS group belonging  @endcond
*/

/** @addtogroup VGC_DRM_SESSION_EXT_ERR  Extended Errors of Session Object Statuses
* For simplicity of printing, all values of session extended errors must be unique
*  @{
*/

#define VGC_DRM_SESSION_EXT_ERR_INVALID                                     0x0 /*!< @brief invlaid extended error  */

/* Extended errors for VGC_DRM_SESSION_STATUS_FLAGS_PROXIMITY_ERROR */
#define VGC_DRM_SESSION_EXT_ERR_PROXIMITY_GENERAL_ERROR                     0x100 /*!< @brief session general exdented error  */
/*must be the same value as EXT_ERR_PROXIMITY_TIMEOUT (0x100) for backwards compatibility */
#define VGC_DRM_SESSION_EXT_ERR_PROXIMITY_NUM_TRIES_EXCEEDED                0x101   /*!< @brief proximity failed becuase number of proxmity retries exceded */
#define VGC_DRM_SESSION_EXT_ERR_PROXIMITY_TOTAL_TIME_EXCEEDED               0x102   /*!< @brief proximity failed becuase total time for a try eceeded */
#define VGC_DRM_SESSION_EXT_ERR_PROXIMITY_COMM_ERROR                        0x106   /*!< @brief proximity failed becuase communication error i.e. other devic is not reachable*/
#define VGC_DRM_SESSION_EXT_ERR_PROXIMITY_PERIODIC_TIMEOUT                  0x107   /*!< @brief proximity failed becuase client didn't perform proximity try whithin the laste period */
#define VGC_DRM_SESSION_EXT_ERR_PROXIMITY_SUSPECTED_TTL_ERROR               0x109   /*!< @brief proximity failed becuase communication error. The reason may be that the number of routers b/w client and server is too big */

/* Extended errors for VGC_DRM_SESSION_STATUS_FLAGS_HOME_NETWORK_ERROR */
#define VGC_DRM_SESSION_EXT_ERR_HOME_NETWORK_PEER_NOT_READY                 0x103 /*!< @brief home network session failed becuase peer is not activated yet. */
/* must be the same value as EXT_ERR_PEER_NOT_READY (0x103) for backwards compatibility */
#define VGC_DRM_SESSION_EXT_ERR_HOME_NETWORK_PEER_DOMAIN_MISMATCH           0x104 /*!< @brief home network session failed becuase the two devices are not part fo the same domain */
/* must be the same value as EXT_ERR_PEER_DOMAIN_MISMATCH (0x104) for backwards compatibility */
#define VGC_DRM_SESSION_EXT_ERR_HOME_NETWORK_PEER_SESSION_DOES_NOT_EXIST    0x105 /*!< @brief home network session failed becuase peer do not recognize this session */
/* must be the same value as EXT_ERR_PEER_SESSION_DOES_NOT_EXIST (0x105) for backwards compatibility */
#define VGC_DRM_SESSION_EXT_ERR_HOME_NETWORK_PEER_NOT_IN_MEMBERSHIP_TABLE   0x108

/** @}
* @cond End of  VGC_DRM_SESSION_EXT_ERR group belonging @endcond
*/


/** @addtogroup VGC_DRM_LICENSE_STATUS_FLAGS License Object Status Flags
*  @{
*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_READY                      0x00000001U /*!< @brief license is ready for requested operation*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_OK                         VGC_DRM_LICENSE_STATUS_FLAGS_READY /*!< @brief temporary until all clients move to new name*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_ERROR                      0x00000000U /*!< @brief license is not ready. In this case the other bits specify the exact reason for thisTBD*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_LOCALIZ_NOT_ALLOWED        0x00000002U /*!< @brief localization is not allowed because security device is not present*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_SECDE_OR_CONT_NOT_ENTIL    0x00000004U /*!< @brief security device (or subscriber) is not entitled for this specific content (ie tier is invalid )*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_ENTIL_EXPIRED              0x00000008U /*!< @brief content entitlement has expired*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR           0x00000010U /*!< @brief security device is not suitable (paired) for this player device*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_CONNECTION         0x00000020U /*!< @brief secure VG DRM server communication is required in order to perform 
                                                                                                                this operation. But the session object either not set or not properly 
                                                                                                                setup for this. Client must consult the status of the session object for more details*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED            VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_CONNECTION /*!< @brief obsolete*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_COM_ERROR                  0x00000040U /*!< @brief server communication can't be performed due to connection problem*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_SERVER_ERROR               0x00000080U /*!< @brief server can't response to request due to internal error*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_REDISTRIBUTION_NOT_ALLOWED 0x00000100U /*!< @brief Redistribution of this content to the requesting device is not allowed see extended error for more details*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_CA_ERROR                   0x00000200U /*!< @brief CA system used for protection of the input content does not allow content descrambling
                                                                                    (apparently due to lack of the entitlement. Consult with the CA system for more information*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL           0x00000400U /*!< @brief see comment for VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA */
#define VGC_DRM_LICENSE_STATUS_FLAGS_DRMS_REFUSE_CREATE_SDLL    0x00000800U /*!< @brief not applicable*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_SDLL_SESSION_TIMEOUT       0x00001000U /*!< @brief not applicable*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_BAD_SESSION_STATUS         0x00002000U /*!< @brief status of a session assitiated with this licesne is no OK*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_CONCURRENCY_REFUSED        0x00004000U /*!< @brief concurrency rules do not allow playing this asset to the requesdting device*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_3RD_PARTY_SERVER_ERROR     0x00008000U /*!< @brief when requesting license form H/E, 3rd party server returned an error*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED       0x00010000U /*!< @brief playback is not allowed*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT          0x00020000U /*!< @brief ?*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL              0x00040000U /*!< @brief Access to the content is denied (unauthorized) */
#define VGC_DRM_LICENSE_STATUS_FLAGS_CDN_ERROR                  0x00080000U /*!< @brief ?*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA    VGC_DRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL  /*!< @brief There is activation data which is required for this operation and it's missing */
#define VGC_DRM_LICENSE_STATUS_REVIVE_ERROR                     0x00100000U /*!< @brief there was an error in license revival */
#define VGC_DRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR               0x01000000U /*!< @brief domain restrictions prevent exporting the content to the required device (I.e. this 
                                                                                                                    device is not in the domain)*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_CHECK_ACTIVATION           0x02000000U /*!< DRM was deactivated. Consult DSAM activation object for details*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR            0x04000000U /*!< @brief This license allow exporting to specific devices and no device object is assigned */
#define VGC_DRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE           0x08000000U /*!< @brief There is non-expired provisioning data but the requested template does not exist */
#define VGC_DRM_LICENSE_STATUS_FLAGS_INVALID_ENC_SCHEME         0x10000000U /*!< @brief encryption scheme is not valid or not supported See \ref VGC_DRM_PACKAGE_TYPE for for possible values*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE         0x20000000U /*!< @brief requested sublicense that does not (yet) exist in license) */
#define VGC_DRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE     0x40000000U /*!< @brief There is no (or expired) provisioning data thus the template is not available */
#define VGC_DRM_LICENSE_STATUS_FLAGS_INTERMEDIATE               0x80000000U /*!< @brief used by DSAM to signal that this error is intermediate and may be resolved by DRM system in short time*/
/** @}
*  @cond End of  VGC_DRM_LICENSE_STATUS_FLAGS group belonging  @endcond
*/

/** @addtogroup VGC_DRM_LICENSE_EXT_ERR Extended Errors of License Object Statuses
* For simplicity of printing, all values of license extended errors must be unique
* IMPORTANT: values of VGC_DRM_LICENSE_EXT_ERR_* must be exactly the same as internal EXT_ERR_* as in drmstatus.h.
*  @{
*/

#define VGC_DRM_LICENSE_EXT_ERR_REDISTRIBUTION_NO_REDISTRIBUTION             0x000  /*!< @brief access right BR in template restricts content to this device only. */
#define VGC_DRM_LICENSE_EXT_ERR_REDISTRIBUTION_TARGET_DEVICE_PROHIBITED      0x201  /*!< @brief specific target device id is not allowed.   */
#define VGC_DRM_LICENSE_EXT_ERR_REDISTRIBUTION_SIDELOADING_PROHIBITED        0x202  /*!< @brief sideloading is not allowed. streaming only. */
#define VGC_DRM_LICENSE_EXT_ERR_REDISTRIBUTION_DTCP_PROHIBITED               0x203  /*!< @brief dtcp content exporting is not allowed.  */
#define VGC_DRM_LICENSE_EXT_ERR_REDISTRIBUTION_AIRPLAY_PROHIBITED            0x204  /*!< @brief airplay content exporting is not allowed.   */
#define VGC_DRM_LICENSE_EXT_ERR_REDISTRIBUTION_MIRACAST_PROHIBITED           0x205  /*!< @brief miracast content exporting is not allowed.  */
#define VGC_DRM_LICENSE_EXT_ERR_REDISTRIBUTION_TARGET_DEVICE_TYPE_PROHIBITED 0x206  /*!< @brief target device type is not allowed. controlled by device specific container in template. */

/* Extended errors for VGC_DRM_LICENSE_STATUS_FLAGS_READY */
#define VGC_DRM_LICENSE_OK_EXT_NEW_LICENSE_ARRIVED          0x1
#define VGC_DRM_LICENSE_OK_EXT_NEW_EVENT                    0x2

/* Extended errors for VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE */
#define VGC_DRM_LICENSE_EXT_ERR_LICENSE_INVALID             0x0
#define VGC_DRM_LICENSE_EXT_ERR_MISSING_SUBLICENSE          0x1
#define VGC_DRM_LICENSE_EXT_ERR_TOO_MANY_SUBLICENSES        0x2
#define VGC_DRM_LICENSE_EXT_ERR_MISSING_DTCP_RULES          0x3

/* Extended errors for VGC_DRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED */
#define VGC_DRM_LICENSE_EXT_ERR_JAIL_BROKEN_DEVICE_DETECTED 0x1
#define VGC_DRM_LICENSE_EXT_ERR_MISSING_KEYS                0x2
#define VGC_DRM_LICENSE_EXT_ERR_RECORD_NOT_ALLOWED          0x3
#define VGC_DRM_LICENSE_EXT_ERR_PROXIMITY_TIMEOUT           0x100
#define VGC_DRM_LICENSE_EXT_ERR_PROXIMITY_SECURITY          0x101
#define VGC_DRM_LICENSE_EXT_ERR_PROXIMITY_CONNECTION        0x102
#define VGC_DRM_LICENSE_EXT_ERR_PEER_NOT_READY              0x103
#define VGC_DRM_LICENSE_EXT_ERR_PEER_DOMAIN_MISMATCH        0x104
#define VGC_DRM_LICENSE_EXT_ERR_PEER_SESSION_DOES_NOT_EXIST 0x105
#define VGC_DRM_LICENSE_EXT_ERR_DEVICE_NOT_ACTIVATED        0x106
#define VGC_DRM_LICENSE_EXT_ERR_NO_PROX_SESSION             0x107
#define VGC_DRM_LICENSE_EXT_ERR_DEVICE_NOT_AUTHORIZED       0x109
#define VGC_DRM_LICENSE_EXT_ERR_REVIVE_NOT_ALLOWED          0x110

/* Extended errors for VGC_DRM_LICENSE_STATUS_FLAGS_SECDE_OR_CONT_NOT_ENTIL */
#define VGC_DRM_LICENSE_EXT_ERR_INVALID_TIER                    0x1
#define VGC_DRM_LICENSE_EXT_ERR_DRMS_ERR                        0x2
#define VGC_DRM_LICENSE_EXT_ERR_WRONG_CHID                      0x3
#define VGC_DRM_LICENSE_EXT_ERR_NO_MULTI_SUBLICENSES            0x4
#define VGC_DRM_LICENSE_EXT_ERR_NO_ACID                         0x5
#define VGC_DRM_LICENSE_EXT_ERR_NO_ECM                          0x6
#define VGC_DRM_LICENSE_EXT_ERR_MISSING_ACTIVATION_DATA_ON_GW   0x7

/* Extended errors for VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR */
#define VGC_DRM_LICENSE_EXT_ERR_MISMATCH_DRMA_VERSIONS      0x1

/* Extended errors for VGC_DRM_LICENSE_STATUS_FLAGS_CA_ERROR */
#define VGC_DRM_LICENSE_EXT_ERR_CA_RECORD_ERROR             0x301
#define VGC_DRM_LICENSE_EXT_ERR_CA_PLAYBACK_ERROR           0x302

/** @}
*  @cond End of  VGC_DRM_LICENSE_EXT_ERR group belonging  @endcond
*/



/** @addtogroup VGC_DRM_LOCALIZATION_STATUS_FLAGS Localization Object Status Flags
*  @{
*/
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_READY                     0x00000001  /*!< @brief localization is ready */
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_ERROR                     0x00000000  /*!< @brief localization is not ready. In this case the other bits specify the exact reason for this*/
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_TERMINATED_LOCALLY        0x00000002  /*!< @brief not applicable */
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_TERMINATED_REMOTELY       0x00000004  /*!< @brief not applicable */
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_STREAMING_REQUIRED        0x00000008  /*!< @brief not applicable */
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_LOCALIZATION_NOT_REQUIRED 0x00000010  /*!< @brief not applicable */
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_MISSING_KEY               0x00000020  /*!< @brief key was not set into the encrypt/decrypt module */
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_HW_ERROR                  0x00000040  /*!< @brief hardware error in the encrypt/decrypt module */
#define VGC_DRM_LOCALIZATION_STATUS_FLAGS_LICENSE_ERROR             0x00000080  /*!< @brief license associated with this object doesn’t have authorizations for processing the content*/

/** @}
*  @cond End of  VGC_DRM_LOCALIZATION_STATUS_FLAGS group belonging  @endcond
*/




/** @addtogroup VGC_DRM_DEVICE_STATUS_FLAGS Device Object Status Flags
*  @{
*/
#define VGC_DRM_DEVICE_STATUS_FLAGS_OK              0x00000001U /*!< @brief device can get DRM protected content*/
#define VGC_DRM_DEVICE_STATUS_FLAGS_ERROR           0x00000000U /*!< @brief this device can't get DRM protected content*/
#define VGC_DRM_DEVICE_STATUS_FLAGS_NOT_IN_DOMAIN   0x00000002U /*!< @brief device is not part of the domain*/
#define VGC_DRM_DEVICE_STATUS_FLAGS_NOT_ACTIVE              0x00000004U /*!< @brief device is not part of the domain*/
/** @}
*  @cond End of  VGC_DRM_DEVICE_STATUS_FLAGS group belonging  @endcond
*/

/** @addtogroup VGC_DRM_MAINTENANCE_STATUS_FLAGS Maintenance Object Status Flags
*  @{
*/

/* these are the legacy maintenance statuses, to be used on the old maintenance scheme,
   without services. left here for backward compatibility.
   Except for ONLINE_REQUIRED which exists also in the new scheme.
 */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_OK                 0x00000001U /*!< @brief DRM component finished is initialization and ready to work*/
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ERROR              0x00000000U /*!< @brief DRM initialization failed or in process*/
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ACTIVATED          0x00000002U /*!< @brief DRM agent is activated*/
/* #define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ONLINE_REQUIRED 0x00000008U !< @brief DRM component need connection with DRMS in order to fully function */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_SERVER_ERROR       0x00000020U /*!< @brief DRM can't get it's information fropm server because of server error. */

/* these are the new maintenance statuses, supporting services */
/*main bits */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_GENERAL_ERROR                          0x00000000  /*!< @brief general maintenance error */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_NOT_INITIALIZED                        0x00000001  /*!< @brief DRMA is not intilized yet */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_INITIALIZATION_FAILED                  0x00000004  /*!< @brief DRMA initialization failed */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ALL_SERVICES_AVAILABLE                 0x00000002  /*!< @brief all DRM services are available for use*/
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_SERVICE_AVAILABLE                      0x00000040  /*!< @brief some of DRM services are available */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ONLINE_REQUIRED                        0x00000008  /*!< @brief DRM need connection to H/E */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_DEVICE_NOT_IDENTIFIED_BY_SERVER        0x00000010  /*!< @brief this device is not identified by the DRM server and has no DRM identity*/
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_SERVICE_ERROR                          0x00000020  /*!< @brief */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_SUSPENDED                              0x00000080  /*!< @brief this device is suspended and DRM functionality cannot be used*/
#define VGC_DRM_MAINTENANCE_STATUS_DEVICE_INFO_MISSING                          0x00000100  /*!<@brief DRM does not have device information during activation */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_MANDATORY_SERVICES_AVAILABLE           0x00000200  /*!< @brief all mandatory DRM services are available for use (all project services, excluding Hardening)*/
#define VGC_DRM_MAINTENANCE_STATUS_TEE_NOT_PROVISIONED                              0x00000400  /*!<@brief TEE provisioning information was/not set */
/* The following is deprecated (due to incorrect English), do not use!! */
#define VGC_DRM_MAINTENANCE_STATUS_DEVICE_INFO_DOES_NOT_EXISTS                  VGC_DRM_MAINTENANCE_STATUS_DEVICE_INFO_MISSING  /*!<@brief Deprecated, do not use */

/** @}
*  @cond End of  VGC_DRM_MAINTENANCE_STATUS_FLAGS group belonging  @endcond
*/

/** @addtogroup VGC_DRM_MAINTENANCE_SERVICE_FLAGS Maintenance Object Services Flags
*  @{
*/

#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_NO_AVAILABLE_SERVICES                         0x00000000  /*!< @brief No service is available */
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_GATEWAY_FUNCTIONALITY                         0x00000001  /*!< @brief GW functionality is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_VIEWING_FUNCTIONALITY                         0x00000002  /*!< @brief viewing of local content functionality is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_HEADEND_LOCALIZATION_FUNCTIONALITY            0x00000004  /*!< @brief OTT content consumption functionality is available*/
/*  available for use!!!                                                                0x00000008*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_SERVICE_HOME_NETWORK_SAC_FUNCTIONALITY        0x00000010  /*!< @brief home network SAC functionality is available*/
/*  available for use!!!                                                                0x00000020*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_LIGHT_PROXIMITY_FUNCTIONALITY                 0x00000040  /*!< @brief usage of light proximity functionality is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_RECORDING_FUNCTIONALITY                       0x00000080  /*!< @brief recording CA terminated content to local HDD functionality is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_HEADEND_SAC_FUNCTIONALITY                     0x00000100  /*!< @brief secure communication with H/E functionality is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_VIEWING_FROM_HOME_NETWORK_FUNCTIONALITY       0x00000200  /*!< @brief viewing of content form home GW functionality is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_DTCP_HARDENING_FUNCTIONALITY                  0x00010000  /*!< @brief DTCP hardening service is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_PLAYREADY_HARDENING_FUNCTIONALITY             0x00020000  /*!< @brief PlayReady hardening service is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_NETFLIX_HARDENING_FUNCTIONALITY               0x00040000  /*!< @brief Netflix hardening service is available*/
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_WIDEVINE_HARDENING_FUNCTIONALITY              0x00080000  /*!< @brief Widevine hardening service is available*/
/** @}
*  @cond End of  VGC_DRM_MAINTENANCE_SERVICE_FLAGS group belonging  @endcond
*/

/** @addtogroup VGC_DRM_MAINTENANCE_SERVICE_ERROR Maintenance Object Services Errors
*  @{
*/
#define VGC_DRM_MAINTENANCE_SECURITY_ERROR              0x00000001  /*!< @brief security error*/
#define VGC_DRM_MAINTENANCE_COMM_ERROR                  0x00000002  /*!< @brief communication error*/
#define VGC_DRM_MAINTENANCE_DRMS_ERROR                  0x00000004  /*!< @brief DRM server had an error while processing the request. In that case, the extended status will contain the DRMS response code */
#define VGC_DRM_MAINTENANCE_SERVER_BUSY_ERROR           0x00000008  /*!< @brief server is busy and can't response*/
#define VGC_DRM_MAINTENANCE_HTTP_ERROR                  0x00000010  /*!< @brief HTTP layer error occured*/
#define VGC_DRM_MAINTENANCE_SERVER_ERROR                0x00000020  /*!< @brief internal server error occured*/
#define VGC_DRM_MAINTENANCE_3RD_PARTY_SERVER_ERROR      0x00000040  /*!< @brief 3rd party server return with an error when called by DRMS while processing the request*/
#define VGC_DRM_MAINTENANCE_DRMA_INTERNAL_ERROR         0x00000080  /*!< @brief DRMA internal error*/


/** @}
*  @cond End of  VGC_DRM_MAINTENANCE_SERVICE_ERROR group belonging  @endcond
*/


/** @addtogroup VGC_DRM_CONTENT_STATUS_FLAGS Content Status Flags
*  @{
*/
#define VGC_DRM_CONTENT_STATUS_FLAGS_OK                 0x00000001U /*!< @brief DRM is ready to process content chunks*/
#define VGC_DRM_CONTENT_STATUS_FLAGS_ERROR              0x00000000U /*!< @brief DRM can't process content chunks.*/
#define VGC_DRM_CONTENT_STATUS_FLAGS_NO_HW_ATTACHED     0x00000002U /*!< @brief crypto-dma hw has been closed (this happens upon Free)*/
#define VGC_DRM_CONTENT_STATUS_FLAGS_LICENSE_ERROR      0x00000004U /*!< @brief the associated license object doesn't exist or there is a problem to get its details */
#define VGC_DRM_CONTENT_STATUS_FLAGS_LOCALIZATION_ERROR 0x00000008U /*!< @brief the associated localization object doesn't exist or its status is not OK */
#define VGC_DRM_CONTENT_STATUS_FLAGS_PLAYBACK_ERROR     0x00000010U /*!< @brief the associated playback object doesn't exist or its status is not OK */
#define VGC_DRM_CONTENT_STATUS_FLAGS_DRIVER_ERROR       0x00000020U /*!< @brief crypto-dma error */
#define VGC_DRM_CONTENT_STATUS_FLAGS_LICENSE_AUTH_ERROR 0x00000040U /*!< @brief the associated license is unauthorized */
/** @}
*  @cond End of  VGC_DRM_CONTENT_STATUS_FLAGS group belonging  @endcond
*/

/** @}
*  @cond End of VGC_DRM_STATUS_FLAGS_DECLARATION group belonging  @endcond
**/

/** @}
* @cond End of VGC_DRM_DECLARATION group belonging  @endcond
**/

#endif
