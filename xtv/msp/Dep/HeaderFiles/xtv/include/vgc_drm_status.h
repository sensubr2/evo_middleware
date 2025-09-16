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
* @addtogroup VGC_DRM_STATUS_FLAGS_DECLARATION VGC DRM Definitions
* @{
**/

/** @addtogroup VGC_DRM_SESSION_STATUS_FLAGS  Session object status flags
*  @{
*/
#define VGC_DRM_SESSION_STATUS_FLAGS_OK						0x00000001U /*!< @brief session is successfully established*/
#define VGC_DRM_SESSION_STATUS_FLAGS_ERROR					0x00000000U /*!< @brief session establishment has failed. In this case the other bits specify the exact reason for this*/
#define VGC_DRM_SESSION_STATUS_FLAGS_USR_CRED_ERROR			0x00000002U /*!< @brief user credentials are not assigned or not setup properly*/
#define VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR				0x00000004U /*!< @brief server communication can't be performed due to connection problem*/
#define VGC_DRM_SESSION_STATUS_FLAGS_INVALID_CRED_ERROR		0x00000008U /*!< @brief session establishment has failed due to invalid user credentials*/
#define VGC_DRM_SESSION_STATUS_FLAGS_SEC_DEVICE_ERROR		0x00000010U /*!< @brief session can't be established without the security device, which is not found or malfunctioning*/
#define VGC_DRM_SESSION_STATUS_FLAGS_DEVICE_PROBLEM			0x00000020U /*!< @brief Internal device problem*/
#define VGC_DRM_SESSION_STATUS_FLAGS_NUM_OF_DEVICES_EXCEED	0x00000040U /*!< @brief session can't be established because to much device of the same domain has opened session with server*/
#define VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR			0x00000080U /*!< @brief session operation (I.e. creation or usage of intrenal SAC, proximity check) failed b/c of security error (i.e. signature not match)*/
#define VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR			0x00000100U /*!< @brief request over session failed b/c response wasn't received in the required time*/
/* note that there is purposely not a VGC_DRM_SESSION status for DRMM_SESSION_STATUS_PEER_NOT_READY_ERROR 0x00000200 as this error will happen only on sac4 session, and there is no VGC sac4 session */
#define VGC_DRM_SESSION_STATUS_SERVER_ERROR        			0x00000400U /*!< @brief backend H/E server fails to response  */
#define VGC_DRM_SESSION_STATUS_OUT_OF_RESOURCES				0x00000800U /*!< @brief there are not enough resources for this session to function properly */
#define VGC_DRM_SESSION_STATUS_SERVER_BUSY					0x00001000U /*!< @brief server is busy */
#define VGC_DRM_SESSION_STATUS_CHECK_ACTIVATION				0x00004000U /*!< @drm was deactivated, consult DSAM activation object for details */
/** @}
* End of  VGC_DRM_SESSION_STATUS_FLAGS group belonging
*/

/** @addtogroup VGC_DRM_LICENSE_STATUS_FLAGS License object status flags
*  @{
*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_READY						0x00000001U /*!< @brief license is ready for requested operation*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_OK							VGC_DRM_LICENSE_STATUS_FLAGS_READY /*!< @brief temporary until all clients move to new name*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_ERROR						0x00000000U /*!< @brief license is not ready. In this case the other bits specify the exact reason for thisTBD*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_LOCALIZ_NOT_ALLOWED		0x00000002U /*!< @brief localization is not allowed because security device is not present*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_SECDE_OR_CONT_NOT_ENTIL	0x00000004U /*!< @brief security device (or subscriber) is not entitled for this specific content (ie tier is invalid )*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_ENTIL_EXPIRED				0x00000008U /*!< @brief content entitlement has expired*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR			0x00000010U /*!< @brief security device is not suitable (paired) for this player device*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED			0x00000020U /*!< @brief secure VG DRM server communication is required in order to perform 
                                                                               										this operation. But the session object either not set or not properly 
                                                                               										setup for this. Client must consult the status of the session object for more details.*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_COM_ERROR					0x00000040U /*!< @brief server communication can't be performed due to connection problem*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_SERVER_ERROR				0x00000080U /*!< @brief server can't response to request due to internal error*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_CA_ERROR					0x00000200U /*!< @brief CA system used for protection of the input content does not allow content descrambling
																					(apparently due to lack of the entitlement. Consult with the CA system for more information*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL			0x00000400U /*!< @brief not applicable*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_DRMS_REFUSE_CREATE_SDLL	0x00000800U /*!< @brief not applicable*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_SDLL_SESSION_TIMEOUT		0x00001000U /*!< @brief not applicable*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED		0x00010000U /*!< @brief playback is not allowed*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT          0x00020000U /*!< @brief ?*/                
#define VGC_DRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL              0x00040000U /*!< @brief Access to the content is denied (unauthorized) */        
#define VGC_DRM_LICENSE_STATUS_FLAGS_CDN_ERROR					0x00080000U /*!< @brief ?*/         
#define VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA	0x00100000U /*!< @brief There is activation data which is required for this operation and it's missing */
#define VGC_DRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR				0x01000000U /*!< @brief domain restrictions prevent exporting the content to the required device (I.e. this 
                                                                             	 									device is not in the domain)*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR			0x04000000U /*!< @brief This license allow exporting to specific devices and no device object is assigned */
#define VGC_DRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE			0x08000000U /*!< @brief There is non-expired provisioning data but the requested template does not exist */
#define VGC_DRM_LICENSE_STATUS_FLAGS_INVALID_ENC_SCHEME			0x10000000U /*!< @brief encryption scheme is not valid or not supported See \ref VGC_DRM_PACKAGE_TYPE for for possible values*/
#define VGC_DRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE			0x20000000U /*!< @brief requested sublicense that does not (yet) exist in license) */
#define VGC_DRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE		0x40000000U /*!< @brief There is no (or expired) provisioning data thus the template is not available */                
#define VGC_DRM_LICENSE_STATUS_FLAGS_RESERVED					0x80000000U /*!< @brief reserved for DSAM */                
/** @}
* End of  VGC_DRM_LICENSE_STATUS_FLAGS group belonging
*/

/** @addtogroup VGC_DRM_DEVICE_STATUS_FLAGS Device object status flags
*  @{
*/
#define VGC_DRM_DEVICE_STATUS_FLAGS_OK				0x00000001U /*!< @brief device can get DRM protected content*/
#define VGC_DRM_DEVICE_STATUS_FLAGS_ERROR			0x00000000U /*!< @brief this device can't get DRM protected content*/
#define VGC_DRM_DEVICE_STATUS_FLAGS_NOT_IN_DOMAIN	0x00000002U /*!< @brief device is not part of the domain*/
#define VGC_DRM_DEVICE_STATUS_FLAGS_NOT_ACTIVE				0x00000004U /*!< @brief device is not part of the domain*/
/** @}
* End of  VGC_DRM_DEVICE_STATUS_FLAGS group belonging
*/

/** @addtogroup VGC_DRM_MAINTENANCE_STATUS_FLAGS Maintenance object status flags
*  @{
*/

/* these are the legacy maintenance statuses, to be used on the old maintenance scheme,
   without services. left here for backward compatibility.
   Except for ONLINE_REQUIRED which exists also in the new scheme.
 */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_OK					0x00000001U /*!< @brief DRM component finished is initialization and ready to work*/
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ERROR				0x00000000U /*!< @brief DRM initialization failed or in process*/
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ACTIVATED          0x00000002U /*!< @brief DRM agent is activated*/
/* #define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ONLINE_REQUIRED	0x00000008U !< @brief DRM component need connection with DRMS in order to fully function */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_SERVER_ERROR		0x00000020U /*!< @brief DRM can't get it's information fropm server because of server error. */

/* these are the new maintenance statuses, supporting services */
/*main bits */
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_GENERAL_ERROR							0x00000000  
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_NOT_INITIALIZED						0x00000001	 
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_INITIALIZATION_FAILED					0x00000004	 
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ALL_SERVICES_AVAILABLE					0x00000002
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_SERVICE_AVAILABLE						0x00000040
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_ONLINE_REQUIRED						0x00000008
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_DEVICE_NOT_IDENTIFIED_BY_SERVER		0x00000010
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_SERVICE_ERROR							0x00000020
#define VGC_DRM_MAINTENANCE_STATUS_FLAGS_SUSPENDED								0x00000080


/*service bits  */
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_NO_AVAILABLE_SERVICES							0x00000000
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_GATEWAY_FUNCTIONALITY							0x00000001   
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_VIEWING_FUNCTIONALITY							0x00000002   
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_HEADEND_LOCALIZATION_FUNCTIONALITY			0x00000004   
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_PLAYREADY_FUNCTIONALITY						0x00000008   
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_SERVICE_HOME_NETWORK_SAC_FUNCTIONALITY		0x00000010   
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_DTCP_FUNCTIONALITY							0x00000020   
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_LIGHT_PROXIMITY_FUNCTIONALITY					0x00000040   
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_RECORDING_FUNCTIONALITY						0x00000080
#define VGC_DRM_MAINTENANCE_SERVICE_FLAGS_HEADEND_SAC_FUNCTIONALITY						0x00000100

/*error per service bits */
#define VGC_DRM_MAINTENANCE_SECURITY_ERROR				0x00000001
#define VGC_DRM_MAINTENANCE_COMM_ERROR					0x00000002
#define VGC_DRM_MAINTENANCE_DRMS_ERROR					0x00000004	/* in that case, the extended status will contain the DRMS response code */
#define VGC_DRM_MAINTENANCE_SERVER_BUSY_ERROR			0x00000008
#define VGC_DRM_MAINTENANCE_HTTP_ERROR					0x00000010
#define VGC_DRM_MAINTENANCE_SERVER_ERROR				0x00000020
#define VGC_DRM_MAINTENANCE_3RD_PARTY_SERVER_ERROR		0x00000040
#define VGC_DRM_MAINTENANCE_DRMA_INTERNAL_ERROR			0x00000080


/** @}
* End of  VGC_DRM_MAINTENANCE_STATUS_FLAGS group belonging
*/

/** @addtogroup VGC_DRM_CONTENT_STATUS_FLAGS content object status flags
*  @{
*/
#define VGC_DRM_CONTENT_STATUS_FLAGS_OK					0x00000001U /*!< @brief DRM is ready to process content chunks*/
#define VGC_DRM_CONTENT_STATUS_FLAGS_ERROR				0x00000000U /*!< @brief DRM can't process content chunks.*/
#define VGC_DRM_CONTENT_STATUS_FLAGS_NO_HW_ATTACHED		0x00000002U /*!< @crypto-dma hw has been closed (this happens upon Free)*/
#define VGC_DRM_CONTENT_STATUS_FLAGS_LICENSE_ERROR		0x00000004U /*!< @the associated license was unauthorized */
#define VGC_DRM_CONTENT_STATUS_FLAGS_LOCALIZATION_ERROR	0x00000008U /*!< @the sassociated localization/playback object is unauthorized */
#define VGC_DRM_CONTENT_STATUS_FLAGS_PLAYBACK_ERROR		0x00000010U /*!< @the status of the associated playback object is not OK */
#define VGC_DRM_CONTENT_STATUS_FLAGS_DRIVER_ERROR		0x00000020U /*!< @crypto-dma error */
/** @}
* End of  VGC_DRM_CONTENT_STATUS_FLAGS group belonging
*/

/** @addtogroup VGC_DRM_PLAYREADY_STATUS_FLAGS content object status flags
*  @{
*/
#define VGC_DRM_PLAYREADY_STATUS_FLAGS_OK					0x00000001U /*!< @brief DRM Playready is prepared*/
#define VGC_DRM_PLAYREADY_STATUS_FLAGS_ERROR				0x00000000U /*!< @brief DRM Playready isn't prepared.*/
/** @}
* End of  VGC_DRM_CONTENT_STATUS_FLAGS group belonging
*/

/** @}
* End of VGC_DRM_STATUS_FLAGS_DECLARATION group belonging
**/

#endif
