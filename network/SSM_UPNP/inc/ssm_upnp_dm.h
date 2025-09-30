/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material..
*/

#ifndef SSM_UPNP_DM_H
#define SSM_UPNP_DM_H

/** @addtogroup SSM_API
    @{
*/

/** @defgroup SSM_UPNP_DM SSM UPNP DEVICE MANAGER class

*/


/** @addtogroup SSM_UPNP_DM
    @{
*/


#include "ssm_upnp_common.h"
#include "systemstring.h"
#include "ssm_upnp.h"
#include "systemutil_xml.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t SSM_UPNP_DM_USER_TAG;          /*!< Type definition for user tag for action tracking. */
typedef uint32_t SSM_UPNP_DM_DEVICE_HANDLE;     /*!< Type definition for handle to device. */
typedef uint32_t SSM_UPNP_DM_HANDLE;            /*!< Type definition for handle to device manager. */
typedef uint32_t SSM_UPNP_DM_TYPE;              /*!< Type definition for device manager device types. */


/** @brief  Callback type definition for SSM to notify a registered device manager client about a device.

    This callback will be invoked when the device is enabled (as opposed to when it is created) since at this
    point all the necessary services should have been added to the device.
    Note that this callback could be received by a client before the return from the function that registers
    the device manager, hence the DM handle is included as a parameter.

    @param[in] device_type String containing the urn of the device
        e.g. "urn:schemas-upnp-org:MediaServer:2".
    @param[in] service_ids Array of strings containing the urns of services contained in the device
        e.g. "urn:upnp-org:service:seviceId:ContentDirectory2".
    @param[in] num_services The number of services in the array @p service_ids.
    @param[in] device Handle to the device.
    @param[in] type Type of the device.
    @param[in] dm_handle Handle of the device manager this callback is intended for.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
typedef SYSTEM_STATUS (*SSM_UPNP_DM_NOTIFY_DEVICE)(const char *device_type,
                                                   const char **service_ids,
                                                   uint32_t num_services,
                                                   SSM_UPNP_DM_DEVICE_HANDLE device,
                                                   SSM_UPNP_DM_TYPE type,
                                                   SSM_UPNP_DM_HANDLE dm_handle);

/** @brief  Callback type definition for SSM to notify a registered device manager client about actions available on a service.

    @param[in] service_id String containing the urn of the service
        e.g. "urn:upnp-org:service:seviceId:ContentDirectory2".
    @param[in] action_names Array of strings containing the names of actions available on the service.
    @param[in] num_actions The number of actions in the array @p action_names.
    @param[in] device Handle to the device.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
typedef SYSTEM_STATUS (*SSM_UPNP_DM_NOTIFY_SERVICE)(const char *service_id,
                                                    const char **action_names,
                                                    uint32_t num_actions,
                                                    SSM_UPNP_DM_DEVICE_HANDLE device);

/** @brief Callback type definition for SSM to notify a registered device manager client the action response
    from a device.

    The device manager client is responsible for freeing the response XML document when it has finished with it.

    @param[in] user_tag Opaque value passed by the client when the action was invoked.
    @param[in] response XML document containing the action response data.
    @param[in] error_string String containing any error code for the action.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
typedef SYSTEM_STATUS (*SSM_UPNP_DM_ACTION_RESPONSE)(SSM_UPNP_DM_USER_TAG user_tag,
                                                     SYSTEMUTIL_XML_Document_t response,
                                                     const char *error_string);

/** @brief Callback type definition for SSM to notify a registered device manager client that a device has been removed.

    @param[in] device Handle of the device that has been removed.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
typedef SYSTEM_STATUS (*SSM_UPNP_DM_REMOVE_DEVICE)(SSM_UPNP_DM_DEVICE_HANDLE device);


/** @brief Callback type definition for SSM to notify a registered device manager client of state variable changes.

    This callback will be invoked for any change to an evented variable within a service.

    @param[in] device Handle of the device whose state variables have changed.
    @param[in] service_id Service Id of the service whose state variables have changed.
    @param[in] variable_name Array of strings containing the names of variables that have changed.
    @param[in] new_value Array of strings containing the new values of the variables.
    @param[in] num_variables The number of variables that have changed.

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
typedef SYSTEM_STATUS (*SSM_UPNP_DM_NOTIFY_STATE_VARIABLE)(SSM_UPNP_DM_DEVICE_HANDLE device,
                                                           const char *service_id,
                                                           const char **variable_name,
                                                           const char **new_value,
                                                           uint32_t num_variables);

/** @brief Callback type definition for SSM to notify a registered device manager client of the state
    of a particular device, indicating whether it is ready for use or not.

    @param[in] device Handle of the device whose status has changed.
    @param[in] is_ready Boolean indicator of whether the device is available for use (true) or not (false).

    @return Return values will be checked with the SYSTEM_STATUS_IS_OK macro.

*/
typedef SYSTEM_STATUS (*SSM_UPNP_DM_DEVICE_READY)(SSM_UPNP_DM_DEVICE_HANDLE device, bool is_ready);

/** @brief Type definition for structure containing pointers to the various callback methods a device manager
    requires to be called. */
typedef struct
{
    SSM_UPNP_DM_NOTIFY_DEVICE notify_device;                /**< Callback for device notifications. */
    SSM_UPNP_DM_NOTIFY_SERVICE notify_service;              /**< Callback for service notifications */
    SSM_UPNP_DM_ACTION_RESPONSE action_response;            /**< Callback for action responses */
    SSM_UPNP_DM_REMOVE_DEVICE remove_device;                /**< Callback for removal of device */
    SSM_UPNP_DM_NOTIFY_STATE_VARIABLE notify_state_var;     /**< Callback for state variable changes */
    SSM_UPNP_DM_DEVICE_READY device_ready;                  /**< Callback for device ready */
} SSM_UPNP_DM_METHODS;

#define SSM_UPNP_DM_TYPE_LOCAL_MEDIA_SERVER     (0x01)  /*!< Media server devices created locally on the system. */
#define SSM_UPNP_DM_TYPE_LOCAL_MEDIA_RENDERER   (0x02)  /*!< Media renderer devices created locally on the system. */
#define SSM_UPNP_DM_TYPE_LOCAL_OTHER            (0x80000000)  /*!< Other devices created locally on the system. */

#define SSM_UPNP_DM_HANDLE_INVALID  (0xFFFFFFFFU) /*!< Invalid device manager handle value */

/** @brief Initialise the API

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_Init(void);

/** @brief Terminate the API

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_Term(void);


/** @brief Register a device manager client with SSM.
    *
    *  This interface is deprecated.
    *  Clients should now use SSM_UPNP_DM_RegisterEx
    *

    Device managers can register either for a single device type or for multiple device types.

    @param[in] methods Pointer to a structure containing function pointers to the callback methods of the
        device manager.
    @param[in] types Device types that the device manager wishes to be notified of.
    @param[in] dm_handle Handle that identifies the device manager.

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_Register(const SSM_UPNP_DM_METHODS *methods, SSM_UPNP_DM_TYPE types, SSM_UPNP_DM_HANDLE *dm_handle);

/** @brief Register a device manager client with SSM.

    Device managers can register either for a device type.

    @param[in] methods Pointer to a structure containing function pointers to the callback methods of the
        device manager.
    @param[in] device_type Device type that the device manager wishes to be notified of. NULL for all device types
    @param[in] dm_handle Handle that identifies the device manager.

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_RegisterEx(const SSM_UPNP_DM_METHODS *methods, const char *device_type, SSM_UPNP_DM_HANDLE *dm_handle);


/** @brief Unregister a device manager client from SSM.

    @param[in] dm_handle Handle indicating the device manager to unregister.

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_Unregister(SSM_UPNP_DM_HANDLE dm_handle);

/** @brief Invoke an action on a local device.

    @param[in] dm_handle Handle indicating the device manager invoking the action.
    @param[in] device Handle to the device on which to invoke the action.
    @param[in] service_id Service on which to invoke the action.
    @param[in] action_name Action to invoke.
    @param[in] request_doc XML action request document. SSM is responsible for freeing this document
        when it is finished with it.
    @param[in] user_tag Opaque value passed by the client and returned in the action response.

    @return SSM_UPNP_STATUS_OK in case of success.
    @return SSM_UPNP_STATUS_ERROR in case of failure.

*/
SYSTEM_STATUS SSM_UPNP_DM_InvokeAction(SSM_UPNP_DM_HANDLE dm_handle,
                                       SSM_UPNP_DM_DEVICE_HANDLE device,
                                       const char *service_id,
                                       const char *action_name,
                                       SYSTEMUTIL_XML_Document_t request_doc,
                                       SSM_UPNP_DM_USER_TAG user_tag);


/** @}
  * End group SSM_UPNP_DM
  */

/** @}
  * End group SSM_API
  */

#ifdef __cplusplus
}
#endif

#endif /* SSM_UPNP_DM_H */




