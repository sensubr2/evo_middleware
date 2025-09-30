/*  ================================================================================================
    Copyright © 2018-2019 by Synamedia. All rights reserved

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation is vested in NDS Limited and may not be
    used except in accordance with the terms of the license that you have entered into with NDS
    Limited. Use of this material without an express license from NDS Limited shall be an
    infringement of copyright and any other intellectual property rights that may be incorporated
    with this material. This software is intended for internal use only and is supplied "AS-IS" with
    no other warranty expressed or implied.
    ================================================================================================

    Product Name:       Videoguard DRM
    Component Name:     VGC - DRM SAC and Activation Monitor interface

    @brief              vgc_dsam.h
                        DSAM Activation object API interface exported by VGC_DRM
                        Used to get and monitor the state of VGDRM

    ============================================================================================= */

#ifndef H_VGCDSAM
#define H_VGCDSAM

#ifdef __cplusplus
extern "C"
{
#endif

/**
*
*
* @date 14/03/2013
* @version 1.0.0
*
*
* @file vgc_dsam.h

* @brief VideoGuard DRM DSAM-Client Activation Object interface

*
* This header contains DSAM (DRM-VGC) Activation Object method prototypes and associated definitions
*
*/
#include <stdint.h>
#include "vgc_common.h"
#include "vgc_platform.h"

/**
* @addtogroup VGC_DRM_DECLARATION VGC DRM Definitions
* @{
**/

/**
* @addtogroup VGC_DSAM_DECLARATION VGC DSAM Definitions
* @{
**/

#define VGC_DSAM_INVALID_OBJECT_HANDLE  0U /*!< @brief Invalid object handle*/

/**
 * @defgroup VGC_DSAM_STATUS VGC DSAM API Return Values
 * @{
 */
#define VGC_DSAM_STATUS_OK                  (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID, VGC_IF_DSAM, SEVERITY_NONE, 0))       /*!< Success status*/
#define VGC_DSAM_STATUS_FAIL                (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID, VGC_IF_DSAM, SEVERITY_SEVERE, 1))     /*!< Failure status */
#define VGC_DSAM_STATUS_INVALID_REQUEST     (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID, VGC_IF_DSAM, SEVERITY_SEVERE, 2))     /*!< Failure status */
#define VGC_DSAM_STATUS_NOT_IMPLEMENTED     (SYSTEM_MAKE_COMPONENT_STATUS(VGC_COMP_ID, VGC_IF_DSAM, SEVERITY_SEVERE, 3))     /*!< Failure status */

/** @brief VGC DSAM API return type */
typedef uint32_t VGC_DSAM_STATUS;
/** @}
 */

/** @defgroup VGC_DSAM_Activation_GetStatus VGC DSAM Activation Object: Status
 *@{
 */
/** @brief
    Indicates whether VGDRM is Active (has all the necessary information to support all functionalities needed for this project).
    The functionalities required in this project are based on a DSAM config file configuration.
    Note that an Active status does not mean that all types of functionalities will always succeed.
*/
typedef enum
{
    VGC_DSAM_ACTIVATION_STATUS_NOT_AVAILABLE, /*!< VGDRM’s activation status is not available yet */
    VGC_DSAM_ACTIVATION_STATUS_ACTIVE, /*!< VGDRM supports all the functionalities specified in the config file */
    VGC_DSAM_ACTIVATION_STATUS_NOT_ACTIVE /*!< VGDRM is unable to support all the functionalities specified in the config file */
} VGC_DSAM_ACTIVATION_STATUS;

/** @brief VGDRM DSAM Activation type */
typedef enum
{
    VGC_DSAM_ACTIVATION_TYPE_INVALID, /*!< Activated over-the-air (via the broadcast) */
    VGC_DSAM_ACTIVATION_TYPE_ONE_WAY, /*!< Activated over-the-air (via the broadcast) */
    VGC_DSAM_ACTIVATION_TYPE_TWO_WAY, /*!< Activated via Secure Authenticated Channel with the headend */
    VGC_DSAM_ACTIVATION_TYPE_SELF_ACTIVATION /*!< Activated over-the-air (via the broadcast) */
} VGC_DSAM_ACTIVATION_TYPE;
/** @}
 */

/** @addtogroup VGC_DSAM_ACTIVATION_ERROR_FLAGS Activation Object Error Flags. Returned by the VGC_DSAM_Activation_GetError() API
*  @{
*/
#define VGC_DSAM_ACTIVATION_ERROR_NONE                          0x00000000U        /*!< @brief no activation error */
#define VGC_DSAM_ACTIVATION_ERROR_MISSING_TOKEN                 0x00000001U        /*!< @brief not activated due to missing token */
#define VGC_DSAM_ACTIVATION_ERROR_NO_CONNECTIVITY               0x00000002U        /*!< @brief not activated due to inability to connect to the server. This may be due
                                                                                               either to a physical problem (e.g. no network) or due to lack of
                                                                                               permissions (e.g. Connectivity Permissions are set to NOT_GRANTED) */
#define VGC_DSAM_ACTIVATION_ERROR_SUSPENDED                     0x00000004U        /*!< @brief not activated because VGDRM is currently SUSPENDED */
#define VGC_DSAM_ACTIVATION_ERROR_STARTUP_INTERVAL              0x00000008U        /*!< @brief not activated because the startup interval has not elapsed */
/** @}
* @cond End of  VGC_DSAM_ACTIVATION_ERROR_FLAGS group @endcond
*/

/** @addtogroup VGC_DSAM_DEACTIVATION_REASON_E
*  @{
*/
/** @brief VGC DSAM Deactivation reason */
typedef enum
{
    VGC_DSAM_DEACTIVATION_NOT_TRIGGERED = 0,
    VGC_DSAM_DEACTIVATION_REASON_USER_REQUEST = 0x1000,             /* sdk requested deactivation */
    VGC_DSAM_DEACTIVATION_REASON_TIME_SYNC,                         /* time synchronization problem - either 0xA8 from server or detected locally */
    VGC_DSAM_DEACTIVATION_REASON_CAO,                               /* HE requested deactivation via CAO */
    VGC_DSAM_DEACTIVATION_REASON_SECURITY_SGW,                      /* 401 error from SGW */
    VGC_DSAM_DEACTIVATION_REASON_SECURITY_DRMS,                     /* This value is never used! */
    VGC_DSAM_DEACTIVATION_REASON_SECURITY_DCCS,                     /* This value is never used! */
    VGC_DSAM_DEACTIVATION_REASON_DEVICE_PROBLEM,                    /* A5 error from server */
    VGC_DSAM_DEACTIVATION_REASON_IDENTITY_VALIDATION,               /* could not verify device identifiers with identity sec obj */
    VGC_DSAM_DEACTIVATION_REASON_IDENTITY_EXPIRED_AFTER_OVERDUE,    /* detected identity running after overdue */
    VGC_DSAM_DEACTIVATION_REASON_NO_LEGIT_ISDLL,                    /* expect to renew isdll (over sac2) but found no active isdll */
    VGC_DSAM_DEACTIVATION_REASON_GENERAL_IDENTITY_PROBLEM,          /* need psychologist */
    VGC_DSAM_DEACTIVATION_REASON_USER_REQ_AND_SUSPEND,              /* client requested to deactivate and stay in suspended state */
    VGC_DSAM_DEACTIVATION_REASON_WM_ELIMINATED,                     /* The revocation server has sent an 'eliminate' command and device registration was revoked */
    VGC_DSAM_DEACTIVATION_REASON_USER_REQ_AND_SUSPEND_REMOVED,      /* ONLY FOR INTERNAL USE - client requested to deactivate and stay in suspended state, then the caller requested to remove the suspention */
    /* if there are more deactivation reason (see DEACTIVATION_REASON_E), add them here */
    VGC_DSAM_DEACTIVATION_REASON_UKNOWN = 0x01000000                /* This value is returned when the mapping of DEACTIVATION_REASON_E to VGC_DSAM_DEACTIVATION_REASON_E failed. */
} VGC_DSAM_DEACTIVATION_REASON_E;
/** @}
 */
/** @}
* @cond End of  VGC_DSAM_DEACTIVATION_REASON_E group @endcond
*/

/** @defgroup VGC_DSAM_ACTIVE_SERVICE VGC DSAM Activation Object: Active Services Bitmap Definition
*   Service (functionality) currently supported by VGDRM
*   Indicates that VGDRM has all the necessary information to support a specific functionality.
*   Note that while a service is supported, the functionality itself may not necessarily succeed.
 *@{
 */
#define VGC_DSAM_ACTIVE_SERVICE_NONE                0x00000000U /*!< no service is active. */
#define VGC_DSAM_ACTIVE_SERVICE_PVR                 0x00000001U /*!< PVR (Live, Recording, Playback etc.) */
#define VGC_DSAM_ACTIVE_SERVICE_HN_SAC              0x00000002U /*!< Secure channel communication between devices in home network */
#define VGC_DSAM_ACTIVE_SERVICE_HEADEND_SAC         0x00000004U /*!< Secure channel communication between device and VGDRM headend */
#define VGC_DSAM_ACTIVE_SERVICE_GW                  (0x00000008U | VGC_DSAM_ACTIVE_SERVICE_HN_SAC) /*!< Gateway functionality - ability to securely send broadcast content to another device, in addition to PVR functionality. */
#define VGC_DSAM_ACTIVE_SERVICE_OTT                 (0x00000010U | VGC_DSAM_ACTIVE_SERVICE_HEADEND_SAC) /*!< Over-The-Top functionality - ability to securely acquire content from the headend */
#define VGC_DSAM_ACTIVE_SERVICE_DTCP_HARDENING      0x00010000U /*!< DTCP hardening service is active */
#define VGC_DSAM_ACTIVE_SERVICE_PLAYREADY_HARDENING 0x00020000U /*!< PlayReady hardening service is active. */
#define VGC_DSAM_ACTIVE_SERVICE_NETFLIX_HARDENING   0x00040000U /*!< Netflix hardening service is active */
#define VGC_DSAM_ACTIVE_SERVICE_WIDEVINE_HARDENING  0x00080000U /*!< Widevine hardening service is active */
#define VGC_DSAM_ACTIVE_SERVICE_SERVER_SECURE_TIME         0x00100000U /*!< Secure time availability*/
/** @}
 */
/** @}
 */

/** @defgroup VGC_CONNECTIVITY_PERMISSION : Connectivity permission definition
 *@{
 */
#define VGC_CONNECTIVITY_PERMISSION_NOT_GRANTED             0x00U   /*!< no communication with Headend is allowed (neither DRMA internal nor MW SAC protected messages.*/
#define VGC_CONNECTIVITY_PERMISSION_GRANTED                 0x01U   /*!< any type of communication with Headend is allowed*/
#define VGC_CONNECTIVITY_PERMISSION_UPON_CLIENT_REQUEST     0x02U   /*!< Network connectivity with SGW to be allowed only after external client request for SGW connection */
/** @}
 */
/** @}
 */

/** @defgroup VGC_DSAM_Activation_GetSacStatus VGC DSAM Activation Object: SAC Status
 *@{
 */
/** @brief VGDRM SAC status */
typedef enum
{
    VGC_DSAM_SAC_STATUS_OK, /*!< A Secure Authenticated Channel (SAC) is available with the headend. */
    VGC_DSAM_SAC_STATUS_FAILED, /*!< Failed to establish a Secure Authenticated Channel with the headend. */
    VGC_DSAM_SAC_STATUS_IN_PROGRESS, /*!< DSAM has requested establishment a Secure Authenticated Channel with the headend and is awaiting a response */
    VGC_DSAM_SAC_STATUS_FAILED_IN_PROGRESS, /*!< DSAM has requested establishment of Secure Authenticated Channel with the headend after
                                                 at least one failure during the current progression (of automated attempts) to establish SAC.  */
    VGC_DSAM_SAC_STATUS_NOT_ESTABLISHED /*!< A Secure Authenticated Channel has not been established with the headend. */
} VGC_DSAM_SAC_STATUS;
/** @}
 */

/** @defgroup VGC_DSAM_Activation_SetNotify VGC DSAM Activation Object: Status Notification
 *@{
 */
/** @brief VGC DSAM Activation notification type */
typedef enum
{
    VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION = 0x01, /*!< Notification includes an activation status update */
    VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC        = 0x02, /*!< Notification includes a SAC status update */
    VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES   = 0x04,  /*!< Notification includes a 'services supported' update */
    VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ENTER_IDLE = 0x08,  /*!< Notification includes a 'enter idle mode' update */
    VGC_DSAM_ACTIVATION_NOTIFY_TYPE_EXIT_IDLE = 0x10  /*!< Notification includes a 'exit idle mode' update */
} VGC_DSAM_ACTIVATION_NOTIFY_TYPE;
/** @}
 */


/** @defgroup VGC_DSAM_Activation_PerformOperation VGC DSAM Activation Object: Perform Operation
 *@{
 */
/** @brief VGC DSAM Operation Type */
typedef enum
{
    VGC_DSAM_OPERATION_TYPE_PARTIALLY_REACTIVATE,               /*!< Request removal of all DRM activation data. DRM will cease functioning, but domain and device ID are retained for further use. */
    VGC_DSAM_OPERATION_TYPE_FULL_REACTIVATE,                    /*!< Request removal of all DRM activation data. DRM ceases to function */
    VGC_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND,        /*!< Request removal of all DRM activation data. DRM ceases to function, including communication with headend until a @ref VGC_DSAM_OPERATION_TYPE_ACTIVATE operation is performed. */
    VGC_DSAM_OPERATION_TYPE_REFRESH_ACTIVATION,                 /*!< Request a refresh of DRM activation data. */
    VGC_DSAM_OPERATION_TYPE_ACTIVATE,                           /*!< Cancel an earlier @ref VGC_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND operation by enabling headend communication. */
    VGC_DSAM_OPERATION_TYPE_ATTEMPT_ACTIVATION,                 /*!< Attempt to fully activate unless DRM is suspended or within the startup delay interval */
    VGC_DSAM_OPERATION_TYPE_REFRESH_DEVICE_LIST,                /*!< Request refresh of device list data */
    VGC_DSAM_OPERATION_TYPE_REFRESH_PROVISIONING,               /*!< Request refresh of provisioning data */
    VGC_DSAM_OPERATION_TYPE_ADD_DTCP_HARDENING_SERVICE,         /*!< Request for adding support of DTCP hardening service. */
    VGC_DSAM_OPERATION_TYPE_ADD_PLAYREADY_HARDENING_SERVICE,    /*!< Request for adding support of PlayReady hardening service. */
    VGC_DSAM_OPERATION_TYPE_ADD_NETFLIX_HARDENING_SERVICE,      /*!< Request for adding support of Netflix hardening service. */
    VGC_DSAM_OPERATION_TYPE_ADD_WIDEVINE_HARDENING_SERVICE,     /*!< Request for adding support of Widevine hardening service. */
    VGC_DSAM_OPERATION_TYPE_REMOVE_DTCP_HARDENING_SERVICE,      /*!< Request for removing support of DTCP hardening service. */
    VGC_DSAM_OPERATION_TYPE_REMOVE_PLAYREADY_HARDENING_SERVICE, /*!< Request for removing support of PlayReady hardening service. */
    VGC_DSAM_OPERATION_TYPE_REMOVE_NETFLIX_HARDENING_SERVICE,   /*!< Request for removing support of Netflix hardening service. */
    VGC_DSAM_OPERATION_TYPE_REMOVE_WIDEVINE_HARDENING_SERVICE,  /*!< Request for removing support of Widevine hardening service. */
    VGC_DSAM_OPERATION_TYPE_REMOVE_USER_DATA                    /*!< Request removal of all DRM USER DATA. DRM ceases to function */
} VGC_DSAM_OPERATION_TYPE;
/** @}
 */

/** @}
* @cond End of VGC_DSAM_DECLARATION group belonging @endcond
**/

/** @}
* @cond End of VGC_DRM_DECLARATION group belonging @endcond
**/


/** @defgroup VGC_DSAM_Activation_EstablishConnection VGC DSAM Activation Object: Establish Connection
 *@{
 */
 /** @brief VGC DSAM Connection Permission Result */
typedef enum
{
    VGC_DSAM_CONNECTION_ALLOWED,                            /*!< Connection attempt was allowed. */
    VGC_DSAM_CONNECTION_DENIED_ALREADY_CONNECTED,           /*!< Connection attempt was denied because SAC is already connected. */
    VGC_DSAM_CONNECTION_DENIED_NO_CONNECTIVITY,             /*!< Connection attempt was denied because there is no internet connectivity. */
    VGC_DSAM_CONNECTION_DENIED_NO_IDENTITY,                 /*!< Connection attempt was denied because DRM is not activated. */
    VGC_DSAM_CONNECTION_DENIED_RECENT_FAILURE,              /*!< Connection attempt was denied because it is within a minimum retry interval. */
    VGC_DSAM_CONNECTION_DENIED_SAC_CREATION_IN_PROGRESS,    /*!< Connection attempt was denied because DRM is not activated, however SAC creation is in progress. */
    VGC_DSAM_CONNECTION_DENIED_GENERAL_ERROR,               /*!< Connection attempt was denied because of a general error. */
    VGC_DSAM_CONNECTION_DENIED_SUSPENDED                    /*!< Connection attempt was denied because the DRM client is suspended. */
} VGC_DSAM_CONNECTION_PERMISSION_RESULT;
/** @}
 */


/** @addtogroup VGC_DSAM_FUNCTIONS DSAM Functions
*@{
*/

/** @defgroup VGC_DSAM_IF_CTRL VGC DSAM Interface: Initialization and Termination
 *@{
 */

/** @brief Initialization method of the VGC_DSAM Interface.
 *  This method initializes the VGC_DSAM interface of the VGC.
 *  @retval VGC_DSAM_STATUS_OK if initialization succeeded, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL if initialization failed.
 */
VGC_DSAM_STATUS VGC_DSAM_Init(void);

/** @brief Termination method of the VGC_DSAM Interface.
 *  This method terminates the VGC_DSAM interface of the VGC.
 *  @retval VGC_DSAM_STATUS_OK
 */
VGC_DSAM_STATUS VGC_DSAM_Term(void);
/**@}
  */


/** @defgroup VGC_DSAM_Activation VGC DSAM Activation class
 *@{
 */

/** @brief Create a VGC DSAM Activation Object
 *  @param[out]  handle - pointer to the object handle to be returned to a client
 *  @retval     VGC_DSAM_STATUS_OK if an activation object has successfully been created or,
 *  @retval     VGC_DSAM_STATUS_FAIL otherwise
 *
 *  Create a new VGC DSAM Activation object
 */

VGC_DSAM_STATUS VGC_DSAM_Activation_CreateObject(uint32_t *handle);

/** @brief Destroy a VGC DSAM Activation Object
 *  @param[in]  handle - the handle of the activation object to be destroyed
 *  @retval     VGC_DSAM_STATUS_OK if the object identified by the supplied handle is destroyed or,
 *  @retval     VGC_DSAM_STATUS_FAIL otherwise.
 *
 *  Destroy an existing VGC DSAM Activation Object
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_DestroyObject(uint32_t handle);

/*===========================================================================*/
/** @brief Get the Status of the Activation object
 *  @param[in]  handle - Activation object handle received from VGC_DSAM_Activation_CreateObject
 *  @param[out] p_activation_status - see @ref VGC_DSAM_ACTIVATION_STATUS
 *  @retval VGC_DSAM_STATUS_OK if the activation object status was successfully retrieved, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_GetStatus(uint32_t handle, uint32_t  *p_activation_status);

/*===========================================================================*/
/** @brief Get the date and type of the last activation if ever occured.
 *  @param[in]  handle - Activation object handle received from VGC_DSAM_Activation_CreateObject
 *  @param[out] p_recepetion_time - the timestamp in SVP time of the last successful reception of activation info (one or two way)
                                    see @ref SYSTEMTIME_TIMEDATE format
 *  @param[out] p_recepetion_type - activation type of the last activation info that was received.
                                    this can be one-way, two-way, invalid if activation never succeeded or self activation in case of h/e-less activation.
                                    see @ref VGC_DSAM_ACTIVATION_TYPE
 *  @retval VGC_DSAM_STATUS_OK if the activation object status was successfully retrieved, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_GetLastReceptionData(uint32_t handle, SYSTEMTIME_TIMEDATE *p_recepetion_time, uint32_t *p_recepetion_type);


/*===========================================================================*/
/** @brief Gets the services supported by VGDRM
 *  @param[in]  handle - Activation object handle received from VGC_DSAM_Activation_CreateObject
 *  @param[out] active_services - a bitmap representing the services currently available, see @ref VGC_DSAM_ACTIVE_SERVICE
 *  @retval VGC_DSAM_STATUS_OK if the activation object services were successfully retrieved, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_GetServices(uint32_t handle, uint32_t  *active_services);

/*===========================================================================*/
/** @brief Get VGDRM SAC status and errors relevant to it
 *  @param[in]  handle - Activation object handle received from VGC_DSAM_Activation_CreateObject
 *  @param[out] sac_status - The current status of the Secure Authenticated Channel, see @ref VGC_DSAM_SAC_STATUS
 *  @param[out] sac_error - Reports any error associated with the SAC, see @ref VGC_DRM_SESSION_STATUS_FLAGS
 *  @param[out] sac_extended_error - An additional specific error used for debugging purposes
 *  @retval VGC_DSAM_STATUS_OK if the SAC status was successfully retrieved, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_GetSacStatus(uint32_t handle, uint32_t *sac_status, uint32_t *sac_error, uint32_t *sac_extended_error);


/*===========================================================================*/
/** @brief Get VGDRM activation error code.
 *  Error codes are to be displayed to the user via a diagnostic screen and used by customer services
 *  to remotely identify and resolve DRM related issues.

 *  @param[in]  handle      - Activation object handle received from VGC_DSAM_Activation_CreateObject
 *  @param[out] error_code  - Activation error code(s). Either a single or a bitwise "OR" of multiple error codes see VGC_DSAM_ACTIVATION_ERROR_FLAGS.
 *  @retval VGC_DSAM_STATUS_OK if an error code or codes were successfully retrieved, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_GetError(uint32_t handle, uint32_t  *error_code);

/*===========================================================================*/
/**  @brief NotifyStatus method

 *  Sets a notification function that should be called on any change of the Activation status / SAC status
 *  or VGDRM services currently supported
*/

/**
 *  @param[in]  handle          - Identifies the activation object for which this notification is being raised
 *  @param[in]  notify_type     - A bitmap identifying one or a combination of notification types, see @ref VGC_DSAM_ACTIVATION_NOTIFY_TYPE
 *  @param[in]  client_cookie   - 3rd argument supplied in VGC_DSAM_Activation_SetNotify() function
 */
typedef void VGC_DSAM_Activation_NotifyStatus(uint32_t handle, uint32_t notify_type, uintptr_t client_cookie);

/** @brief Notify status callback function
 *  @param[in]  handle          - Activation object handle received from @ref VGC_DSAM_Activation_CreateObject
 *  @param[in]  notify_func     - Pointer to notification callback function.
 *  @param[in]  client_cookie   - pointer to be provided in the 3rd argument of every callback of the notification function
 *  @retval VGC_DSAM_STATUS_OK if a status notification function was successfully set, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_SetNotify(uint32_t handle, VGC_DSAM_Activation_NotifyStatus *notify_func, uintptr_t client_cookie);

/*===========================================================================*/
/** @brief  This method sets the connection properties for SAC and activation communication.
 *  @param[in] handle        - Activation object handle received from @ref VGC_DSAM_Activation_CreateObject
 *  @param[in] url_type      - contains the url_type value for this request. See \ref VGC_URL_TYPE for list of possible values
 *  @param[in] p_server_host   - NULL terminated ASCII string representing the server host name.
 *  @param[in] server_port   - contains the port value for this request.
 *  @param[in] p_server_target - NULL terminated ASCII string representing the server target application.
 *  @retval VGC_DSAM_STATUS_OK if a status notification function was successfully set, or
 *  @retval VGC_DSAM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_SetConnectionProperties(uint32_t        handle,
        uint32_t        url_type,
        const uint8_t   *p_server_host,
        uint16_t        server_port,
        const uint8_t   *p_server_target);

/*===========================================================================*/
/** @brief This method is used to perform an operation on DRM activation data.
  *  @param[in]  handle        - Activation object handle received from @ref VGC_DSAM_Activation_CreateObject
  *  @param[in]  operation     - The operation to perform. See \ref VGC_DSAM_OPERATION_TYPE for list of possible values
  *  @retval VGC_DSAM_STATUS_OK if the operation completed successfully, or
  *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
  */
VGC_DSAM_STATUS VGC_DSAM_Activation_PerformOperation(uint32_t handle, VGC_DSAM_OPERATION_TYPE operation);


/*===========================================================================*/
/** @brief This method sets the user credential token used by DRM for activation.
@param[in]  handle    - Activation object handle received from @ref VGC_DSAM_Activation_CreateObject@param[in] token_type - type of the token. See \ref VGC_TOKEN_TYPE for list of possible values.
@param[in] token_type - type of the token. See \ref VGC_TOKEN_TYPE for list of possible values.
@param[in] token - byte array carrying the token
@param[in] token_length - length of the token

@retval #VGC_DSAM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DSAM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
@retval #VGC_DSAM_STATUS_FAIL if the operation failed.
*/

VGC_DSAM_STATUS VGC_DSAM_Activation_SetCredentialToken(uint32_t handle, uint32_t token_type, const uint8_t *token, uint32_t token_length);


/**  @brief VGC_DSAM_Activation_SetConnectivityPermission method
This method sets the user permission for  connection usage.
if set to VGC_CONNECTIVITY_PERMISSION_NOT_GRANTED, DRMA should initiate no communication with the Headend
even if physical connection is available.

@param[in] vgc_connectivity_permission - sets the user connectivity  permission. See \ref VGC_CONNECTIVITY_PERMISSION for list of possible values.

@retval #VGC_DSAM_STATUS_OK if the operation completed successfully, or
@retval #VGC_DSAM_STATUS_FAIL if the operation failed.
*/

VGC_DSAM_STATUS VGC_DSAM_Activation_SetConnectivityPermission(uint32_t vgc_connectivity_permission);

/** @}
*  @cond End of VGC_DSAM_Activation group belonging @endcond
**/

/*===========================================================================*/
/** @brief Get the date and type of the last deactviation if ever occured.
*  @param[in]  handle - Activation object handle received from VGC_DSAM_Activation_CreateObject
*  @param[out] p_deactivation_reason - deactivation reason of the last deactivation that occurred.
                                                      see @ref VGC_DSAM_DEACTIVATION_REASON_E
*  @param[out] p_deactivation_time - the timestamp of the last deactivation that occurred.
                                                      see @ref SYSTEMTIME_TIMEDATE format
*  @retval VGC_DSAM_STATUS_OK if the deactivation data information was successfully retrieved, or
*  @retval VGC_DSAM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
*  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_GetLastDeactivationData(uint32_t handle, VGC_DSAM_DEACTIVATION_REASON_E *p_deactivation_reason, SYSTEMTIME_TIMEDATE *p_deactivation_time);

/*===========================================================================*/
/** @brief  This method triggers establishment of SAC with the headend default SGW if it is allowed by the connectivity permissions and there is internet connectivity.
 *          The method would typically be used when there is a need to protect HTTP transactions for middleware or application services and SAC has not yet been established.
 *          This method has no effect if SAC is already established. When DSAM is configured for SAC to be always connected, the only case that SAC would not be established
 *          would be if the randomized time for establishing SAC during the start-up interval has not been reached. In this case, the start-up interval would be cancelled.
 *          The method outputs the result of checking whether it is possible to establish SAC in the connectivity permission result. In case the result is VGC_DSAM_CONNECTION_ALLOWED or
 *          VGC_DSAM_CONNECTION_DENIED_SAC_CREATION_IN_PROGRESS there will be a subsequent notification of SAC status when the attempt to establish SAC is completed.
 *  @param[in]  handle                         - Activation object handle received from @ref VGC_DSAM_Activation_CreateObject.
 *  @param[out] p_connection_permission_result - The result of checking whether it is possible to establish SAC. See \ref VGC_DSAM_CONNECTION_PERMISSION_RESULT for list of possible values.

 *  @retval VGC_DSAM_STATUS_OK if the request was processed successfully. The connection permission result is conveyed in the output parameter
 *  @retval VGC_DSAM_STATUS_INVALID_REQUEST if one or more parameters are invalid, or
 *  @retval VGC_DSAM_STATUS_STATUS_FAIL otherwise.
 */
VGC_DSAM_STATUS VGC_DSAM_Activation_EstablishConnection(uint32_t handle, VGC_DSAM_CONNECTION_PERMISSION_RESULT *p_connection_permission_result);

#ifdef __cplusplus
}
#endif

/** @}
*  @cond End of VGC_DSAM_FUNCTIONS group belonging @endcond
**/

#endif


