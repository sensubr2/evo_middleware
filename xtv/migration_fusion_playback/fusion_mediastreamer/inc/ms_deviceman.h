/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/**
 * @brief MediaStreamer's Media Connection Interface. Is called from the
 *        MSM DeviceMan dispatcher
 *
 *
 */

#ifndef MS_DEVICEMAN_H_
#define MS_DEVICEMAN_H_

#include "mcm_mediaconn.h"
#include "msm_common.h"
#include "msm_deviceman.h"
#include "msm_params_bag.h"
#include "systemlocator.h"
#include "systemobject.h"

/******************************************************************************/

/******************************************************************************/

/**
 * @defgroup MSM_MEDIACONN_Types_definition types for the MS API
 * @{
 */

typedef enum _MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE
{
    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE_INVALID = 0,
    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE_POWER_CUT,
    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE_REGULAR_CLOSE,
    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE_LAST
} MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE;

/* @} */

/**
 * @defgroup FEM_MEDIACONN_ListenerMethods FEM Media Connection Listener Method Prototypes
 * @{
 */

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
 *  the succcess or failure of individual activities during the Prepare and
 *  Free sequences. The callback is also used to notify the client about error
 *  conditions that occur while the device manager is running or stopping a
 *  media connection. The callback may be made either due to an error condition
 *  occurring or in direct response to a request from the client to change the
 *  state of the Media Connection. The function is registered with the MS via
 *  the #MS_DEVICEMAN_RegisterActivityResponseListener() method.
 *  The implementation of this callback function must be such that it is legal
 *  for the callback to be made in the same context as the caller's thread.
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media Connection handle which has
 *             undergone a state transition.
 *  @param[in] activity_type The activity type (for example
 *             MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE or
 *             MCM_MEDIACONN_ACTIVITY_TYPE_FREE) that the response status
 *             relates to.
 *  @param[in] activity The activity that the Media Connection has completed,
 *             or in the case of an error, was trying to complete.
 *  @param[in] status  Activity response status, usually MSM_DEVICEMAN_STATUS_OK
 *             indicating that the state change was successful, otherwise an
 *             error.
 *
 *  @return void
 *
 *  @sa #MS_DEVICEMAN_RegisterActivityResponseListener()
 *  @sa MSM_DEVICEMAN_Activity
 *  @sa MCM_MEDIACONN_ACTIVITY_TYPE_BASE
 *  @sa MCM_MEDIACONN_STATUS_BASE
 */
/*===========================================================================*/
typedef void (*MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER)(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
    MSM_DEVICEMAN_Activity activity,
    MSM_DEVICEMAN_STATUS status);

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
 *  changes in the status of an activity on a  Media Connection.
 *  The function is registered with the MS via the
 *  #MS_DEVICEMAN_RegisterListenerMso method.
 *  {ASYNC}
 *
 *  @param[in] h_media_connection - Media Connection handle on which the
 *             activity has undergone a status change.
 *  @param[in] mso_type - the type of media status object.
 *  @param[in] mso_status - State transition status, usually
 *             MCM_MEDIASTATUS_UPDATE_OK indicating that the status has
 *             changed, otherwise an error.
 *  @param[in] mso_handle - the handle to the Media Status Object.
 *
 *  @return void
 *
 *  @sa MS_DEVICEMAN_RegisterListenerMso()
 *  @sa MS_DEVICEMAN_UnRegisterListenerMso()
 */
/*===========================================================================*/
typedef void (*MS_DEVICEMAN_MSO_LISTENER)(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_TYPE mso_type,
    SYSTEM_STATUS mso_status,
    SYSTEMOBJECT_HANDLE mso_handle);



/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
 *  the succcess or failure of Truncate Segmented Download
 *
 *  @param[in] h_media_connection  Media Connection handle which has
 *             undergone a state transition.
 *  @param[in] status  Activity response status, usually MSM_DEVICEMAN_STATUS_OK
 *             indicating that the state change was successful, otherwise an
 *             error.
 *
 *  @return void
 *
 */
/*===========================================================================*/

typedef void (*MS_DEVICEMAN_TRUNCATE_SEGMENTED_DOWNLOAD_LISTENER)(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_STATUS status);

/* @} */


/******************************************************************************/

/**
 * @defgroup MS_DEVICEMAN_InterfaceMethods MS Media Connection Method Prototypes
 * @{
 */


/*===========================================================================*/
/**  @brief Initialises the MS_DEVICEMAN Interface. All clients should call
 *         this before any further calls.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_Init(void);

/*===========================================================================*/
/**  @brief Terminates the MS_DEVICEMAN Interface. All clients should call
 *         this after they have finished with the interface.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_Term(void);

/*===========================================================================*/
/**  @brief Instructs the device manager to initialise any resources needed
 *  for a new media connection.
 *
 *  The device manager will register the Media Connection as valid, allowing
 *  other methods to be called on it.
 *
 *  The device manager will not actually open any devices in this function
 *  call, as this is handled as part of the 'Prepare' method.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] h_replace_mc The Media Connection Handle that is replaced by h_media_connection.
 *  @param[in] mc_type Media Connection type.
 *  @param[in] source_locator The media source information for this media
 *             locator.
 *  @param[in] destination_locator The media source information for this
 *             media locator.
 *  @param[in] p_ms_media_connection_pbag A pointer to parameters bag for this
 *             connection. Ignored if equal to NULL.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @pre  The Media Connection has been created by MCM and MDM has assigned
 *        devices to the same Media Connection.
 *  @post If successful, the MS is now ready to accept methods on the
 *        specified Media Connection. This is a synchronous operation.
 *  @sa   MDM_RESOURCE_AssignDevices
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_Open(
				MCM_MEDIACONN_HANDLE h_media_connection,
				MCM_MEDIACONN_HANDLE h_replace_mc,
 				MCM_MEDIACONN_TYPE mc_type,
				SYSTEMLOCATOR_Handle source_locator,
				SYSTEMLOCATOR_Handle destination_locator/*,
				MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);

/*===========================================================================*/
/**  @brief Instructs the device manager to configure CDI devices.
 *
 *  The device manager may have a number of distinct 'Prepare' activities that
 *  need to be performed in a set sequence for a given Media Connection. For
 *  example opening the required front-end devices for a connection could be
 *  one activity and configuring those devices could be a second activity.
 *  The 'activity' parameter demotes which of these is to be performed at a
 *  given time.
 *
 *  The 'Prepare' method is an asynchronous method. The success or failure of
 *  each activity is communicated to the client through a callback to a
 *  MS_DEVICEMAN_RESPONSE_LISTENER function. It should be noted that a callback
 *  to a MS_DEVICEMAN_RESPONSE_LISTENER function can be made in the context of
 *  the caller, i.e. within the body of the 'Prepare' method itself.
 *
 *  In the case of failure, a value indicating the reason for the failure will
 *  be communicated to the client in the callback to allow the MCM to decide on
 *  the necessary course of action.
 *  For example, in the case that a device is already in use by another Media
 *  Connection the device manager shall send a status code indicating that the
 *  device is in use.
 *
 *  @param[in] h_media_connection  The Media Connection Handle.
 *  @param[in] activity            The current stage of the 'Prepare' sequence
 *                                 that must be performed at this time.
 *  @param[in] p_ms_media_connection_pbag A pointer to parameters bag for this
 *             connection. Ignored if equal to NULL.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @pre  A call to #MS_DEVICEMAN_Open has been successfully completed for
 *        this Media Connection.
 *  @post If successful, the MS is performing all necessary actions for the
 *        requested 'Prepare' activity.
 *
 *  @sa MS_DEVICEMAN_RESPONSE_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_Prepare(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity,
    const char *item_ext_info/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);

SYSTEM_STATUS MS_DEVICEMAN_ItemConfigComponent (
    MCM_MEDIACONN_HANDLE              h_media_connection,
    MS_COMPONENT_CONFIG_OPERATION     operation,
    MS_COMPONENT_TYPE                 component,
    MS_COMPONENT_PARAMS_BAG          *p_component_params_bag);

SYSTEM_STATUS MS_DEVICEMAN_ItemControlComponent (
    MCM_MEDIACONN_HANDLE    h_media_connection,
    XBOOL                   is_enabled,
    MS_COMPONENT_TYPE       component);

/*===========================================================================*/
/**  @brief Instructs the device manager to run a Media Connection.
 *
 *  When asked to 'Run' a device manager will perform the necessary actions in
 *  order that the Media Connection is streaming from source to destination.
 *
 *  This is an asynchronous method. The success or failure of the 'Run' method
 *  will be communicated to the client through a callback to a
 *  MS_DEVICEMAN_RESPONSE_LISTENER function. This callback can be made within
 *  the 'Run' method.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] p_ms_media_connection_pbag A pointer to parameters bag for this
 *             connection. Ignored if equal to NULL.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @pre  The MS has prepared the specified Media Connection.
 *  @post If successful, the MS is preparing to run the connection. This is
 *        an asynchronous operation.
 *  @sa   MS_DEVICEMAN_Prepare
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_Run(
    MCM_MEDIACONN_HANDLE h_media_connection/*,
    MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag*/);

/*===========================================================================*/
/**  @brief Instructs the device manager to stop a Media Connection.
 *
 *  This is an asynchronous method. The success or failure of the 'Stop' method
 *  will be communicated to the client through a callback to a
 *  MS_DEVICEMAN_RESPONSE_LISTENER function. This callback can be made within
 *  the 'Stop' method.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @pre  #MS_DEVICEMAN_Run has been successfully called on the specified
 *        Media Connection.
 *  @post If successful, the MS is stopping the connection. This is
 *        an asynchronous operation.
 *  @sa   MS_DEVICEMAN_Run
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_Stop(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Instructs the device Manager to free a part of the device chain on
 *  the specified Media Connection.
 *
 *  In general, there will be 'Free' activities that correspond to the 'Prepare'
 *  activities of a device manager, although it is not guaranteed that there
 *  will be a one-to-one mapping. For example the 'Free' method called with a
 *  'device open' activity will actually close the device.
 *
 *  The 'Free' method is an asynchronous method. The success or failure of
 *  each activity is communicated to the client through a callback to a
 *  MS_DEVICEMAN_RESPONSE_LISTENER function. This callback can be made in the
 *  context of the caller, i.e. within the body of the 'Free' method itself.
 *
 *  @param[in] h_media_connection Media Connection handle.
 *  @param[in] activity           The current stage of the 'Free' sequence that
 *                                must be performed at this time.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK if request is successful.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @pre   The specified Media Connection is currently in any of the 'Opened',
 *         'Prepared' or 'Stopped' states.
 *  @post  The Device Manager is performing all actions necessary for the 'Free'
 *         activity.
 *
 *  @sa MS_DEVICEMAN_RESPONSE_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_Free(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MSM_DEVICEMAN_Activity activity);

/*===========================================================================*/
/**  @brief Instructs the device manager to close a Media Connection.
 *
 *  The device manager should free any resources specific to the
 *  given Media Connection (free memory allocations, clear lists of listeners,
 *  etc).
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @pre  The specified Media Connection is in the 'Opened' or 'Freed' state.
 *  @post The MS has released all resources for the connection. This is
 *        a synchronous operation.
 *  @sa   MS_DEVICEMAN_Open
 *  @sa   MS_DEVICEMAN_Free
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_Close(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Instructs the device manager to truncate a segmented download file.
 *
 *  The device maneger should truncate the file that holds the content for
 *  this download.
 *
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] truncate_type
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @pre  The specified Media Connection is in the 'Opened' or 'Freed' state.
 *  @post The MS has truncated the download file. This is
 *        a asynchronous operation.
 *  @sa   MS_DEVICEMAN_Open
 *  @sa   MS_DEVICEMAN_Free
 */
/*===========================================================================*/

SYSTEM_STATUS MS_DEVICEMAN_TruncateSegmentedDownload(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MS_SEGMENTED_DOWNLOAD_TRUNCATE_TYPE truncate_type);

/*===========================================================================*/
/**  @brief Allows MS clients to register a listener with MS for status
 *  responses from the individual Prepare and Free activities of the specified
 *  Media Connection.
 *
 *  The MS will notify the listener of the success or failure of a particular
 *  Prepare or Free activity for the specified Media Connection once the
 *  activity has completed.
 *
 *  @param[in] listener The listener to be called.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @post If successful MS has registered the specified listener against the
 *        specified Media Connection.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_RegisterActivityResponseListener(
    MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);

/*===========================================================================*/
/**  @brief Allows MS clients to un-register a listener with MS.
 *
 *  @param[in] listener The listener to remove.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @post If successful MS has un-registered the specified listener.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_UnRegisterActivityResponseListener(
    MS_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);


/*===========================================================================*/
/**  @brief Allows MS clients to register a listener with MS for media status
 *  information on all Media Connection activity.
 *
 *  The MS will notify the listener when the status of a MSO changes .
 *
 *  @param[in] listener The listener to be called.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error
 *
 *  @post If successful MS has registered the specified listener for all
 *        Media Connections.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_RegisterListenerMso(
    MS_DEVICEMAN_MSO_LISTENER listener);

/*===========================================================================*/
/**  @brief Allows MS clients to un-register a listener with MS
 *
 *  @param[in] listener The listener to remove.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error
 *
 *  @post If successful MS has un-registered the specified listener.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_UnRegisterListenerMso(
    MS_DEVICEMAN_MSO_LISTENER listener);

/*===========================================================================*/
/**  @brief Registers a callback for the MS_TrucateSegmentedDownload API
 *
 *
 *  @param[in] listener The listener to be called.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error
 *
 *  @post If successful MS has registered the specified listener for all
 *        Media Connections.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_RegisterListenerSegmentedDownloadTruncate(
    MS_DEVICEMAN_TRUNCATE_SEGMENTED_DOWNLOAD_LISTENER listener);

/*===========================================================================*/
/**  @brief Allows MS clients to un-register a listener with MS
 *
 *  @param[in] listener The listener to remove.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error
 *
 *  @post If successful MS has un-registered the specified listener.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_UnRegisterListenerSegmentedDownloadTruncate(void);

/*===========================================================================*/
/**  @brief Allows MCM to update the Media Selection Object for the specified
 *  Media Connection on MS.
 *
 *  @param[in] h_media_connection The media connection to which this Media
 *             Selection Object relates.
 *  @param[in] mso_handle Handle to the Media Selection Object. The
 *             recipient of this handle needs to decode the object using the
 *             appropriate MSO decoder library.
 *
 *  @return #MSM_DEVICEMAN_STATUS_OK upon successful completion.
 *  @return #MSM_DEVICEMAN_STATUS_ERROR on any error.
 *
 *  @post If successful MS recognises the MSO type.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_DEVICEMAN_UpdateMediaSelectionObject(
    MCM_MEDIACONN_HANDLE h_media_connection,
    SYSTEMOBJECT_HANDLE mso_handle);

/* @} */

#endif  /* MS_DEVICEMAN_H_ */



