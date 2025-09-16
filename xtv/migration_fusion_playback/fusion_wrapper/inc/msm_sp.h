/*
  Copyright (c) NDS Limited 2009

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/


#ifndef MSM_SP_H_
#define MSM_SP_H_

#include "systemtime.h"
#include "msm.h"
#include "msm_common.h"
#include "msm_types.h"
#include "nds/xstd.h"
#include "systemlocator.h"
/** @cond PUBLIC_API */

/******************************************************************************/
/**
 *   @addtogroup MSM_SP - Speed Position Control Interface
 *   @{
 * This Interface allows clients of Media Streaming Management (MSM) to control
 * the speed and position of the connection and be informed of the current
 * position and progress
******************************************************************************/

/******************************************************************************/

/** @brief MSM_SP_STATUS different values */
enum MSM_SP_STAT_VAL
{
	MSM_SP_STAT_VAL_OK = 0,
	MSM_SP_STAT_VAL_ERROR,
	MSM_SP_STAT_VAL_UNSUPPORTED_SPEED,
	MSM_SP_STAT_VAL_POSITION_OUT_OF_BOUNDS,
	MSM_SP_STAT_VAL_BUSY,
	MSM_SP_STAT_VAL_NOT_ALLOWED,
	MSM_SP_STAT_VAL_NOT_SUPPORTED,
	MSM_SP_STAT_VAL_NOT_IMPLEMENTED,
	MSM_SP_STAT_VAL_ALREADY_REGISTERED,
	MSM_SP_STAT_VAL_NOT_REGISTERED,
	MSM_SP_STAT_VAL_TOO_MANY_UNITS,
	MSM_SP_STAT_VAL_NOT_READY,
	MSM_SP_STAT_VAL_DATA_NOT_READY
};

/* ICD RULE - Return status per component interface */

#define MSM_SP_STATUS_OK	(SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_NONE, \
    MSM_SP_STAT_VAL_OK)) /*!< @brief Success  */
#define MSM_SP_STATUS_ERROR (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_ERROR)) /*!< @brief General failure  */
#define MSM_SP_STATUS_UNSUPPORTED_SPEED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_UNSUPPORTED_SPEED)) /*!< @brief The request speed is not supported */
#define MSM_SP_STATUS_POSITION_OUT_OF_BOUNDS (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_POSITION_OUT_OF_BOUNDS)) /*!< @brief The requested position change is out of bounds */
#define MSM_SP_STATUS_BUSY (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_BUSY)) /*!< @brief There already is a pending request and another request is not allowed */
#define MSM_SP_STATUS_NOT_ALLOWED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_NOT_ALLOWED)) /*!< @brief Operation is not allowed on that connection  */
#define MSM_SP_STATUS_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_NOT_SUPPORTED)) /*!< @brief Functionality not supported */
#define MSM_SP_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_NOT_IMPLEMENTED)) /*!< @brief Functionality not implemented */
#define MSM_SP_STATUS_ALREADY_REGISTERED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_ALREADY_REGISTERED)) /*!< @brief A notification function is already registered */
#define MSM_SP_STATUS_NOT_REGISTERED (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_NOT_REGISTERED)) /*!< @brief No notification function is registered */
#define MSM_SP_STATUS_TOO_MANY_UNITS (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_TOO_MANY_UNITS)) /*!< @brief Too many units are specified */
#define MSM_SP_STATUS_NOT_READY (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_NOT_READY)) /*!< @brief MSM_SP not ready for usage */
#define MSM_SP_STATUS_DATA_NOT_READY (SYSTEM_MAKE_COMPONENT_STATUS( \
    MSM_COMP_ID, MSM_SP_IF_ID, SEVERITY_SEVERE, \
    MSM_SP_STAT_VAL_DATA_NOT_READY)) /*!< @brief MSM_SP not ready for usage */
	


/**  @brief The MSM SP return type
**/
typedef uint32_t MSM_SP_STATUS;


/**
 * @brief Infinite value.
 */
#define MSM_SP_INFINITE_TIME 0xFFFFFFFF

/**
 * @brief Invalid value. Can be used for initialise time and packet number, for example.
 */
#define MSM_SP_INVALID_OFFSET 0xFFFFFFFF

/**
 * @brief Invalid value. Can be used for initialise time and speed 
 */
#define MSM_SP_INVALID_SPEED 0xFFFFFFFF

/** @brief MSM_SP_USER_COOKIE User Context parameter (aka user cookie) */
typedef uint32_t MSM_SP_USER_COOKIE;

/**
 * @brief Types of reasons for a callbacks
 */
typedef enum MSM_SP_NFY_REASON_TAG
{
    MSM_SP_NFY_REASON_INVALID = 0,  /*!< @brief invalid value (don't use it) */

    MSM_SP_NFY_REASON_UPDATE,       /*!< @brief Client requested an update (of speed/position)  */
    MSM_SP_NFY_REASON_QUERY,        /*!< @brief Client requested to query (the current speed/position) */

    MSM_SP_NFY_REASON_LAST          /*!< @brief Last value (don't use it)*/
} MSM_SP_NFY_REASON;

/**
 * @brief  Types of reason for hole callbacks
 */
typedef enum _MSM_SP_HOLE_NFY_REASON
{
    E_MSM_SP_HOLE_NFY_REASON_INVALID=0,
    E_MSM_SP_HOLE_NFY_REASON_BEFORE_SKIP,
    E_MSM_SP_HOLE_NFY_REASON_AFTER_SKIP,
	E_MSM_SP_HOLE_NFY_REASON_SKIP_AVOID_HOLE,
    E_MSM_SP_HOLE_NFY_REASON_LAST
} MSM_SP_HOLE_NFY_REASON;


/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client about
 *  the current speed. The callback is called after the client asks to set or
 *  get the speed by calling either #MSM_SP_SetSpeed or #MSM_SP_GetSpeed
 *  {ASYNC}
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] nfy_reason The reason why the notification was raised (get or set)
 *  @param[in] status Result of the request
 *             Can be one of the following:
 *             #MSM_SP_STATUS_OK - Success 
 *             #MSM_SP_STATUS_UNSUPPORTED_SPEED - The request speed is not supported 
 *             #MSM_SP_STATUS_BUSY - There already is a pending set/get speed request and another 
 *                                   set/get speed request is not allowed
 *             #MSM_SP_STATUS_NOT_ALLOWED set/get speed is not allowed on that connection
 *             #MSM_SP_STATUS_ERROR - General failure 
 * 
 *  @param[in] speed The current speed if the status is MSM_SP_STATUS_OK
 *
 *  @retval void
 *
 *  @sa #MSM_SP_RegisterSpeedListener
 *  @sa #MSM_SP_NFY_REASON
 */
/*===========================================================================*/
typedef void (*MSM_SP_SPEED_LISTENER)(
    MCM_MEDIACONN_HANDLE   h_media_connection,
    MSM_SP_NFY_REASON      nfy_reason,
    MSM_SP_STATUS          status,
    int32_t                speed);

/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client about
 *  the current position. The callback is called after the client asks to set
 *  or get the position by calling either #MSM_SP_SetPosition or
 *  #MSM_SP_GetPosition
 *  {ASYNC}  
 *  When the callback in issued as a result of calling MSM_SP_SetPosition, 
 *  the MSM_UNIT_V_OFFSET position is always refers to MSM_REF_POINT_VSTART.
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] nfy_reason The reason why the notification was raised (get or set)
 *  @param[in] status Result of the request
 *             Can be one of the following:
 *             #MSM_SP_STATUS_OK - Success  
 *             #MSM_SP_STATUS_POSITION_OUT_OF_BOUNDS - The requested position 
 *                                                     change is out of bounds 
 *             #MSM_SP_STATUS_BUSY - There already is a pending set(get) position 
 *                                   request and another set(get) position request 
 *                                   is not allowed
 *             #MSM_SP_STATUS_NOT_ALLOWED set/get position is not allowed on that connection
 *             #MSM_SP_STATUS_ERROR - General failure 
 *
 *	@param[in] units Defines which units are given
 *  @param[in] play_position The play position itself. The relevant units are
 *							 defined in the parameter units, if the status is 
 *                           MSM_SP_STATUS_OK
 *
 *  @retval void
 *
 *  @sa #MSM_SP_RegisterPositionListener
 *  @sa #MSM_SP_NFY_REASON
 */
/*===========================================================================*/
typedef void (*MSM_SP_POSITION_LISTENER)(
    MCM_MEDIACONN_HANDLE		h_media_connection,
    MSM_SP_NFY_REASON			nfy_reason,
    MSM_SP_STATUS				status,
    MSM_UNITS					units,
    MSM_POSITION	            play_position);


/*===========================================================================*/
/**  @brief  A client-supplied callback function that notifies the client about
 *  jumping over a hole. The callback is called before starting to jump over a hole
 *  or after jumping over hole.
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
 *  @param[in] nfy_reason  The reason why the notification was raised
 *                        (before hole or after hole)
 *  @param[in] units Defines which units are given
 *  @param[in] current_position The current position itself. The relevant units are
 *							 defined in the parameter units, 
 *
 *  @retval void
 *
 *  @sa #MSM_RegisterHoleListener
 *  @sa #MSM_SP_HOLE_NFY_REASON
 */
/*===========================================================================*/
typedef void (*MSM_SP_HOLE_LISTENER)(
    MCM_MEDIACONN_HANDLE	h_media_connection,
    MSM_SP_HOLE_NFY_REASON	nfy_reason,
    MSM_UNITS			units,
    MSM_POSITION	        current_position);




/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client about
 *  the current position. The callback is called after the client asks to set
 *  or get the position by calling either #MSM_SP_SetPosition or
 *  #MSM_SP_GetPosition
 *  {ASYNC}  
 *  When the callback in issued as a result of calling MSM_SP_SetPosition, 
 *  the MSM_UNIT_V_OFFSET position is always refers to MSM_REF_POINT_VSTART.
 *
 *  @param[in] h_media_connection  Media connection to which the notification
 *                                 relates
  *  @param[in] status Result of the request
 *             Can be one of the following:
 *             #MSM_SP_STATUS_OK - Success  
 *             #MSM_SP_STATUS_POSITION_OUT_OF_BOUNDS - The requested position 
 *                                                     change is out of bounds 
 *             #MSM_SP_STATUS_BUSY - There already is a pending set(get) position 
 *                                   request and another set(get) position request 
 *                                   is not allowed
 *             #MSM_SP_STATUS_NOT_ALLOWED set/get position is not allowed on that connection
 *             #MSM_SP_STATUS_ERROR - General failure 
 *
 *	@param[in] units Defines which units are given
 *  @param[in] play_position The play position itself. The relevant units are
 *							 defined in the parameter units, if the status is 
 *                           MSM_SP_STATUS_OK
 *
 *  @retval void
 *
 *  @sa #MSM_SP_RegisterPositionListener
 *  @sa #MSM_SP_NFY_REASON
 */
/*===========================================================================*/
typedef void (*MSM_SP_DURATION_LISTENER)(
		MCM_MEDIACONN_HANDLE    h_media_connection,
		MSM_SP_STATUS           status,
		uint32_t                duration);
/*===========================================================================*/
/**  @brief Initialises the MSM_SP Interface. All clients should call
 *          this before any further calls.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_Init(void);

/*===========================================================================*/
/**  @brief Terminates the MSM_SP Interface. All clients should call
 *          this after they have finished with the interface.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_Term(void);

/*===========================================================================*/
/**  @brief Sets the running speed of the specified connection.
 *
 *  Once the new speed starts operating, an MSM_SP_SPEED_LISTENER
 *  notification is sent.
 *  If the connection does not support speed change (like recording
 *  connection) MSM_SP_STATUS_NOT_ALLOWED is returned
 *  There can be only one request for set speed at a time per connection. 
 *  Once MSM_SP_SetSpeed is called, it cannot be called again until 
 *  MSM_SP_SPEED_LISTENER is called.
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
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *	@retval	#MSM_SP_STATUS_NOT_READY when called not in PVR stage.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is no set speed request already being executed on that
 *        connection. (i.e. MSM_SP_SetSpeed was called on that connection but
 *        MSM_SP_SPEED_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   MSM_SP_SPEED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_SetSpeed(
    MCM_MEDIACONN_HANDLE	h_media_connection,
    int32_t					speed);

/*===========================================================================*/
/**  @brief Queries the current speed of the specified connection.
 *
 *  The speed is returned via the function MSM_SP_SPEED_LISTENER
 *  There can be only one request for get speed at a time per connection.
 *  Once MSM_SP_GetSpeed is called, it cannot be called again until 
 *  MSM_SP_SPEED_LISTENER is called.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *	@retval	#MSM_SP_STATUS_NOT_READY when called not in PVR stage.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is no get speed request already being executed on that
 *        connection. (i.e. MSM_SP_GetSpeed was called on that connection but
 *        MSM_SP_SPEED_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   #MSM_SP_SPEED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_GetSpeed(
    MCM_MEDIACONN_HANDLE h_media_connection,
	MSM_SP_SPEED_LISTENER 	speed_listener);

/*===========================================================================*/
/**  @brief Changes the playing position of the specified connection.
 *          Once the position has been set, an MSM_SP_POSITION_LISTENER notification
 *          will be sent.
 *
 *	There can be only one request for set position at a time per connection. 
 *  Once MSM_SP_SetPosition is called, it cannot be called again until 
 *  MSM_SP_POSITION_LISTENER is called.
 *  All units will be returned in the position notification.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *	@param[in] units Defines which unit is used for this set position
 *  @param[in] p_position Pointer to the play position to set to. The relevant
 *                        unit is defined in the parameter units.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval MSM_SP_STATUS_TOO_MANY_UNITS If there is more than one unit specified.
 *	@retval	#MSM_SP_STATUS_NOT_READY when called not in PVR stage.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *  
 *  @pre  There is no set position request already being executed on that
 *        connection. (i.e. MSM_SP_SetPosition was called on that connection but
 *        MSM_SP_POSITION_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   MSM_SP_POSITION_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_SetPosition(
    MCM_MEDIACONN_HANDLE		h_media_connection,
	MSM_UNITS					units,
	MSM_POSITION	            const *p_position);

/*===========================================================================*/
/**  @brief Queries the current playing position of the specified connection.
 *          Once the position is retrieved, an MSM_SP_POSITION_LISTENER notification
 *          will be raised.
 *
 *	There can be only one request for get position at a time per connection. 
 *  Once MSM_SP_GetPosition is called, it cannot be called again until 
 *  MSM_SP_POSITION_LISTENER is called.
 *  The units that will be returned in the position notification are specified.
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *	@param[in] units Defines which units should be used when there is a position
 *					 notification
 *  @param[in] relative_to Only if units includes MSM_UNITS_VFILE this 
 *			   parameter should be set.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *	@retval	#MSM_SP_STATUS_NOT_READY when called not in PVR stage.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  There is no get position request already being executed on that
 *        connection. (i.e. MSM_SP_GetPosition was called on that connection but
 *        MSM_SP_POSITION_LISTENER was not raised yet)
 *        MCM_MEDIACONN_TYPE must be either:
 *        - MCM_MEDIACONN_TYPE_PLAYBACK
 *        - MCM_MEDIACONN_TYPE_IP_VODPLAYBACK
 *  @sa   MSM_SP_POSITION_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_GetPosition(
    MCM_MEDIACONN_HANDLE	h_media_connection,
	MSM_UNITS				units,
	MSM_REF_POINT				relative_to,
	MSM_SP_POSITION_LISTENER	position_listener);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after
 *          #MSM_SP_SetSpeed or #MSM_SP_GetSpeed
 *
 *  @param[in] speed_listener The speed notification function to be called.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_ALREADY_REGISTERED A notification function is already
 *			registered
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no speed notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_RegisterSpeedListener(
    MSM_SP_SPEED_LISTENER speed_listener);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with #MSM_SP_RegisterSpeedListener
 *
 *  @param[in] speed_listener The function to unregsiter
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_NOT_REGISTERED No notification function is registered
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre The given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_UnregisterSpeedListener(
    MSM_SP_SPEED_LISTENER speed_listener);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called after
 *          #MSM_SP_SetPosition or #MSM_SP_GetPosition
 *
 *  @param[in] position_listener The position notification function to be called.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_ALREADY_REGISTERED A notification function is already
 *			registered
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no position notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_RegisterPositionListener(
    MSM_SP_POSITION_LISTENER position_listener);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with #MSM_SP_RegisterPositionListener
 *
 *  @param[in] position_listener The function to unregsiter
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_NOT_REGISTERED No notification function is registered
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre The given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_UnregisterPositionListener(
    MSM_SP_POSITION_LISTENER position_listener);

/*===========================================================================*/
/**  @brief Registers a callback function which will be called 
 *     before jumping over a hole, or after jumping over a hole
 *
 *  @param[in] hole_listener The hole notification function to be called.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_ALREADY_REGISTERED A notification function is already
 *			registered
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no hole notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_RegisterHoleListener(
    MSM_SP_HOLE_LISTENER hole_listener);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with #MSM_SP_RegisterPositionListener
 *
 *  @param[in] hole_listener The function to unregsiter
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_NOT_REGISTERED No notification function is registered
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre The given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_UnregisterHoleListener(
    MSM_SP_HOLE_LISTENER hole_listener);


/*===========================================================================*/
/**  @brief Registers a callback function which will be called after MSM_SP_GetDuration
 *
 *  @param[in] duration_listener The duration notification function to be called.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_ALREADY_REGISTERED A notification function is already
 *			registered
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre There is no speed notification function already registered
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_RegisterDurationListener(
    MSM_SP_DURATION_LISTENER duration_listener);

/*===========================================================================*/
/**  @brief Unregisters the callback function which was previously registered
 *          with #MSM_SP_RegisterDuratioListener
 *
 *  @param[in] duration_listener The function to unregsiter
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_NOT_REGISTERED No notification function is registered
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre The given function is currently registered
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_UnregisterDurationListener(
    MSM_SP_DURATION_LISTENER duration_listener);
/*===========================================================================*/
/**  @brief Queries the expected duration of Smooth Streaming download in miliseconds 
						(data is taken from ABR by MS/DLI)
 * 
 *
 *  @param[in] vfile_locator The vfile locator. 
 *  @param[in,out] duration contains the duration of the recording
	
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *	@retval #MSM_SP_STATUS_DATA_NOT_READY if data is not yet ready.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_GetExpectedDuration(
	SYSTEMLOCATOR_Handle	vfile_locator,
	xint64_t *duration);
/*===========================================================================*/	
/**  @brief Queries the expected size of Smooth Streaming download in bytes 
						(data is taken from ABR by MS/DLI)
 *
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *  @param[in,out] size contains the expected size of the recording

 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *	@retval #MSM_SP_STATUS_DATA_NOT_READY if data is not yet ready.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_GetExpectedSize(
	MCM_MEDIACONN_HANDLE h_media_connection,
	xint64_t *size);
/*===========================================================================*/
/**  @brief Queries the current duration of playback (data is taken from AVCU by MS)
 *
 *	for now we assumming that there will be only single call per mcon
 *
 *  @param[in] h_media_connection The Media Connection Handle.
 *
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_ERROR on any error.
 *
 *  @pre  
 *
 *  @sa   MSM_SP_POSITION_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_SP_GetDuration(
	MCM_MEDIACONN_HANDLE h_media_connection);

/*===========================================================================*/
/**   @brief Convert an offset from a unit to a/several unit(s).
 *     This function is a wrapup for MSM_MFS_VFile_Convert,in order to support cases that the from_unit is vfile offset and
       the from_unit_ref is current which is not supported by the original function. This function can be called only when playback is running. 
 *     
 *    @param[in] h_media_connection The Media Connection Handle.
 *	  @param[in] from_unit The unit of the offset, into pPosition, to convert. Only one unit can be given.
 *	                        (The other fields in pPosition should be treated as invalid)
 *    @param[in] from_ref_point The ref point if from_unit is vfile offset.
 *    @param[in] to_units  A bitmask of all the units in which the given offset should be converted. 
 *	  @param[in] to_ref_point The ref point if to_units is vfile offset.
 *	  @param[in,out] pPosition contains the offset to convert as well as the result of the conversion.
 *      
 *  @retval #MSM_SP_STATUS_OK upon successful completion.
 *  @retval #MSM_SP_STATUS_ERROR on any error. 
 *
 *  @sa   MSM_MFS_VFile_Convert
 */
 /*===========================================================================*/
SYSTEM_STATUS MSM_SP_ConvertByMC(MCM_MEDIACONN_HANDLE	h_media_connection,
                                  MSM_UNITS				from_unit,
                                    MSM_REF_POINT		from_ref_point,
                                    MSM_UNITS           to_units,
                                    MSM_REF_POINT		to_ref_point,
                                    MSM_POSITION		*pPosition);


/* @} */

#endif  /* MSM_SP_H_ */



