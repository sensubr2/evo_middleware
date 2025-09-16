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

#ifndef LRT_MSM_SP_H_
#define LRT_MSM_SP_H_

#include "msm_common.h"
#include "mcm_common.h"

/******************************************************************************/

/** @addtogroup LRT_MSM_SP_DATATYPES
  * The following typedefs and definitions belong to group LRT_MSM_SP
  *  @{
  */

/** @brief LRT_MSM_SP_STATUS different values */
enum LRT_MSM_SP_STAT_VAL
{
	LRT_MSM_SP_STAT_VAL_OK = 0, 
	LRT_MSM_SP_STAT_VAL_ERROR,	
	LRT_MSM_SP_STAT_VAL_UNSUPPORTED_SPEED,
	LRT_MSM_SP_STAT_VAL_POSITION_OUT_OF_BOUNDS,
	LRT_MSM_SP_STAT_VAL_NOT_ALLOWED,
	LRT_MSM_SP_STAT_VAL_NOT_IMPLEMENTED 
};

/* ICD RULE - Return status per component interface */

#define LRT_MSM_SP_STATUS_OK	(SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, LRT_MSM_SP_IF_ID, SEVERITY_NONE, \
    LRT_MSM_SP_STAT_VAL_OK)) /*!< @brief Success  */
#define LRT_MSM_SP_STATUS_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, LRT_MSM_SP_IF_ID, SEVERITY_SEVERE, \
    LRT_MSM_SP_STAT_VAL_ERROR)) /*!< @brief General failure  */
#define LRT_MSM_SP_STATUS_UNSUPPORTED_SPEED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, LRT_MSM_SP_IF_ID, SEVERITY_SEVERE, \
    LRT_MSM_SP_STAT_VAL_UNSUPPORTED_SPEED)) /*!< @brief The request speed is not supported */
#define LRT_MSM_SP_STATUS_POSITION_OUT_OF_BOUNDS (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, LRT_MSM_SP_IF_ID, SEVERITY_SEVERE, \
    LRT_MSM_SP_STAT_VAL_POSITION_OUT_OF_BOUNDS)) /*!< @brief The requested position change is out of bounds */
#define LRT_MSM_SP_STATUS_NOT_ALLOWED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, LRT_MSM_SP_IF_ID, SEVERITY_SEVERE, \
    LRT_MSM_SP_STAT_VAL_NOT_ALLOWED)) /*!< @brief Operation is not allowed (busy with previous request, 
				    wrong connection, etc.)  */
#define LRT_MSM_SP_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, LRT_MSM_SP_IF_ID, SEVERITY_SEVERE, \
    LRT_MSM_SP_STAT_VAL_NOT_IMPLEMENTED)) /*!< @brief Functionality not implemented */


/**  @brief The MSM Media Connection return type
**/
typedef uint32_t LRT_MSM_SP_STATUS;

/**
 * @brief Infinite value. Can be used when defining max time for monitors
 */
#define LRT_MSM_SP_INFINITE_TIME 0xFFFFFFFF

/**
 * @brief Types of reasons for a callbacks
 */
typedef enum _LRT_MSM_SP_NFY_REASON
{
    LRT_MSM_SP_NFY_REASON_INVALID = 0,  /*!< @brief invalid value (don't use it) */
    
    LRT_MSM_SP_NFY_REASON_UPDATE,       /*!< @brief Client requested an update (of speed/position)  */
    LRT_MSM_SP_NFY_REASON_QUERY,        /*!< @brief Client requested to query (the current speed/position) */
    
    LRT_MSM_SP_NFY_REASON_LAST          /*!< @brief Last value (don't use it)*/
} LRT_MSM_SP_NFY_REASON;


/**
 * @brief Reference point - used when setting position
 */
typedef enum _LRT_MSM_SP_REF_POINT
{
    LRT_MSM_SP_REF_POINT_INVALID = 0,  /*!< @brief invalid value (don't use it) */

    LRT_MSM_SP_REF_POINT_START,        /*!< @brief Start of V-file */
    LRT_MSM_SP_REF_POINT_END,          /*!< @brief End of V-file */
    LRT_MSM_SP_REF_POINT_CURRENT,  	   /*!< @brief current playback position */

    LRT_MSM_SP_REF_POINT_LAST      	   /*!< @brief Last value (don't use it)*/
} LRT_MSM_SP_REF_POINT;


/** @} 
  * End of group belonging
  */


/******************************************************************************/

/**
 * @defgroup LRT_MSM_SP_ListenerMethods MSM Media Connection Listener Method Prototypes
 * @{
 */

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
 *  the current speed. The callback is called after the client asks to set or 
 *  get the speed by calling either #LRT_MSM_SP_SetSpeed or #LRT_MSM_SP_GetSpeed
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] nfy_reason The reason why the notification was raised
 *  @param[in] status Result of the request
 *  @param[in] is_forward If true then go forward otherwise rewind
 *  @param[in] speed The current speed if the status is OK.
 *
 *  @return void
 *
 *  @sa #LRT_MSM_SP_RegisterSpeedNfy
 *  @sa @LRT_MSM_SP_NFY_REASON
 */
/*===========================================================================*/
typedef void (*LRT_MSM_SP_SPEED_NFY)(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    LRT_MSM_SP_NFY_REASON  nfy_reason,
    LRT_MSM_SP_STATUS      status,
    uint32_t               is_forward,
    uint32_t               speed);

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client about
 *  the current position. The callback is called after the client asks to set
 *  or get the position by calling either #LRT_MSM_SP_SetPosition or 
 *  #LRT_MSM_SP_GetPosition
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] nfy_reason The reason why the notification was raised
 *  @param[in] status Result of the request
 *  @param[in] position_in_milli The current position in milliseconds from 
 *                               the beginning of the V-file, if the status
 *                               is OK.
 *
 *  @return void
 *
 *  @sa #LRT_MSM_SP_RegisterPositionNfy
 *  @sa @LRT_MSM_SP_NFY_REASON
 */
/*===========================================================================*/
typedef void (*LRT_MSM_SP_POSITION_NFY)(
    MCM_MEDIACONN_HANDLE     h_media_connection,
    LRT_MSM_SP_NFY_REASON    nfy_reason,
    LRT_MSM_SP_STATUS        status,
    uint32_t                 position_in_milli);


/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client of 
 *  the result of the last request to advance frame. The callback is therefore
 *  called as a result of a call to #LRT_MSM_SP_AdvaceFrames 
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] status Result of the request
 *
 *  @return void
 *
 *  @sa #LRT_MSM_SP_RegisterFramesAdvancedNfy
 */
/*===========================================================================*/
typedef void (*LRT_MSM_SP_FRAMES_ADVANCED_NFY)(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    LRT_MSM_SP_STATUS          status);

/* @} */


/******************************************************************************/

/**
 * @defgroup LRT_MSM_SP_InterfaceMethods MSM Media Connection Method Prototypes
 * @{
 */


/*===========================================================================*/
/**  @brief Initialises the LRT_MSM_SP Interface. All clients should call
 *          this before any further calls.
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_Init(void);

/*===========================================================================*/
/**  @brief Terminates the LRT_MSM_SP Interface. All clients should call
 *          this after they have finished with the interface.
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_Term(void);

/*===========================================================================*/
/**  @brief Sets the running speed of the specified connection.
 *          Once the new speed starts operating, an LRT_MSM_SP_SPEED_NFY 
 *          notification is sent.
 *          If the connection does not support speed change (like recording
 *          connection) LRT_MSM_SP_STATUS_NOT_ALLOWED is returned
 *          If the connection is already 
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] is_forward If true then go forward otherwise rewind
 *  @param[in] speed The speed to change to.
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     speed change (like recording connection)
 *  @return #LRT_MSM_SP_STATUS_BUSY If there already is a set speed request being
 *                              executed on that connection
 *  @return #LRT_MSM_SP_STATUS_UNSUPPORTED_SPEED If the requested speed is not
 *                                           supported
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is not set speed request already being executed on that
 *        connection. (i.e. LRT_MSM_SP_SetSpeed was called on that connection but
 *        LRT_MSM_SP_SPEED_NFY was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   LRT_MSM_SP_SPEED_NFY
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_SetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection,
    uint32_t      is_forward,
    uint32_t       speed);

/*===========================================================================*/
/**  @brief Queries the current speed of the specified connection.
 *          The speed is returned via the function LRT_MSM_SP_SPEED_NFY
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_NOT_ALLOWED if the connection does not support speed)
 *                                     (like real-time recording connection)
 *  @return #LRT_MSM_SP_STATUS_BUSY If there already is a get speed request being
 *                              executed on that connection
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is not get speed request already being executed on that
 *        connection. (i.e. LRT_MSM_SP_GetSpeed was called on that connection but
 *        LRT_MSM_SP_SPEED_NFY was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   #LRT_MSM_SP_SPEED_NFY
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_GetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Changes the playing position of the specified connection.
 *          Once the position has been set, an LRT_MSM_SP_POSITION_NFY notification 
 *          will be sent.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] reference_point Defines whether the position change is relative
 *                             to the beginning, end or current position in the
 *                             V-file.
 *  @param[in] is_positive If true then offset is positive.
 *  @param[in] offset_in_milli The offset in milliseconds from the reference
 *                             point
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     position change (like recording connection)
 *  @return #LRT_MSM_SP_STATUS_BUSY If there already is a set position request 
 *                              being executed on that connection.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is not set position request already being executed on that
 *        connection. (i.e. LRT_MSM_SP_SetPosition was called on that connection but
 *        LRT_MSM_SP_POSITION_NFY was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   LRT_MSM_SP_POSITION_NFY
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_SetPosition(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    LRT_MSM_SP_REF_POINT   reference_point,
    uint32_t               is_positive,
    uint32_t               offset_in_milli);

/*===========================================================================*/
/**  @brief Queries the current playing position of the specified connection.
 *          Once the position os retrieved, an LRT_MSM_SP_POSITION_NFY notification 
 *          will be raised.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     position change (like recording connection)
 *  @return #LRT_MSM_SP_STATUS_BUSY If there already is a set position request 
 *                              being executed on that connection.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is not get position request already being executed on that
 *        connection. (i.e. LRT_MSM_SP_GetPosition was called on that connection but
 *        LRT_MSM_SP_POSITION_NFY was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   LRT_MSM_SP_POSITION_NFY
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_GetPosition(
    MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**  @brief Advanced a number of frames in a specific direction This function 
 *          may only be called when the current speed is 0 
 *          (i.e. LRT_MSM_SP_SPEED_NFY was raised and the value of speed was 0)
 *          A notification is sent via MSNFY_FramesAdvanced once the frames 
 *          have been advanced.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] num_frames The number of frames to advance. Positive 
 *                        values mean advance forward, negative values
 *                        mean advance in reverse direction.
 *                        Note: Only '1' is currently supported 
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_NOT_ALLOWED if the connection does not support 
 *                                     advancing frames (like recording connection)
 *  @return #LRT_MSM_SP_STATUS_BUSY If there already is an advance frames request 
 *                              being executed on that connection.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is no advance frames request already being executed on that
 *        connection. (i.e. LRT_MSM_SP_AdvaceFrames was called on that connection but
 *        LRT_MSM_SP_FRAMES_ADVANCED_NFY was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *  @sa   LRT_MSM_SP_POSITION_NFY
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_AdvaceFrames(
    MCM_MEDIACONN_HANDLE h_media_connection,
    int32_t              num_frames);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after 
 *          #LRT_MSM_SP_SetSpeed or #LRT_MSM_SP_GetSpeed
 *
 *  @param[in] speed_nfy The speed notification function to be called.
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no speed notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_RegisterSpeedNfy(
    LRT_MSM_SP_SPEED_NFY lrt_speed_nfy);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with @LRT_MSM_SP_RegisterSpeedNfy
 *
 *  @param[in] position_nfy The function to unregsiter
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_UnregisterSpeedNfy(
    LRT_MSM_SP_SPEED_NFY lrt_speed_nfy);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after 
 *          #LRT_MSM_SP_SetPosition or #LRT_MSM_SP_GetPosition
 *
 *  @param[in] position_nfy The position notification function to be called.
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no position notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_RegisterPositionNfy(
    LRT_MSM_SP_POSITION_NFY lrt_position_nfy);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with @LRT_MSM_SP_RegisterPositionNfy
 *
 *  @param[in] position_nfy The function to unregsiter
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_UnregisterPositionNfy(
    LRT_MSM_SP_POSITION_NFY lrt_position_nfy);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after 
 *          #LRT_MSM_SP_AdvaceFrames
 *
 *  @param[in] frames_advanced_nfy The notification function to be called.
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no frames advanced notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_RegisterFramesAdvancedNfy(
    LRT_MSM_SP_FRAMES_ADVANCED_NFY lrt_frames_advanced_nfy);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with @LRT_MSM_SP_RegisterFramesAdvancedNfy
 *
 *  @param[in] frames_advanced_nfy The function to unregsiter
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *  @return #LRT_MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_UnregisterFramesAdvancedNfy(
    LRT_MSM_SP_FRAMES_ADVANCED_NFY lrt_frames_advanced_nfy);

/*===========================================================================*/
/**  @brief Sets a new position.  It will be used later with LRT_MSM_SP_PositionDiffCheck
 *			to compare the position lapse between two points in time.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] offset_in_milli The offset in milliseconds from start of time
 *
 *  @return #LRT_MSM_SP_STATUS_OK upon successful completion.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_PositionDiffSet(
    MCM_MEDIACONN_HANDLE h_media_connection,
    uint32_t             offset_in_milli);

/*===========================================================================*/
/**  @brief Compares new position with one that was saved earlier by call to LRT_MSM_SP_PositionDiffSet
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in] offset_in_milli The offset in milliseconds from start of time
 *  @param[in] expected_difference The time difference in milliseconds expected from first position saved
 *  @param[in] error_allowance The amount of error in milliseconds allowed between expected and real time difference
 *
 *  @return #LRT_MSM_SP_STATUS_OK if withing error margin.
 *  @return #LRT_MSM_SP_STATUS_ERROR if outside error margin.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS LRT_MSM_SP_PositionDiffCheck(
    MCM_MEDIACONN_HANDLE h_media_connection,
    uint32_t             offset_in_milli,
    uint32_t             expected_difference,
	uint32_t			 error_allowance);

/* @} */

#endif  /* LRT_MSM_SP_H_ */



