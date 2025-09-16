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
 * @brief Media Streaming Management (MSM) - Speed Position Control Interface
 *
 * This Interface allows clients of Media Streaming Management (MSM) to control 
 * the speed and position of the connection and be informed of the current
 * position and progress
 *
 *
 */

#ifndef MS_SP_H_
#define MS_SP_H_

#include "msm_sp.h"
#include "msm_common.h"
#include "nds/xstd.h"

/******************************************************************************/

/** @addtogroup MS_SP_DATATYPES
  * The following typedefs and definitions belong to group MS_SP
  *  @{
  */


/**
 * @brief Reference point - used when setting position
 */
typedef enum _MS_SP_REF_POINT
{
    MS_SP_REF_POINT_INVALID = 0,  /*!< @brief invalid value (don't use it) */

    MS_SP_REF_POINT_ABS_START,        /*!< @brief Absolute time from start */
    MS_SP_REF_POINT_CURRENT,  	      /*!< @brief current playback position */
    MS_SP_REF_POINT_ABS_END,          /*!< @brief Absolute time from end */

    MS_SP_REF_POINT_LAST      	   /*!< @brief Last value (don't use it)*/
} MS_SP_REF_POINT;

/**
 * @brief Types of monitors supported
 */
typedef enum _MS_SP_MONITOR_TYPE
{
    MS_SP_MONITOR_T_INVALID = 0,       /*!< @brief invalid value (don't use it) */
    MS_SP_MONITOR_T_PLAYBACK_POSITION, /*!< @brief Monitor of the current playback position */
    MS_SP_MONITOR_T_SIZE_OF_FILE,      /*!< @brief Monitor the size of the file */
    MS_SP_MONITOR_T_LAST               /*!< @brief Last value (don't use it)*/
} MS_SP_MONITOR_TYPE;

/**
 * @brief Definition of monitor on the current playback position
 */
typedef struct _MS_SP_MONITOR_PLAYBACK_POSITION
{
    uint32_t progress_in_milli; /*!< @brief Raise event if current position has 
				  changed in this number of milli seconds */
    uint32_t min_time_in_milli; /*!< @brief Only raise event after this number of
				  millis have passed since the previous event 
				  Can be set to zero if there is no need to limit 
				  the number of events */
    uint32_t max_time_in_milli; /*!< @brief In any case raise an event if this number 
				  of milli seconds have passed. Set to @MS_SP_INFINITE_TIME 
				  if there is no need to raise an event after some time */
} MS_SP_MONITOR_PLAYBACK_POSITION;

/**
 * @brief Definition of bytes progress monitor
 */
typedef struct _MS_SP_MONITOR_SIZE_OF_FILE
{
    uint32_t increase_in_bytes; /*!< @brief Raise event if size of the file has 
				  increased in this number of bytes */
    uint32_t min_time_in_milli; /*!< @brief Only raise event after this number of
				  millis have passed since the previous event 
				  Can be set to zero if there is no need to limit 
				  the number of events */
    uint32_t max_time_in_milli; /*!< @brief In any case raise an event if this number 
				  of milli seconds have passed. Set to @MS_SP_INFINITE_TIME 
				  if there is no need to raise an event after some time */
} MS_SP_MONITOR_SIZE_OF_FILE;

/**
 * @brief Monitor definition
 */
typedef struct _MS_SP_MONITOR
{
    MS_SP_MONITOR_TYPE type;	/*!< @brief Type of monitor to request */
    union 
    {
	MS_SP_MONITOR_PLAYBACK_POSITION monitor_playback_position; /*!< @brief data of the 
								      playback position monitor
								      valid only if type is 
								      MS_SP_MONITOR_T_PLAYBACK_POSITION */
	MS_SP_MONITOR_SIZE_OF_FILE      monitor_size_of_file;      /*!< @brief data of the 
								      size of file monitor
								      valid only if type is 
								      MS_SP_MONITOR_T_SIZE_OF_FILE */
    } data;
} MS_SP_MONITOR;

/**
 * @brief Type of event raised by MSM
 */
typedef enum _MS_SP_MONITOR_EVENT_TYPE
{
    MS_SP_MONITOR_EVENT_T_INVALID = 0,        /*!< @brief invalid value (don't use it) */

    MS_SP_MONITOR_EVENT_T_PLAYBACK_POSITION,  /*!< @brief Current playback position */
    MS_SP_MONITOR_EVENT_T_SIZE_OF_FILE,       /*!< @brief Size of the file */
    MS_SP_MONITOR_EVENT_T_MONITOR_STOPPED,    /*!< @brief The monitor is stopped */
    
    MS_SP_MONITOR_EVENT_T_LAST                /*!< @brief Last value (don't use it)*/
} MS_SP_MONITOR_EVENT_TYPE;

/**
 * @brief The data of the playback position event
 */
typedef struct _MS_SP_MONITOR_EVENT_PLAYBACK_POSITION
{
    xint64_t  milli_from_abs_start; /*!< @brief position offset in milli
				                seconds from the absolute beginning */
    xint64_t  bytes_from_abs_start; /*!< @brief position offset in bytes from 
                           			the absolute beginning */
} MS_SP_MONITOR_EVENT_PLAYBACK_POSITION;

/**
 * @brief The bytes progressed event
 */
typedef struct _MS_SP_MONITOR_EVENT_SIZE_OF_FILE
{
    xint64_t size_of_file_in_bytes; /*!< @brief size of file in bytes */
} MS_SP_MONITOR_EVENT_SIZE_OF_FILE;

/**
 * @brief A general event from a monitor
 */
typedef struct _MS_SP_MONITOR_EVENT
{
    MS_SP_MONITOR_EVENT_TYPE type; /*!< @brief Type of the event from the monitor */
    union
    {
	MS_SP_MONITOR_EVENT_PLAYBACK_POSITION  playback_position_event; /*!< @brief The playback position 
									  Valid only if type is 
									  MS_SP_MONITOR_EVENT_T_PLAYBACK_POSITION */
	MS_SP_MONITOR_EVENT_SIZE_OF_FILE       size_of_file_event;      /*!< @brief The size of the file
									  Valid only if type is 
									  MS_SP_MONITOR_EVENT_T_SIZE_OF_FILE */
    } data;
} MS_SP_MONITOR_EVENT;

/** @} 
  * End of group belonging
  */


/******************************************************************************/

/**
 * @defgroup MS_SP_ListenerMethods MSM Media Connection Listener Method Prototypes
 * @{
 */

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
 *  the current speed. The callback is called after the client asks to set or 
 *  get the speed by calling either #MS_SP_SetSpeed or #MS_SP_GetSpeed
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] nfy_reason The reason why the notification was raised
 *  @param[in] status Result of the request
 *  @param[in] speed The current speed if the status is OK.
 *
 *  @return void
 *
 *  @sa #MS_SP_RegisterSpeedListener
 *  @sa @MS_SP_NFY_REASON
 */
/*===========================================================================*/
typedef void (*MS_SP_SPEED_LISTENER)(
    MCM_MEDIACONN_HANDLE  h_media_connection,
    MSM_SP_NFY_REASON      nfy_reason,
    MSM_SP_STATUS          status,
    int32_t               speed);

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
 *  the current position. The callback is called after the client asks to set
 *  or get the position by calling either #MS_SP_SetPosition or 
 *  #MS_SP_GetPosition
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] nfy_reason The reason why the notification was raised
 *  @param[in] status Result of the request
 *  @param[in] position_in_milli The current position in milliseconds from 
 *                               the beginning of the file, if the status
 *                               is OK.
 *
 *  @return void
 *
 *  @sa #MS_SP_RegisterPositionListener
 *  @sa @MSM_SP_NFY_REASON
 */
/*===========================================================================*/
typedef void (*MS_SP_POSITION_LISTENER)(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_NFY_REASON       nfy_reason,
    MSM_SP_STATUS           status,
    xint64_t               position_in_milli);

typedef void (*MS_SP_DURATION_LISTENER)(
    MCM_MEDIACONN_HANDLE    h_media_connection,
    MSM_SP_NFY_REASON       nfy_reason,
    MSM_SP_STATUS           status,
    uint32_t                duration);

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client of 
 *  the result of the last request to advance frame. The callback is therefore
 *  called as a result of a call to #MS_SP_AdvaceFrames 
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] status Result of the request
 *
 *  @return void
 *
 *  @sa #MS_SP_RegisterFramesAdvancedListener
 */
/*===========================================================================*/
typedef void (*MS_SP_FRAMES_ADVANCED_LISTENER)(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_STATUS          status);


/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client of 
 *  event raised by a running monitor. 
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] monitor_id ID of the monitor that raised the event.
 *  @param[in] user_data which was supplied when the monitor was created
 *  @param[in] status status of the monitor
 *  @param[in] p_monitor_event Pointer to the event that was raised
 *
 *  @return void
 *
 *  @sa #MS_SP_CreateMonitor
 *  @sa #MS_SP_StartMonitor
 *  @sa #MS_SP_StopMonitor
 *  @sa #MS_SP_DestroyMonitor
 *  @sa @MS_SP_MONITOR_EVENT
 */
/*===========================================================================*/
typedef void (*MS_SP_MONITOR_EVENT_LISTENER)(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    uint32_t               monitor_id,
    uint32_t               user_data,
    MSM_SP_STATUS          status,
    MS_SP_MONITOR_EVENT   *p_monitor_event);

/* @} */


/******************************************************************************/

/**
 * @defgroup MS_SP_InterfaceMethods MSM Media Connection Method Prototypes
 * @{
 */


/*===========================================================================*/
/**  @brief Initialises the MS_SP Interface. All clients should call
 *          this before any further calls.
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_Init(void);

/*===========================================================================*/
/**  @brief Terminates the MS_SP Interface. All clients should call
 *          this after they have finished with the interface.
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_Term(void);

/*===========================================================================*/
/**  @brief Sets the running speed of the specified connection.
 *          Once the new speed starts operating, an MS_SP_SPEED_LISTENER 
 *          notification is sent.
 *          If the connection does not support speed change (like recording
 *          connection) MSM_SP_STATUS_NOT_ALLOWED is returned
 *          If the connection is already 
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] speed The speed to change to. 
 *                   - 1000 means normal speed.
 *                   - 0 means pause.
 *                   - Above 1000 means fast forward. (smooth or I-frames 
 *                     depending on how high is the value).
 *                   - Above 0 and below 1000 means slow forward
 *                   - Below -1000 means fast rewind (smooth or I-frames 
 *                     depending on how low is the value). 
 *                     (Smooth rewind is not supported yet)
 *                   - Betweem -1000 and 0 means slow motion rewind 
 *                     (not supported yet)
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     speed change (like recording connection)
 *  @return #MSM_SP_STATUS_BUSY If there already is a set speed request being
 *                              executed on that connection
 *  @return #MSM_SP_STATUS_UNSUPPORTED_SPEED If the requested speed is not
 *                                           supported
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is not set speed request already being executed on that
 *        connection. (i.e. MS_SP_SetSpeed was called on that connection but
 *        MS_SP_SPEED_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   MS_SP_SPEED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_SetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t       speed);

/*===========================================================================*/
/**  @brief Queries the current speed of the specified connection.
 *          The speed is returned via the function MS_SP_SPEED_LISTENER
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_NOT_ALLOWED if the connection does not support speed)
 *                                     (like real-time recording connection)
 *  @return #MSM_SP_STATUS_BUSY If there already is a get speed request being
 *                              executed on that connection
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is not get speed request already being executed on that
 *        connection. (i.e. MS_SP_GetSpeed was called on that connection but
 *        MS_SP_SPEED_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   #MS_SP_SPEED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_GetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Changes the playing position of the specified connection.
 *          Once the position has been set, an MS_SP_POSITION_LISTENER notification 
 *          will be sent.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] reference_point Defines whether the position change is relative
 *                             to the beginning, end or current position in the
 *                             file.
 *  @param[in] offset_in_milli The offset in milliseconds from the reference
 *                             point
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     position change (like recording connection)
 *  @return #MSM_SP_STATUS_BUSY If there already is a set position request 
 *                              being executed on that connection.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is not set position request already being executed on that
 *        connection. (i.e. MS_SP_SetPosition was called on that connection but
 *        MS_SP_POSITION_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   MS_SP_POSITION_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_SetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection,
    MS_SP_REF_POINT      reference_point,
    xint64_t             offset_in_milli);

/*===========================================================================*/
/**  @brief Queries the current playing position of the specified connection.
 *          Once the position os retrieved, an MS_SP_POSITION_LISTENER notification 
 *          will be raised.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     position change (like recording connection)
 *  @return #MSM_SP_STATUS_BUSY If there already is a set position request 
 *                              being executed on that connection.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is not get position request already being executed on that
 *        connection. (i.e. MS_SP_GetPosition was called on that connection but
 *        MS_SP_POSITION_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   MS_SP_POSITION_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_GetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Advanced a number of frames in a specific direction This function 
 *          may only be called when the current speed is 0 
 *          (i.e. MS_SP_SPEED_LISTENER was raised and the value of speed was 0)
 *          A notification is sent via MSLISTENER_FramesAdvanced once the frames 
 *          have been advanced.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] num_frames The number of frames to advance. Positive 
 *                        values mean advance forward, negative values
 *                        mean advance in reverse direction.
 *                        Note: Only '1' is currently supported 
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     advancing frames (like recording connection)
 *  @return #MSM_SP_STATUS_BUSY If there already is an advance frames request 
 *                              being executed on that connection.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is no advance frames request already being executed on that
 *        connection. (i.e. MS_SP_AdvaceFrames was called on that connection but
 *        MS_SP_FRAMES_ADVANCED_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *  @sa   MS_SP_POSITION_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_AdvaceFrames(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t              num_frames);

/*===========================================================================*/
/**  @brief Creates a monitor for the specified connection 
 *          See #MS_SP_MONITOR type definition to see the supported monitors
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] callback Callback to call when there are monitor raises events
 *  @param[in] p_monitor Pointer to the monitor 
 *  @param[in] user_data User data which will be returned with the callback
 *  @param[out] p_monitor_id Will return an identifier for the monitor. This
 *                           ID is guaranteed to be ever increasing
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     this monitor
 *  @return #MSM_SP_STATUS_ERROR on any error.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_CreateMonitor(
    MCM_MEDIACONN_HANDLE      h_media_connection,
    MS_SP_MONITOR_EVENT_LISTENER   callback,
    MS_SP_MONITOR            *p_monitor,
    uint32_t                  user_data,
    uint32_t                  *p_monitor_id);

/*===========================================================================*/
/**  @brief Starts the monitor. Once this function is called, the client 
 *          may receive event through the callback that was registered when
 *          the monitor was created.
 *          Note: The client may recieve an event even before this function
 *          returns.
 *          Note: The client will only receive events after the media 
 *          connection has reached the running state. Also if there is a max
 *          timer it will only be set when the connection is running.
 *
 *  @param[in] monitor_id Identifier of the monitor. 
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  The monitor must be created
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_StartMonitor(
    uint32_t             monitor_id);

/*===========================================================================*/
/**  @brief Stops the monitor. The client may still receive events after 
 *          calling the function. Eventaully, the MS_SP_MONITOR_T_STOPPED
 *          event will be raised. After this event is raised it is guaranteed
 *          that no more events will be raised.
 *          Note: The MS_SP_MONITOR_T_STOPPED event may be raised even
 *          before this function returns.
 *
 *  @param[in] monitor_id Identifier of the monitor. 
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  The monitor must be running
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_StopMonitor(
    uint32_t             monitor_id);

/*===========================================================================*/
/**  @brief Destroy the monitor, freeing its handle
 *
 *  @param[in] monitor_id Identifier of the monitor. 
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  The monitor must be stopped.
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_DestroyMonitor(
    uint32_t             monitor_id);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after 
 *          #MS_SP_SetSpeed or #MS_SP_GetSpeed
 *
 *  @param[in] speed_listener The speed notification function to be called.
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no speed notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_RegisterSpeedListener(
    MS_SP_SPEED_LISTENER speed_listener);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with @MS_SP_RegisterSpeedListener
 *
 *  @param[in] position_listener The function to unregsiter
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_UnregisterSpeedListener(
    MS_SP_SPEED_LISTENER speed_listener);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after 
 *          #MS_SP_SetPosition or #MS_SP_GetPosition
 *
 *  @param[in] position_listener The position notification function to be called.
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no position notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_RegisterPositionListener(
    MS_SP_POSITION_LISTENER position_listener);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with @MS_SP_RegisterPositionListener
 *
 *  @param[in] position_listener The function to unregsiter
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_UnregisterPositionListener(
    MS_SP_POSITION_LISTENER position_listener);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after 
 *          #MS_SP_GetDuration 
 *
 *  @param[in] duration_listener The duration notification function to be called.
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no duration notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_RegisterDurationListener(
    MS_SP_DURATION_LISTENER duration_listener);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with @MS_SP_RegisterDurationListener
 *
 *  @param[in] duration_listener The function to unregsiter
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There given function is currently registered
 */
/*===========================================================================*/

SYSTEM_STATUS MS_SP_UnregisterDurationListener(
    MS_SP_DURATION_LISTENER duration_listener);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after 
 *          #MS_SP_AdvaceFrames
 *
 *  @param[in] frames_advanced_listener The notification function to be called.
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no frames advanced notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_RegisterFramesAdvancedListener(
    MS_SP_FRAMES_ADVANCED_LISTENER frames_advanced_listener);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with @MS_SP_RegisterFramesAdvancedListener
 *
 *  @param[in] frames_advanced_listener The function to unregsiter
 *
 *  @return #MSM_SP_STATUS_OK upon successful completion.
 *  @return #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS MS_SP_UnregisterFramesAdvancedListener(
    MS_SP_FRAMES_ADVANCED_LISTENER  frames_advanced_listener);

/* @} */

SYSTEM_STATUS MS_SP_GetDuration(MCM_MEDIACONN_HANDLE h_media_connection);


/*===========================================================================*/
/**  @brief This API is relevant for Shared-Planner client. It informs MS on 
 *          the offset of the streamed-data inside the NFF file, and the name 
 *          of the vfile.
 *
 *  @param[in] h_media_connection  Media connection handle.
 *  @param[in] stream_offset The offset of the AV-streamed-data in the NFF file 
 *                           [= (-vfile_offset+TOC_size)]. 
 *  @param[in] vfile_locator includes the name of the vfile.
 *
 *  @return void
 *
 */
/*===========================================================================*/

void MS_SP_SetStreamPlayInfo(
    MCM_MEDIACONN_HANDLE    h_media_connection,
    XI64                    stream_offset,
    SYSTEMLOCATOR_Handle    vfile_locator);

#endif  /* MS_SP_H_ */



