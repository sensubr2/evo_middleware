/*
    Copyright (c) NDS Limited 2005-2008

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
 * @brief ASM - Device Manager Interface.
 *
 * This Interface allows ASM to perfrom several activities according to changes in Media Connection state 
 * in conjuction with all other device managers.
 */

#ifndef ASM_MC_H_
#define ASM_MC_H_

#include "system_common.h"
/* included the define to resolve unknown type name 'MCM_MEDIACONN_HANDLE  */
#define DISABLE_SYSINIT_DEPENDENCIES
#ifndef DISABLE_SYSINIT_DEPENDENCIES
#include "mcm_mediaconn.h"
#else
#include "asm_common.h"
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */
#include "systemobject.h"
#include "systemlocator.h"

/**
 * @defgroup ASM_API_DEVICEMAN ASM Deviceman API Interface
 * @addtogroup ASM_API_DEVICEMAN
 *		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
 * @{
 */

/**
 * @brief Initialises the ASM_DEVICEMAN Interface. All clients should call
 *        this before any further calls.
 *
 * @retval #ASM_COMMON_STATUS_OK upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE on any error.
 */
SYSTEM_STATUS ASM_DEVICEMAN_Init(void);

/**
 * @brief Terminates the ASM_DEVICEMAN Interface. All clients should call
 *        this after they have finished with the interface.
 *
 * @retval #ASM_COMMON_STATUS_OK upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE on any error.
 */
SYSTEM_STATUS ASM_DEVICEMAN_Term(void);

/**
 * @brief The activities to perform when going to Prepared/Free state.
 *
 */
typedef enum ASM_DEVICEMAN_ActivityTag
{
  ASM_DEVICEMAN_UNDEF=0,                  /*!< @brief Undefined. */
  ASM_DEVICEMAN_ActivityPrepareASM,       /*!< @brief Prepare ASM to process signaling   */
  ASM_DEVICEMAN_LastValue                 /*!< @brief Last Value. */
} ASM_DEVICEMAN_Activity;

/** 
 * @brief Instructs the device manager to initialise any resources needed for a
 * new media connection.
 *
 * The device manager will register the Media Connection as valid, allowing
 * other methods to be called on it.
 *
 * The device manager will not actually open any devices in this function call,
 * as this is handled as part of the 'Prepare' method.
 *
 * If the parameter "h_replace_mc" is not MCM_MEDIACONN_HANDLE_INVALID, then this 
 * parameter will indicate a Media Connection whose devices may be reused by the device 
 * manager for the Media Connection currently being opened. 
 * The Media Connection being replaced will always be freed before the current Media Connection
 * is required to open devices. This means that the device manager should not close the devices 
 * associated with "h_replace_mc" when that connection is freed since they will be reused
 * on the current media connection.
 *
 * @param[in] h_media_connection   The Media Connection Handle.
 * @param[in] h_replace_mc         Optional Media Connection Handle indicating a Media Connection to replace.
 * @param[in] mc_type              The Media Connection type.
 * @param[in] source_locator       The Media source information for this media locator.
 * @param[in] destination_locator  The media source information for this media locator.
 *
 * @retval #ASM_COMMON_STATUS_OK      Upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE On any error.
 *
 * @pre  The Media Connection has been created by MCM and MDM has assigned
 *       devices to the same Media Connection.
 *
 * @post If successful, the ASM is now ready to accept methods on the specified
 *       Media Connection. 
 *       This is a synchronous operation.
 *
 * @sa   MDM_RESOURCE_AssignDevices
 */
SYSTEM_STATUS ASM_DEVICEMAN_Open(MCM_MEDIACONN_HANDLE h_media_connection,
				  MCM_MEDIACONN_HANDLE h_replace_mc,
				  MCM_MEDIACONN_TYPE mc_type,
				  SYSTEMLOCATOR_Handle source_locator,
				  SYSTEMLOCATOR_Handle destination_locator);

/** 
 * @brief Instructs the device manager to configure CDI devices.
 *
 * The device manager may have a number of distinct 'Prepare' activities that
 * need to be performed in a set sequence for a given Media Connection. 
 * The 'activity'parameter demotes which of these is to be performed at a 
 * given time.
 *
 * The 'Prepare' method is an asynchronous method. The success or failure of
 * each activity is communicated to the client through a callback to a
 * ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER function. It should be noted that a callback
 * to a ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER function can be made in the context of the
 * caller, i.e. within the body of the 'Prepare' method itself.
 *
 * In the case of failure, a value indicating the reason for the failure will
 * be communicated to the client in the callback to allow the MCM to decide on
 * the necessary course of action.
 * For example, in the case that a device is already in use by another Media
 * Connection the device manager shall send a status code indicating that the
 * device is in use.
 *
 * @param[in] h_media_connection  The Media Connection Handle.
 * @param[in] activity            The current stage of the 'Prepare' sequence that
 *                                must be performed at this time.
 *
 * @retval #ASM_COMMON_STATUS_OK upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE on any other error.
 *
 * @pre  A call to ASM_DEVICEMAN_Open() has been successfully completed for
 *       this Media Connection.
 * @post If successful, the ASM is performing all necessary actions for the
 *       requested 'Prepare' activity.
 *
 * @sa ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER
 */
SYSTEM_STATUS ASM_DEVICEMAN_Prepare(MCM_MEDIACONN_HANDLE h_media_connection,
				     ASM_DEVICEMAN_Activity activity);

/**
 * @brief Instructs the device manager to run a Media Connection.
 *
 * When asked to 'Run' a device manager will perform the necessary actions in
 * order that the Media Connection is streaming from source to destination.
 *
 * This is an asynchronous method. The success or failure of the 'Run' method
 * will be communicated to the client through a callback to a ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER
 * function. This callback can be made within the 'Run' method.
 *
 * @param[in] h_media_connection The Media Connection Handle.
 *
 * @retval #ASM_COMMON_STATUS_OK upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE on any error.
 *
 * @pre  The ASM has prepared the specified Media Connection.
 * @post If successful, the ASM is preparing to run the connection. This is
 *       an asynchronous operation.
 * @sa   ASM_DEVICEMAN_Prepare
 */
SYSTEM_STATUS ASM_DEVICEMAN_Run(MCM_MEDIACONN_HANDLE h_media_connection);

/**
 *@brief Instructs the device manager to stop a Media Connection.
 *
 * This is an asynchronous method. The success or failure of the 'Stop' method
 * will be communicated to the client through a callback to a ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER
 * function. This callback can be made within the 'Stop' method.
 *
 * @param[in] h_media_connection The Media Connection Handle.
 *
 * @retval #ASM_COMMON_STATUS_OK upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE on any error.
 *
 * @pre  #ASM_DEVICEMAN_Run has been successfully called on the specified
 *       Media Connection.
 * @post If successful, the ASM is stopping the connection. This is
 *       an asynchronous operation.
 * @sa   ASM_DEVICEMAN_Run
 */
SYSTEM_STATUS ASM_DEVICEMAN_Stop(MCM_MEDIACONN_HANDLE h_media_connection);

/**
 * @brief Instructs the device Manager to free a part of the device chain on the
 * specified Media Connection.
 *
 * In general, there will be 'Free' activities that correspond to the 'Prepare'
 * activities of a device manager, although it is not guaranteed that there will
 * be a one-to-one mapping. For example the 'Free' method called with a 'device open'
 * activity will actually close the device.
 *
 * The 'Free' method is an asynchronous method. The success or failure of
 * each activity is communicated to the client through a callback to a
 * ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER function. This callback can be made in the
 * context of the caller, i.e. within the body of the 'Free' method itself.
 *
 * @param[in] h_media_connection Media Connection handle.
 * @param[in] activity           The current stage of the 'Free' sequence that
 *                                must be performed at this time.
 *
 * @retval #ASM_COMMON_STATUS_OK if request is successful.
 * @retval #ASM_COMMON_STATUS_FAILURE on any error.
 *
 * @pre   The specified Media Connection is currently in any of the 'Opened',
 *        'Prepared' or 'Stopped' states.
 * @post  The Device Manager is performing all actions necessary for the 'Free'
 *        activity.
 *
 * @sa ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER
 */
SYSTEM_STATUS ASM_DEVICEMAN_Free(MCM_MEDIACONN_HANDLE h_media_connection,
				  ASM_DEVICEMAN_Activity activity);

/**
 * @brief Instructs the device manager to close a Media Connection.
 *
 * The device manager should free any resources specific to the
 * given Media Connection (free memory allocations, clear lists of listeners,
 * etc).
 *
 * @param[in] h_media_connection The Media Connection Handle.
 *
 * @retval #ASM_COMMON_STATUS_OK upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE on any error.
 *
 * @pre  The specified Media Connection is in the 'Opened' or 'Freed' state.
 * @post The ASM has released all resources for the connection. This is
 *       a synchronous operation.
 * @sa   ASM_DEVICEMAN_Open
 * @sa   ASM_DEVICEMAN_Free
 */
SYSTEM_STATUS ASM_DEVICEMAN_Close(MCM_MEDIACONN_HANDLE h_media_connection);

/** @brief Allows MCM to update the Media Selection Object for the specified Media Connection on ASM.
 *
 *  @param[in] h_media_connection  The media connection to which this Media Selection object relates.
 *  @param[in] mso_handle          Handle to the media selection object. The recipient of this handle 
 *                                 needs to decode the object using the appropriate MSO decoder library.
 *
 *  @retval #ASM_COMMON_STATUS_OK      Upon successful completion.
 *  @retval #ASM_COMMON_STATUS_FAILURE  On any error.
 *
 *  @post If successful ASM recognises the MSO type.
 */
SYSTEM_STATUS ASM_DEVICEMAN_UpdateMediaSelectionObject(MCM_MEDIACONN_HANDLE h_media_connection,
							SYSTEMOBJECT_HANDLE mso_handle);

/** 
 * @brief A client supplied callback function that notifies the client about
 * the succcess or failure of individual activities during the Prepare and Free
 * sequences. The callback is also used to notify the client about error conditions
 * that occur while the device manager is running or stopping a media connection.
 * The callback may be made either due to an error condition occurring or in direct
 * response to a request from the client to change the state of the Media Connection.
 * The function is registered with the ASM via the 
 * ASM_DEVICEMAN_RegisterActivityResponseListener() method.
 *
 * The implementation of this callback function must be such that it is legal for
 * the callback to be made in the same context as the caller's thread.
 *
 * @param[in] h_media_connection  Media Connection handle which has
 *                                undergone a state transition.
 * @param[in] activity_type       The activity type (for example MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE
 *                                or MCM_MEDIACONN_ACTIVITY_TYPE_FREE) that the response status relates to.
 * @param[in] activity            The activity that the Media Connection has completed,
 *                                or in the case of an error, was trying to complete.
 * @param[in] status              Activity response status, usually ASM_COMMON_STATUS_OK
 *                                indicating that the state change was successful, otherwise an error.
 *
 * @retval void
 *
 * @sa ASM_DEVICEMAN_RegisterActivityResponseListener()
 * @sa ASM_DEVICEMAN_Activity
 * @sa MCM_MEDIACONN_ACTIVITY_TYPE_BASE
 * @sa MCM_MEDIACONN_STATUS_BASE
 */
typedef void (*ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER) (MCM_MEDIACONN_HANDLE h_media_connection,
							   MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
							   ASM_DEVICEMAN_Activity activity,
							   SYSTEM_STATUS status);

/**
 * @brief Allows ASM clients to register a listener with ASM for status
 * responses from the individual Prepare and Free activities of the specified
 * Media Connection.
 *
 * The ASM will notify the listener of the success or failure of a particular
 * Prepare or Free activity for the specified Media Connection once the activity
 * has completed.
 *
 * @param[in] listener The listener to be called.
 *
 * @retval #ASM_COMMON_STATUS_OK upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE on any error.
 *
 * @post If successful ASM has registered the specified listener against the
 *       specified Media Connection.
 */
SYSTEM_STATUS ASM_DEVICEMAN_RegisterActivityResponseListener(ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);

/**
 * @brief Allows ASM clients to un-register a listener with ASM.
 *
 * @param[in] listener The listener to remove.
 *
 * @retval #ASM_COMMON_STATUS_OK upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE on any error.
 *
 * @post If successful ASM has un-registered the specified listener.
 */
SYSTEM_STATUS ASM_DEVICEMAN_UnRegisterActivityResponseListener(ASM_DEVICEMAN_ACTIVITY_RESPONSE_LISTENER listener);

/**
 * @brief A client supplied callback function that notifies the client about
 * changes in the status of an activity on a  Media Connection.
 *
 * The function is registered with the ASM via the ASM_DEVICEMAN_RegisterListenerMso() method.
 *
 * @param[in] h_media_connection  Media Connection handle on which the activity has
 *                                undergone a status change.
 * @param[in] mso_type            The type of media status object.
 * @param[in] mso_status          State transition status, usually ASM_COMMON_STATUS_OK indicating that 
 *                                the status has changed, otherwise an error.
 * @param[in] mso_handle          The handle to the Media Status Object.
 *
 * @retval void
 *
 * @sa ASM_DEVICEMAN_RegisterListenerMso()
 * @sa ASM_DEVICEMAN_UnRegisterListenerMso()
 */
typedef void (*ASM_MSO_LISTENER) (MCM_MEDIACONN_HANDLE h_media_connection,
				   SYSTEMOBJECT_TYPE mso_type,
				   SYSTEM_STATUS mso_status,
				   SYSTEMOBJECT_HANDLE mso_handle);

/** 
 * @brief Allows ASM clients to register a listener with ASM for media status information on all Media Connection activity.
 *
 * The ASM will notify the listener when the status of a MSO changes .
 *
 * @param[in] listener            The listener to be called.
 *
 * @retval #ASM_COMMON_STATUS_OK      Upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE  On any error.
 *
 * @post If successful ASM has registered the specified listener for all media connections.
 */
SYSTEM_STATUS ASM_DEVICEMAN_RegisterListenerMso(ASM_MSO_LISTENER listener);

/**
 * @brief Allows ASM clients to unregister a listener with ASM.
 *
 * @param[in] listener            The listener to remove.
 *
 * @retval #ASM_COMMON_STATUS_OK      Upon successful completion.
 * @retval #ASM_COMMON_STATUS_FAILURE  On any error.
 *
 * @post If successful ASM has unregistered the specified listener.
 */
SYSTEM_STATUS ASM_DEVICEMAN_UnRegisterListenerMso(ASM_MSO_LISTENER listener);

/* @} */

#endif  /* ASM_MC_H_ */

