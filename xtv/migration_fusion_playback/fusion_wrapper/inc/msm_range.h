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

#ifndef MSM_RANGE_H_
#define MSM_RANGE_H_

#include "system_common.h" /* for SYSTEM_SYSTEM_MAKE_COMPONENT_STATUS */
#include "systemlang.h"
#include "nds/xstd.h"
#include "mcm_mediaconn.h" /* for MCM_MEDIACONN_HANDLE */
#include "msm_common.h"
#include "camm_common.h" /* for CAMM_CAProviderId */


/** @cond PUBLIC_API */

/******************************************************************************/
/**
 *   @addtogroup MSM_RANGE
 *   @{
 *      This Interface manages ranges during playback.
 * 
******************************************************************************/

/*===========================================================================*/
/* Some remarks regarding ranges
   ------------------------------

   For the following functions ranges means "a chunk of stream that
   can be streamed with a single key per encryption method".

   It is assumed that the client of this API always activates the current and
   the next ranges simultaneously whenever it is possible. 
*/
/*===========================================================================*/

/** @brief The maximum packet number defined in terms of high and low XINT64. 
		   It is used as the highest packet of the last available range of
		   the recording. */
#define MSM_RANGE_INFINITY_XINT64_HIGH (0x7FFFFFFF) /*!< @brief the infinite
														value of XINT64 high bytes */
#define MSM_RANGE_INFINITY_XINT64_LOW (0xFFFFFFFF) /*!< @brief the infinite
														value of XINT64 low bytes */

#define MSM_RANGE_MAX_NUM_OF_RANGES  (12) /*!< @brief The maximum number of active ranges */

#define MSM_RANGE_MAX_SCR_STREAMS	(16) /*!< @brief The maximum number of scrambled streams */

#define MSM_RANGE_ILLEGAL_SESSION_HANDLE  (0)  /*!< @brief Illegal handle value
													 for MSM_RANGE_SESSION_HANDLE */

#define MSM_RANGE_ILLEGAL_RANGE_HANDLE  (0)  /*!< @brief Illegal handle value
													for MSM_RANGE_HANDLE */

/** @brief MSM_RANGE_STATUS different values */
enum MSM_RNG_STAT_VAL
{
	MSM_RNG_STAT_VAL_OK = 0,
	MSM_RNG_STAT_VAL_NO_MORE_RANGES_AVAILABLE,
	MSM_RNG_STAT_VAL_RANGE_BLOCKED,
	MSM_RNG_STAT_VAL_RETURN_PARTIAL_RANGES,
	MSM_RNG_STAT_VAL_RANGE_ALREADY_EXIST,
	MSM_RNG_STAT_VAL_ERROR,
	MSM_RNG_STAT_VAL_RANGE_NOT_PREPARED,
	MSM_RNG_STAT_VAL_RANGE_IS_PREPARING,
	MSM_RNG_STAT_VAL_RANGE_IS_PREPARED,
	MSM_RNG_STAT_VAL_RANGE_IS_ACTIVATED,
	MSM_RNG_STAT_VAL_MAX_NUM_OF_RANGES_EXCEEDED,		
	MSM_RNG_STAT_VAL_INVALID_MCM_HANDLE,
	MSM_RNG_STAT_VAL_INVALID_RANGE_HANDLE,
	MSM_RNG_STAT_VAL_INVALID_DIRECTION,		
	MSM_RNG_STAT_VAL_LISTENER_ALREADY_REGISTERED,
	MSM_RNG_STAT_VAL_SESSION_ALREADY_ALLOCATED,
	MSM_RNG_STAT_VAL_INVALID_SESSION_HANDLE,
	MSM_RNG_STAT_VAL_RANGES_ARE_STILL_ALLOCATED,
	MSM_RNG_STAT_VAL_DISK_READ_ERROR,
	MSM_RNG_STAT_VAL_NOT_READY,
	MSM_RNG_STAT_VAL_NOT_IMPLEMENTED
};

/** @brief return status for MSM_RANGE */
#define MSM_RANGE_STATUS_OK								(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_NONE,    MSM_RNG_STAT_VAL_OK))							/*!< @brief Success status */
#define MSM_RANGE_STATUS_NO_MORE_RANGES_AVAILABLE		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_NONE,  MSM_RNG_STAT_VAL_NO_MORE_RANGES_AVAILABLE))		/*!< @brief No more ranges are available */
#define MSM_RANGE_STATUS_RANGE_BLOCKED					(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_WARNING, MSM_RNG_STAT_VAL_RANGE_BLOCKED))				/*!< @brief Range cannot be played */
#define MSM_RANGE_STATUS_RETURN_PARTIAL_RANGES			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_WARNING, MSM_RNG_STAT_VAL_RETURN_PARTIAL_RANGES))		/*!< @brief Only part of the ranges were returned because the
																																																maximum number of ranges has been exceeded */
#define MSM_RANGE_STATUS_RANGE_ALREADY_EXIST			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_WARNING, MSM_RNG_STAT_VAL_RANGE_ALREADY_EXIST))		/*!< @brief Range already exists */
#define MSM_RANGE_STATUS_ERROR							(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_ERROR))						/*!< @brief General error status */
#define MSM_RANGE_STATUS_RANGE_NOT_PREPARED				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_RANGE_NOT_PREPARED))			/*!< @brief Range cannot be activated since it is not prepared */
#define MSM_RANGE_STATUS_RANGE_IS_PREPARING				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_RANGE_IS_PREPARING))			/*!< @brief Range cannot be re-prepared since it is currently being prepared */
#define MSM_RANGE_STATUS_RANGE_IS_PREPARED				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_RANGE_IS_PREPARED))			/*!< @brief Range cannot be prepared since it is already prepared */
#define MSM_RANGE_STATUS_RANGE_IS_ACTIVATED				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_RANGE_IS_ACTIVATED))			/*!< @brief Range cannot be prepared or activated since it is already activated */
#define MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_MAX_NUM_OF_RANGES_EXCEEDED))	/*!< @brief The maximum number of ranges has been exceeded */
#define MSM_RANGE_STATUS_INVALID_MCM_HANDLE				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_INVALID_MCM_HANDLE))			/*!< @brief Invalid MCM_handle */
#define MSM_RANGE_STATUS_INVALID_RANGE_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_INVALID_RANGE_HANDLE))		/*!< @brief Invalid range handle */
#define MSM_RANGE_STATUS_INVALID_DIRECTION				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_INVALID_DIRECTION))			/*!< @brief Invalid direction */
#define MSM_RANGE_STATUS_LISTENER_ALREADY_REGISTERED	(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_LISTENER_ALREADY_REGISTERED))/*!< @brief Listeners are already registered */
#define MSM_RANGE_STATUS_SESSION_ALREADY_ALLOCATED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_SESSION_ALREADY_ALLOCATED))	/*!< @brief If a session is already allocated for this MCM handle */
#define MSM_RANGE_STATUS_INVALID_SESSION_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_INVALID_SESSION_HANDLE))		/*!< @brief Invalid session handle */
#define MSM_RANGE_STATUS_RANGES_ARE_STILL_ALLOCATED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_RANGES_ARE_STILL_ALLOCATED))	/*!< @brief Not all the ranges were released */
#define MSM_RANGE_STATUS_DISK_READ_ERROR				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_DISK_READ_ERROR))			/*!< @brief An error occurred reading from the disk */
#define MSM_RANGE_STATUS_NOT_READY				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_NOT_READY))			/*!< @brief MSM_RANGE not ready for usage */
#define MSM_RANGE_STATUS_NOT_IMPLEMENTED				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RANGE_IF_ID, SEVERITY_SEVERE,  MSM_RNG_STAT_VAL_NOT_IMPLEMENTED))			/*!< @brief function not implemented (only interface) */



/** @brief MSM_RANGE_DIRECTION Used to specify the direction */
typedef enum MSM_RANGE_DIRECTION_TAG	
{
	MSM_RANGE_DIRECTIONUndefined=0,	   /*!< @brief Undefined value - an error catcher */

	MSM_RANGE_DIRECTIONForward,		   /*!< @brief The direction is forward */
	MSM_RANGE_DIRECTIONBackward,		   /*!< @brief The direction is backward */
	MSM_RANGE_DIRECTIONRelativeLastValue  /*!< @brief Direction last value */
} MSM_RANGE_DIRECTION;

/** @brief MSM_RANGE_REFRESH_ACTION Used to specify the refresh action */
typedef enum MSM_RANGE_REFRESH_ACTION_TAG	
{
	MSM_RANGE_REFRESH_ACTIONUndefined=0,	   /*!< @brief Undefined value - an error catcher */

	MSM_RANGE_REFRESH_ACTIONPrepare,		   /*!< @brief The action is prepare and activate */
	MSM_RANGE_REFRESH_ACTIONActivate,		   /*!< @brief The action is activate */
	MSM_RANGE_REFRESH_ACTIONRelativeLastValue  /*!< @brief Direction last value */
} MSM_RANGE_REFRESH_ACTION;

/** @brief MSM_RANGE_SESSION_HANDLE Defines a unique handle for a session */
typedef uint32_t MSM_RANGE_SESSION_HANDLE;

/** @brief MSM_RANGE_HANDLE Defines a unique handle for a range */
typedef uint32_t MSM_RANGE_HANDLE;

/** @brief MSM_RANGE_USER_COOKIE User Context parameter (aka user cookie) */
typedef uint32_t MSM_RANGE_USER_COOKIE;


/*===========================================================================*/


/** @brief MSM_RANGE_DATA range data */
typedef struct MSM_RANGE_DATA_TAG	
{
	MSM_RANGE_HANDLE		range_handle;	/*!< @brief A unique handle for this range */
	xint64_t				lowPktNum;		/*!< @brief The lowest packet number that
												  is included in the range */
	xint64_t				lowTime;		/*!< @brief The lowest time that
											is included in the range */
	xint64_t				highPktNum;		/*!< @brief The highest packet number that
												  is included in the range.
												  MSM_RANGE_INFINITY signifies that
												  this is the last currently available
												  range */
	xint64_t				highTime;		/*!< @brief The highest time that
												is included in the range.
												MSM_RANGE_INFINITY signifies that
												this is the last currently available
												range */
	MSM_RANGE_HANDLE	   *pRanges_array;  /*!< @brief A subset of the current valid
											      ranges of the same elementary pid as
												  this range handle, that can be
	                                              activated simultaneously with this
												  range.
												  This subset is called activation data */
    uint16_t				ranges_array_size; /*!< @brief The number of ranges in
													pRanges_array */
	SYSTEM_STATUS			status;			   /*!< @brief the status of the range */
} MSM_RANGE_DATA;

/** @brief MSM_RANGE_HANDLE_AND_STATUS */
typedef struct MSM_RANGE_HANDLE_AND_STATUS_TAG	
{
	MSM_RANGE_HANDLE	range_handle;	/*!< @brief A unique range handle for a playback */
	SYSTEM_STATUS		status;			/*!< @brief The status of this range */
} MSM_RANGE_HANDLE_AND_STATUS;

/** @brief MSM_RANGE_REFRESH_DATA */
typedef struct MSM_RANGE_REFRESH_DATA_TAG	
{
	MSM_RANGE_HANDLE			range_handle;	/*!< @brief A unique range handle for
													  a playback */
	MSM_RANGE_REFRESH_ACTION	refreshAction;	/*!< @brief The refresh action to be
													  done with this range */
} MSM_RANGE_REFRESH_DATA;


/** @brief MSM_RANGE_ACTIVATION_DATA */
typedef struct MSM_RANGE_ACTIVATION_DATA_TAG	
{
	MSM_RANGE_HANDLE		range_handle;		/*!< @brief A unique range handle */
	MSM_RANGE_HANDLE	   *pRange_array;		/*!< @brief A subset of the current
												     valid ranges of the same
													 elementary pid as this range
													 handle, that can be activated
													 simultaneously with this range.
													 This subset is called activation
													 data */
	uint16_t				range_array_size;	/*!< @brief The number of ranges in
													 pRanges_array */
} MSM_RANGE_ACTIVATION_DATA;


/*===========================================================================*/
/**   @brief This callback function notifies the client that the session has
      @brief been allocated

	  This function is registered with the MSM_RANGE via the
	  #MSM_RANGE_RegisterListeners method.
	  This callback function is called when the session is allocated.
	  This function can be called before #MSM_RANGE_OpenPlaybackSession has
	  returned.{ASYNC}

	  @param[in] session_handle A session handle for the playback session.
	  @param[in] MCM_handle An MCM handle sent with the call to 
				 #MSM_RANGE_OpenPlaybackSession.
	  @param[in] cookie The cookie sent with the call to 
				 #MSM_RANGE_OpenPlaybackSession
	  @param[in] status, can be one of the following:
				 #MSM_RANGE_STATUS_OK If successful, a session handle was
				 allocated.

	 			 Error status in the following cases: 
	 			 #MSM_RANGE_STATUS_SESSION_ALREADY_ALLOCATED If a session is
				 already allocated for this MCM handle
				 #MSM_RANGE_STATUS_INVALID_MCM_HANDLE Invalid MCM_handle was
				 given
				 #MSM_RANGE_STATUS_ERROR Otherwise 

	  @sa MSM_RANGE_OpenPlaybackSession
      @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_SESSION_OPENED_LISTENER) (
							MSM_RANGE_SESSION_HANDLE  session_handle,
							MCM_MEDIACONN_HANDLE	  MCM_handle,
							MSM_RANGE_USER_COOKIE	  cookie,
							SYSTEM_STATUS		  status);

/*===========================================================================*/
/**   @brief This callback function notifies the client that the session is closed

	  This function is registered with the MSM_RANGE via the
	  #MSM_RANGE_RegisterListeners method.
	  This callback function is called when the session is closed.
	  No callback functions will be called for this session after this function
	  is called.
	  This function can be called before #MSM_RANGE_ClosePlaybackSession has
	  returned.{ASYNC}

	  @param[in] session_handle A session handle for the playback session.
	  @param[in] cookie The cookie sent with the call to 
				 #MSM_RANGE_OpenPlaybackSession
	  @param[in] status, can be one of the following:
				 #MSM_RANGE_STATUS_OK If successful, a session handle was
				 closed and the session handle is no longer valid.

				 Error status in the following cases: 
				 #MSM_RANGE_STATUS_INVALID_SESSION_HANDLE Invalid session handle
				 was given to #MSM_RANGE_ClosePlaybackSession
	     	         #MSM_RANGE_STATUS_RANGES_ARE_STILL_ALLOCATED There are still
	                         active ranges for this session_handle and they must be released
				 before #MSM_RANGE_ClosePlaybackSession can be called. 
				 #MSM_RANGE_STATUS_ERROR Otherwise

	  @sa MSM_RANGE_ClosePlaybackSession
      @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_SESSION_CLOSED_LISTENER) (
								MSM_RANGE_SESSION_HANDLE  session_handle,
								MSM_RANGE_USER_COOKIE	  cookie,
								SYSTEM_STATUS		  status);

/*===========================================================================*/
/**   @brief This callback function notifies the client about the ranges it has
			 requested.
			 
	  This function is registered with the MSM_RANGE via the
	  #MSM_RANGE_RegisterListeners method.
	  This callback function is called as a result of the call to
	  #MSM_RANGE_RequestRange.
	  This function can be called before #MSM_RANGE_RequestRange has returned.
	  A new range may change the activation data of the other ranges.
	  In order to know the current activation data of all ranges, 
	  #MSM_RANGE_ActivationData should be called.
	  If there are no available ranges for this request ranges_array_size will
	  be 0. If some of the relevant ranges were already
	  given by #MSM_RANGE_REQUESTED_LISTENER and they are still active they
	  will be given again and it is the responsibility of the caller to 
	  check whether the same ranges were returned again.{ASYNC}
	  
	  @param[in] session_handle A session handle for the playback session.
      @param[in] pRanges_array An array of ranges and their data,allocated by
				 the caller. The ranges are in order of position, with the
				 closest to the packet specified first.
				 The status of each range should be checked, either
				 #MSM_RANGE_STATUS_OK
				 #MSM_RANGE_STATUS_RANGE_ALREADY_EXIST
				 {SIZEPARAM(ranges_array_size) 
				 SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
	  @param[in] ranges_array_size The number of ranges in pRanges_array
	  @param[in] synch_number A unique number used for synchronization between 
	             the time this listener is received and the time 
				 #MSM_RANGE_NEW_RNG_AVAIL_LISTENER is received.
	  @param[in] cookie The cookie sent with the call to #MSM_RANGE_OpenPlaybackSession
	  @param[in] status, can be one of the following:
				 #MSM_RANGE_STATUS_OK Ranges data was calculated successfully.
				 #MSM_RANGE_STATUS_RETURN_PARTIAL_RANGES Only part of the
				 ranges were returned because returning all the ranges will
				 cause the number of ranges to exceed the maximum number of
				 ranges.
				 #MSM_RANGE_STATUS_NO_MORE_RANGES_AVAILABLE No more ranges are
				 available in the direction requested.
  
				 If the status is not #MSM_RANGE_STATUS_OK,
				#MSM_RANGE_STATUS_RETURN_PARTIAL_RANGES and not 
				#MSM_RANGE_STATUS_NO_MORE_RANGES_AVAILABLE the parameters 
				 pRanges_array, ranges_array_size should be ignored.

				 Error status in the following cases:
				 #MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED The maximum
				 number of ranges has been exceeded. Ranges must be released
				 before new ranges can be given. 
				 #MSM_RANGE_STATUS_INVALID_SESSION_HANDLE Invalid session handle
				 was given to #MSM_RANGE_RequestRange
				 #MSM_RANGE_STATUS_DISK_READ_ERROR if an error occurred
				 reading from the disk
				 #MSM_RANGE_STATUS_ERROR Otherwise

	  @sa MSM_RANGE_RequestRange()
	  @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_REQUESTED_LISTENER) (
								MSM_RANGE_SESSION_HANDLE    session_handle,
								MSM_RANGE_DATA			   *pRanges_array,
								uint16_t				    ranges_array_size,
								uint32_t				    synch_number,
								MSM_RANGE_USER_COOKIE	    cookie,
								SYSTEM_STATUS				status);

/*===========================================================================*/
/**   @brief This callback function notifies the client that there is a new range

	  This function is registered with the MSM_RANGE via the
	  #MSM_RANGE_RegisterListeners method.
	  This callback function is called when there is a new range and it specifies
	  the elementary stream that is relevant for this range.
	  This can happen only if the playback is of an active recording.
	  #MSM_RANGE_RequestRange should be called with this elementary stream in
	  order to retrieve the range's information.{ASYNC}

	  @param[in] session_handle A session handle for the playback session.
      @param[in] stream_component A stream component (elementary stream pid) 
				 that the new range is relevant for.
	  @param[in] synch_number A unique number used for synchronization between 
	             the time this listener is received and the time 
				 #MSM_RANGE_REQUESTED_LISTENER is received.
	  @param[in] cookie The cookie sent with the call to 
				 #MSM_RANGE_OpenPlaybackSession

      @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_NEW_RNG_AVAIL_LISTENER) (
								MSM_RANGE_SESSION_HANDLE  session_handle,
								uint16_t				  stream_component,
								uint32_t				  synch_number,
								MSM_RANGE_USER_COOKIE	  cookie);

/*===========================================================================*/
/**   @brief This callback function notifies the client that there is an update
      @brief to an existing range

	  This function is registered with the MSM_RANGE via the
	  #MSM_RANGE_RegisterListeners method.
	  This callback function is called when there is an update to an existing
	  range, i.e. to a range that was given by #MSM_RANGE_REQUESTED_LISTENER. 
	  This function is called only if the playback is of an active recording.
	  {ASYNC}

  	  @param[in] session_handle A session handle for the playback session.
      @param[in] pRanges_array An array of ranges, allocated by the caller. {SIZEPARAM(ranges_array_size) SIZECONST(MSM_RANGE_MAX_NUMBER_OF_RANGES)}
	  @param[in] ranges_array_size The number of ranges in pRanges_array
	  @param[in] cookie The cookie sent with the call to 
	             #MSM_RANGE_OpenPlaybackSession

      @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_UPDATE_RNG_LISTENER) (
							MSM_RANGE_SESSION_HANDLE   session_handle,
							MSM_RANGE_DATA			  *pRanges_array,
							uint16_t				   ranges_array_size,
							MSM_RANGE_USER_COOKIE	   cookie);

/*===========================================================================*/
/**   @brief This callback function notifies the client about the details of 
			 the range and whether or not it was successfully prepared.
			 
	  This function is registered with the MSM_RANGE via the 
	  #MSM_RANGE_RegisterListeners method.
	  This callback function is called as a result of the call to 
	  #MSM_RANGE_PrepareRange.
	  This function can be called before #MSM_RANGE_PrepareRange has returned.
	  Each call may include one or more of the ranges that were given to 
	  #MSM_RANGE_PrepareRange.{ASYNC}

  	  @param[in] session_handle A session handle for the playback session.
      @param[in] pRanges_array An array of ranges and their statuses, allocated
				 by the caller.
				 A status can be one of the following:
	 @retval			#MSM_RANGE_STATUS_OK Range has been prepared and can be
					activated. It does not mean that range can be played. The
					status returned at activation should be checked.
	 @retval			#MSM_RANGE_STATUS_RANGE_IS_PREPARING Range cannot be
					re-prepared since it is currently being prepared.
	 @retval			#MSM_RANGE_STATUS_RANGE_IS_PREPARED  Range cannot be
					prepared since it is already prepared
	 @retval			#MSM_RANGE_STATUS_RANGE_IS_ACTIVATED Range cannot be
					prepared since it is already activated
	 @retval			#MSM_RANGE_STATUS_INVALID_RANGE_HANDLE Invalid range_handle
					was given to #MSM_RANGE_PrepareRange
	 @retval			#MSM_RANGE_STATUS_ERROR Otherwise.{SIZEPARAM(ranges_array_size) SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
	  @param[in] ranges_array_size The number of ranges in pRanges_array
	  @param[in] cookie The cookie sent with the call to #MSM_RANGE_OpenPlaybackSession
	  @param[in] status, can be one of the following:
			 #MSM_RANGE_STATUS_OK Range prepare request has been processed
				 successfully. The statuses of each range should be checked.
				 
			 If the status is not #MSM_RANGE_STATUS_OK the parameters 
				 pRanges_array, ranges_array_size should be ignored.

				 Error status in the following cases:
			 #MSM_RANGE_STATUS_INVALID_SESSION_HANDLE Invalid session handle
				 was given to #MSM_RANGE_PrepareRange
			 #MSM_RANGE_STATUS_ERROR An error occurred

      @sa MSM_RANGE_PrepareRange()
	  @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_PREPARED_LISTENER) (
							MSM_RANGE_SESSION_HANDLE	   session_handle,
							MSM_RANGE_HANDLE_AND_STATUS   *pRanges_array,
							uint16_t					   ranges_array_size,
							MSM_RANGE_USER_COOKIE	       cookie,
							SYSTEM_STATUS				   status);

/*===========================================================================*/
/**   @brief This callback function notifies the client whether or not ranges
	  @brief were successfully activated.
			 
	  This function is registered with the MSM_RANGE via the
	  #MSM_RANGE_RegisterListeners method.
	  This callback function is called as a result of the call to 
	  #MSM_RANGE_ActivateRange.
	  This function can be called before MSM_RANGE_ActivateRange has returned.
	  Each call may include one or more of the ranges that were given to 
	  #MSM_RANGE_ActivateRange.{ASYNC}

  	  @param[in] session_handle A session handle for the playback session.
	  @param[in] pRanges_array An array of ranges and their statuses, allocated
				 by the caller.
				 A status can be one of the following:
	 @retval			#MSM_RANGE_STATUS_OK Range has been activated.
	 @retval			#MSM_RANGE_STATUS_RANGE_BLOCKED Range cannot be played.
	 @retval			#MSM_RANGE_STATUS_RANGE_NOT_PREPARED If the range is not
					already prepared
	 @retval			#MSM_RANGE_STATUS_INVALID_RANGE_HANDLE Invalid range_handle
					was given to #MSM_RANGE_ActivateRange
	 @retval			#MSM_RANGE_STATUS_ERROR Otherwise.
				 {SIZEPARAM(ranges_array_size) SIZECONST(2)}
	  @param[in] ranges_array_size The number of ranges in pRanges_array
	  @param[in] cookie The cookie sent with the call to 
				 #MSM_RANGE_OpenPlaybackSession
	  @param[in] status, can be one of the following:
	 		 #MSM_RANGE_STATUS_OK Range activate request has been processed
				 successfully. The statuses of each range should be checked.
				 
				 If the status is not MSM_RANGE_STATUS_OK the parameters 
				 pRanges_array, ranges_array_size should be ignored.

				 Error status in the following cases:
	 		 #MSM_RANGE_STATUS_INVALID_SESSION_HANDLE Invalid session handle
				 was given to #MSM_RANGE_ActivateRange
	 		 #MSM_RANGE_STATUS_ERROR An error occured

      @sa MSM_RANGE_ActivateRange
	  @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_ACTIVATED_LISTENER) (
							MSM_RANGE_SESSION_HANDLE       session_handle,
							MSM_RANGE_HANDLE_AND_STATUS   *pRanges_array,
							uint16_t					   ranges_array_size,
							MSM_RANGE_USER_COOKIE		   cookie,
							SYSTEM_STATUS				   status);

/*===========================================================================*/
/**   @brief This callback function notifies the client that it should 
      @brief re-prepare the specified ranges.
			 
	  This function is registered with the MSM_RANGE via the
	  #MSM_RANGE_RegisterListeners method.
	  For each range a refresh action is given. The specified ranges may be
	  already activated but they should not be played until the refresh action
	  is performed.
	  If the action is #MSM_RANGE_REFRESH_ACTIONPrepare, the client must
	  re-prepare the specified range. Re-prepare means calling 
	  MSM_RANGE_PrepareRange and if needed #MSM_RANGE_ActivateRange again.
	  If the action is #MSM_RANGE_REFRESH_ACTIONActivate, the client must
	  re-activate the specified range. Re-activate means calling 
	  #MSM_RANGE_ActivateRange again.{ASYNC}

  	  @param[in] session_handle A session handle for the playback session.
	  @param[in] pRefresh_data_array An array of range handles for this
				 playback and the refresh action associated with each range,
				 allocated by the caller.
	  {SIZEPARAM(refresh_data_array_size) SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
	  @param[in] refresh_data_array_size Number of ranges to be refreshed
	  @param[in] cookie The cookie sent with the call to
				 MSM_RANGE_OpenPlaybackSession

      @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_REFRESH_LISTENER) (
						MSM_RANGE_SESSION_HANDLE    session_handle,
						MSM_RANGE_REFRESH_DATA	   *pRefresh_data_array,
						uint16_t					refresh_data_array_size,
						MSM_RANGE_USER_COOKIE		cookie);

/*===========================================================================*/
/**   @brief This callback function notifies the client whether the ranges 
	  @brief were successfully released or not.
	  
	  This function is registered with the MSM_RANGE via the
	  MSM_RANGE_RegisterListeners method.
	  This callback function is called as a result of the call to 
	  MSM_RANGE_ReleaseRange.
	  This function can be called before #MSM_RANGE_ReleaseRange has returned.
	  All ranges given to #MSM_RANGE_ReleaseRange will be returned in one
	  callback call.
	  The release of a range may change the activation data of the other ranges.
	  In order to know the current activation data of all ranges,
	  MSM_RANGE_ActivationData should be called.{ASYNC}

  	  @param[in] session_handle A session handle for the playback session.
      @param[in] pRanges_array An array of ranges and their statuses, allocated
				 by the caller.
				 A status can be one of the following:
	 @retval			#MSM_RANGE_STATUS_OK Range has been released.
	 @retval			#MSM_RANGE_STATUS_INVALID_RANGE_HANDLE range_handle is invalid
	 @retval			#MSM_RANGE_STATUS_ERROR Otherwise.
				 {SIZEPARAM(ranges_array_size) SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
	  @param[in] ranges_array_size The number of ranges
	  @param[in] cookie The cookie sent with the call to #MSM_RANGE_OpenPlaybackSession
	  @param[in] status, can be one of the following:
	 		 #MSM_RANGE_STATUS_OK Range release request has been processed
				 successfully. The statuses of each range should be checked.
				 
				 If the status is not MSM_RANGE_STATUS_OK the parameters 
				 pRanges_array, ranges_array_size should be ignored.

				 Error status in the following cases:
	 		 #MSM_RANGE_STATUS_INVALID_SESSION_HANDLE Invalid session handle
				 was given to #MSM_RANGE_ReleaseRange
			 #MSM_RANGE_STATUS_ERROR an error occurred.

      @sa MSM_RANGE_ReleaseRange
	  @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_RELEASED_LISTENER) (
							MSM_RANGE_SESSION_HANDLE     session_handle,
							MSM_RANGE_HANDLE_AND_STATUS *pRanges_array,
							uint16_t					  ranges_array_size,
							MSM_RANGE_USER_COOKIE	      cookie,
							SYSTEM_STATUS				  status);

/*===========================================================================*/
/**   @brief This callback function notifies the client about the activation
      @brief data of the ranges of a specific stream component.
			 
	  This function is registered with the MSM_RANGE via the
	  MSM_RANGE_RegisterListeners method.
	  This callback function is called as a result of the call to 
	  MSM_RANGE_ActivationData.
	  This function can be called before MSM_RANGE_ActivationData has returned.
	  {ASYNC}
	  
	  @param[in] session_handle A session handle for the playback session.
	  @param[in] pActivation_data_array An array of activation data per
				 active range, allocated by the caller. 
				 {SIZEPARAM(activation_data_array_size) 
				 SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
	  @param[in] activation_data_array_size The number of ranges in 
				 pActivation_data_array
	  @param[in] cookie The cookie sent with the call to 
				 #MSM_RANGE_OpenPlaybackSession
	  @param[in] status, can be one of the following:
				 MSM_RANGE_STATUS_OK Ranges activation data was calculated
				 successfully.
				 
				 If the status is not MSM_RANGE_STATUS_OK the parameters 
				 pActivation_ranges_array, activation_ranges_array_size should
				 be ignored.

				 Error status in the following cases:
	 		 MSM_RANGE_STATUS_INVALID_SESSION_HANDLE Invalid session handle
				 was given to MSM_RANGE_ActivationData
	 		 MSM_RANGE_STATUS_ERROR An error occurred

      @sa MSM_RANGE_ActivationData
	  @sa MSM_RANGE_RegisterListeners()
 */
/*===========================================================================*/
typedef void (*MSM_RANGE_ACTIVATION_DATA_LISTENER) (
						MSM_RANGE_SESSION_HANDLE    session_handle,
						MSM_RANGE_ACTIVATION_DATA  *pActivation_data_array,
						uint16_t					activation_data_array_size,
						MSM_RANGE_USER_COOKIE		cookie,
						SYSTEM_STATUS				status);

/*===========================================================================*/
/**  @brief The listeners that the client can set.
 */
/*===========================================================================*/
typedef struct
{
	MSM_RANGE_SESSION_OPENED_LISTENER  session_opened_listener;
	MSM_RANGE_SESSION_CLOSED_LISTENER  session_closed_listener;
	MSM_RANGE_REQUESTED_LISTENER	   ranges_requested_listener;
	MSM_RANGE_NEW_RNG_AVAIL_LISTENER   new_range_available_listener;
	MSM_RANGE_UPDATE_RNG_LISTENER	   update_ranges_listener;
	MSM_RANGE_PREPARED_LISTENER		   ranges_prepared_listener;
	MSM_RANGE_ACTIVATED_LISTENER	   ranges_activated_listener;
	MSM_RANGE_REFRESH_LISTENER		   refresh_ranges_listener;
	MSM_RANGE_RELEASED_LISTENER		   ranges_released_listener;
	MSM_RANGE_ACTIVATION_DATA_LISTENER activation_data_listener;
} MSM_RANGE_LISTENERS;


/*===========================================================================*/
/**  @brief Registers listeners

	 @param[in] pListeners The client's listeners. Some of the listeners may
				be null.
	 
	 @retval    #MSM_RANGE_STATUS_OK If successful, the notification functions
				were set.

	 @retval    Returns an error in the following cases: 
     @retval    #MSM_RANGE_STATUS_LISTENER_ALREADY_REGISTERED Listeners are
			    already registered
	 @retval	#MSM_RANGE_STATUS_ERROR Otherwise 
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_RegisterListeners(const MSM_RANGE_LISTENERS * pListeners);

/*===========================================================================*/
/**  @brief The relevant CA provider notifies that it should be called for this
     @brief MCM handle

	 This function is called by the CA provider before 
	 #MSM_RANGE_OpenPlaybackSession is called so when 
	 #MSM_RANGE_OpenPlaybackSession is called, the relevant CA provider is
	 already known.

	 @param[in] MCM_handle An MCM handle for the playback session.
	 @param[in] provId The CA provider ID to be used with this MCM handle
	 
	 @retval    #MSM_RANGE_STATUS_OK If successful, the notification was received
 	 @retval    #MSM_RANGE_STATUS_NOT_READY when called not in PVR stage.
     @retval    #MSM_RANGE_STATUS_ERROR Otherwise

     @sa MSM_RANGE_OpenPlaybackSession
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_NotifyCA(MCM_MEDIACONN_HANDLE		MCM_handle,
								 CAMM_CAProviderId			provId);

/*===========================================================================*/
/**  @brief Allocates a playback session

	 @param[in] MCM_handle An MCM handle for the playback session.
	 @param[in] cookie The cookie that will be sent with all listeners
	 
	 @retval    #MSM_RANGE_STATUS_OK If successful, the return status of the callback
				 function should be checked.
	 @retval    #MSM_RANGE_STATUS_NOT_READY when called not in PVR stage.
     @retval    #MSM_RANGE_STATUS_ERROR Otherwise

     @sa MSM_RANGE_NotifyCA
     @sa MSM_RANGE_SESSION_OPENED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_OpenPlaybackSession(
									MCM_MEDIACONN_HANDLE		MCM_handle,
									MSM_RANGE_USER_COOKIE		cookie);

/*===========================================================================*/
/**  @brief Closes a playback session

	 @param[in] session_handle A unique session handle for this playback
	 
	 @retval    #MSM_RANGE_STATUS_OK If successful, the return status of the callback
				 function should be checked.
 	 @retval    #MSM_RANGE_STATUS_NOT_READY when called not in PVR stage.

     @retval    #MSM_RANGE_STATUS_ERROR Otherwise 

     @sa MSM_RANGE_SESSION_CLOSED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_ClosePlaybackSession(
								MSM_RANGE_SESSION_HANDLE   session_handle);

/*===========================================================================*/
/**   @brief Get the ranges that correspond to the given stream component from
	  @brief the given start position.
			 
 	  Limitation: this function must be called only after the CA module was
	  notified about the pids.

	  @param[in] session_handle A session handle for the playback
	  @param[in] stream_component A stream component (elementary stream pid).
      @param[in] range_start_by_packet The position (in packets) to start
				 looking for ranges. This position will be included in the 
				 first returned range. If direction is forward, 
				 range_start_by_packet is the lowest packet number to be
				 included in the ranges.
				 If direction is backward, range_start_by_packet is the highest
				 packet number to be included in the ranges.
	  @param[in] range_end_by_packet The position (in packets) till which we
				 need to look for ranges. This position may be included in the
				 last returned range. If direction is forward, 
				 range_end_by_packet is the highest packet number to be
				 included in the ranges.
				 If direction is backward, range_end_by_packet is the lowest
				 packet number to be included in the ranges.
	  @param[in] direction Either forward or backward. 
			     If forward, range_start_by_packet must be smaller than 
				 range_end_by_packet.
				 If backward, range_start_by_packet must be bigger than 
				 range_end_by_packet
	  @param[in] max_num_of_ranges The maximum number of requested ranges.
				 If the maximum number of ranges is returned, they may not 
				 cover all the requested range.
	  
	  @retval    #MSM_RANGE_STATUS_OK If successful, the return status of the
			     callback function should be checked.
	  @retval    #MSM_RANGE_STATUS_INVALID_DIRECTION Invalid direction was given to
				 #MSM_RANGE_RequestRange
	  @retval    #MSM_RANGE_STATUS_NOT_READY when called not in PVR stage.
      @retval    #MSM_RANGE_STATUS_ERROR Otherwise 

      @sa MSM_RANGE_REQUESTED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_RequestRange(
						MSM_RANGE_SESSION_HANDLE    session_handle, 
						uint16_t				    stream_component,
						xint64_t					range_start_by_packet,
						xint64_t					range_end_by_packet,
						MSM_RANGE_DIRECTION		    direction,
						uint16_t					max_num_of_ranges);


/*===========================================================================*/
/**   @brief Prepare the range that includes the given offsets. 

  	  @param[in] session_handle A session handle for the playback session.
      @param[in] pPrepare_ranges_array An array of range handles to prepare
	  {SIZEPARAM(prepare_ranges_array_size) SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
	  @param[in] prepare_ranges_array_size The number of ranges to prepare
	  
	  @retval    #MSM_RANGE_STATUS_OK If successful, the return status of the
				 callback function should be checked.
	  @retval    #MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED The maximum
				 number of ranges has been exceeded.
	  @retval    #MSM_RANGE_STATUS_NOT_READY when called not in PVR stage.
      @retval    #MSM_RANGE_STATUS_ERROR Otherwise  

      @sa MSM_RANGE_PREPARED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_PrepareRange(
									 MSM_RANGE_SESSION_HANDLE    session_handle,
									 const MSM_RANGE_HANDLE		*pPrepare_ranges_array,
									 uint16_t				     prepare_ranges_array_size);

/*===========================================================================*/
/**   @brief Activate the given range
	  
	  @param[in] session_handle A session handle for the playback session.
	  @param[in] pActive_ranges_array All the ranges that should be activated.
	             The ranges are activated in the order of appearance. It should
				 be noted that all the given ranges may not be activated at
				 once. In such a case, the first ranges are activated.
				 {SIZEPARAM(active_ranges_array_size) SIZECONST(2)}
	  @param[in] active_ranges_array_size - the number of activated ranges
	             	
	  @retval    #MSM_RANGE_STATUS_OK If successful, the return status of the
				 callback function should be checked.
      @retval    #MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED The maximum
				 number of ranges has been exceeded.
	  @retval    #MSM_RANGE_STATUS_NOT_READY when called not in PVR stage.
      @retval    #MSM_RANGE_STATUS_ERROR Otherwise

      @sa MSM_RANGE_ACTIVATED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_ActivateRange(
						MSM_RANGE_SESSION_HANDLE    session_handle,
						const MSM_RANGE_HANDLE	   *pActive_ranges_array,
						uint16_t					active_ranges_array_size); 

/*===========================================================================*/
/**   @brief Client informs that it no longer needs the range
			 
	  This function MUST BE CALLED (not optional) for all ranges.
	  Handle is valid until this call. Handle is no longer valid after
	  this call
	  Can be called DURING ANY ASYNC OPERATION. Can be called even before
	  #MSM_RANGE_PREPARED_LISTENER has returned.

	  @param[in] session_handle A session handle for the playback session.
	  @param[in] pRelease_ranges_array An array of range handles to release
	  {SIZEPARAM(release_ranges_array_size) SIZECONST(MSM_RANGE_MAX_NUM_OF_RANGES)}
	  @param[in] release_ranges_array_size The number of ranges to release
	  
	  @retval    #MSM_RANGE_STATUS_OK If successful, the return status of the
				 callback function should be checked.
      @retval    #MSM_RANGE_STATUS_MAX_NUM_OF_RANGES_EXCEEDED The maximum
				 number of ranges has been exceeded.
      @retval    #MSM_RANGE_STATUS_NOT_READY when called not in PVR stage.
      @retval    #MSM_RANGE_STATUS_ERROR Otherwise

      @sa MSM_RANGE_RELEASED_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_ReleaseRange (
						MSM_RANGE_SESSION_HANDLE    session_handle,
						const MSM_RANGE_HANDLE	   *pRelease_ranges_array,
						uint16_t					release_ranges_array_size);

/*===========================================================================*/
/**   @brief Get the activation data for a given stream conponent

	  @param[in] session_handle A session handle for the playback
	  @param[in] stream_component A stream component (elementary stream pid).
	  
	  @retval    #MSM_RANGE_STATUS_OK If successful, the return status of the
				 callback function should be checked.
      @retval    #MSM_RANGE_STATUS_NOT_READY when called not in PVR stage.
      @retval    #MSM_RANGE_STATUS_ERROR Otherwise

      @sa MSM_RANGE_ACTIVATION_DATA_LISTENER
 */
/*===========================================================================*/
SYSTEM_STATUS MSM_RANGE_ActivationData (
						MSM_RANGE_SESSION_HANDLE    session_handle,
						uint16_t					stream_component);



/** @} 
* End of group belonging
*/

#endif /* MSM_RANGE_H_ */
