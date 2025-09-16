#ifndef __URCM_H__
#define __URCM_H__

/*! @file urcm.h
 *  @brief  API header file for URCM component.
 *
 *  It provides all the conflict related exposed data structures and interfaces from URCM.
 */


#ifdef __cplusplus
extern "C" {
#endif

/*! Include file*/

#include "type.h"

#include "nvcfg_project.h"

/*! Definitions*/

typedef void* URCM_USER_TAG;	      /*!< user tag to differentiate asynchronous callbacks*/

typedef USHORT URCM_RESOLVER_ID;  /*!< id of the registered resolver*/

#define URCM_ILLEGAL_RESOLVER_ID 0xFFFF /*Illegal resolver id*/

#define URCM_TARGET_IDENTIFIER_MAX_LEN	64		/*Maximum length of target identifier*/

#define	URCM_MAX_ITEMS_PER_SET	(2 * EPGE_NV_NUM_ALLOWED_BOOKINGS)			/*Maximum items per a set*/

#define	URCM_MAX_SUGGESTION_SETS  3			/*Maximum number of sets*/

/*!
 *  @ingroup urcm_enumerations
 *  @{
 */

/*!
 *  @brief  This enumerates the various API status supported by URCM.
 */

typedef enum URCM_STATUS_
{
    URCM_STATUS_OK = 0,                                  /*!< Operation was successful. */
    URCM_STATUS_ERROR = 1,                               /*!< There was an unknown error occurred while executing the request. */
    URCM_STATUS_INVALID_PARAMETER = 2,                   /*!< One of the parameter is not valid for the request. */
    URCM_STATUS_NOT_INITIALIZED =3,						 /*!< URCM module is not yet initialized*/
    URCM_STATUS_RESOLVER_FULL = 4,						 /*!< No space for new resolver*/
	URCM_STATUS_REQUEST_FULL = 5,						 /*!< No space for new request*/
    URCM_STATUS_ALREADY_INITIALIZED =6,					 /*!< URCM module is already initialized*/
    URCM_STATUS_TASK_CREATE_FAIL = 7,					 /*!< URCM task creation failed*/
    URCM_STATUS_SEM_ERROR = 8,					 		 /*!< URCM semaphore error*/
    URCM_STATUS_MSGQ_ERROR = 9,					 		 /*!< URCM message queue error*/
    URCM_STATUS_TARGET_NOT_RESPOND = 10,				 /*!<  Target is not responding*/
    URCM_STATUS_NOT_SUPPORTED = 11,						 /*!< Not supported in URCM*/
    URCM_STATUS_WAIT_RESPONSE = 12,						 /*!< Wait for response(Asynch target)*/
    URCM_STATUS_NO_SYNCH_RESPONSE = 13,					 /*!< Synchronous response not possible*/
    URCM_STATUS_METADATA_NOT_AVAILABLE = 14,             /*!< Metadata Information not available from internface*/

} URCM_STATUS;

/*!
 *  @brief  This enumerates the various request types
 *          supported by URCM
 */
typedef enum URCM_REQUEST_TYPE_
{
    URCM_REQUEST_TYPE_START     			= 0, /*!< Is used as lower limit to check request validity.*/

    URCM_REQUEST_TYPE_LIVE    				= 1, /*!< Live change*/
    URCM_REQUEST_TYPE_RECORD    			= 2, /*!< Book for recording */
    URCM_REQUEST_TYPE_REMIND    			= 3, /*!< Book for remind */
    URCM_REQUEST_TYPE_TBR    				= 4, /*!< Book for time based recording*/
    URCM_REQUEST_TYPE_PDL  					= 5, /*!< Book for download */
    URCM_REQUEST_TYPE_TRANSCODE 			= 6, /*!< Book for transcoding */
    URCM_REQUEST_TYPE_QUOTA_TRANSFER		= 7, /*!< Transfer to other quota */
	URCM_REQUEST_TYPE_LIVE_STREAM			= 8, /*!< Live stream*/

    URCM_REQUEST_TYPE_END            			 /*!< Is used as upper limit to check request validity. */
} URCM_REQUEST_TYPE;

/*!
 *  @brief  This enumerates the various conflict resolution status supported by URCM.
 */

typedef enum URCM_CONFLICT_STATUS_
{
    URCM_CONFLICT_STATUS_START = 0,                  /*!< Is used for lower limit.*/

    URCM_CONFLICT_STATUS_RESOLVED = 1,               /*!< Conflict is resolved */
    URCM_CONFLICT_STATUS_ALREADY_RESOLVED = 2,       /*!< Conflict was already resolved */
    URCM_CONFLICT_STATUS_NOT_RESOLVED = 3,           /*!< Conflict is not resolved, conflict still exists */

    URCM_CONFLICT_STATUS_END	                     /*!< Is used for upper limit check.*/
} URCM_CONFLICT_STATUS;

/*!
 *  @brief  This enumerates the various notification types supported by URCM.
 */

typedef enum URCM_CONFLICT_MASK_
{
    URCM_CONFLICT_MASK_START             			 = 0x0,   /*!< Is used for lower limit.*/

    URCM_CONFLICT_MASK_TUNER_IMMEDIATE   			 = 0x1,   /*!< Tuner immediate conflict */
    URCM_CONFLICT_MASK_TUNER_PREDICTED     			 = 0x2,   /*!< Tuner predicted conflict */
    URCM_CONFLICT_MASK_DISK_IMMEDIATE   		 	 = 0x4,   /*!< Disk immediate conflict */
    URCM_CONFLICT_MASK_DISK_PREDICTED      			 = 0x8,   /*!< Disk predicted conflict */
    URCM_CONFLICT_MASK_DECODER_IMMEDIATE 			 = 0x10,  /*!< Decoder immediate conflict */
    URCM_CONFLICT_MASK_DECODER_PREDICTED    	     = 0x20,  /*!< Decoder predicted conflict */
    URCM_CONFLICT_MASK_TUNER_PREDICTED_START_TIME    = 0x40,  /*!< Tuner predicted start time conflict(only for reminder)  */
    URCM_CONFLICT_MASK_DISK_SAVE				     = 0x80,  /*!< Disk save conflict  */

    URCM_CONFLICT_MASK_END               			 = 0xFFFF /*!< Is used for upper limit check.*/
} URCM_CONFLICT_MASK;


/*!
 *  @brief  This enumerates the various conflict notification supported by URCM.
 */

typedef enum URCM_CONFLICT_NOTIFICATION_
{
    URCM_CONFLICT_NOTIFICATION_START = 0,                  /*!< Is used for lower limit.*/

    URCM_CONFLICT_NOTIFICATION_OPENED = 1,   			   /*!< New conflict is opened. */
    URCM_CONFLICT_NOTIFICATION_RESOLVED = 2,               /*!< Conflict is resolved */
    URCM_CONFLICT_NOTIFICATION_UPDATED = 3,       		   /*!< Conflict is updated */

    URCM_CONFLICT_NOTIFICATION_END	                       /*!< Is used for upper limit check.*/
} URCM_CONFLICT_NOTIFICATION;


/*!
 *	@brief	This enumerates the various target types
 *			supported by URCM
 */

typedef enum URCM_TARGET_TYPE_
{
    URCM_TARGET_TYPE_START           = 0, /*!< Is used as lower limit to check request validity.*/

    URCM_TARGET_TYPE_ANY             = 1, /*!< Any target allows PPM to choose the target automatically */
    URCM_TARGET_TYPE_LOCAL_PVR       = 2, /*!< Local PVR */
    URCM_TARGET_TYPE_NPVR            = 3, /*!< Network PVR */
    URCM_TARGET_TYPE_HOMENETWORK_PVR = 4, /*!< MRDVR Server [Home Network PVR] */

    URCM_TARGET_TYPE_END				  /*!< Is used as upper limit to check request validity. */
} URCM_TARGET_TYPE;

/*!
 *  @brief  This enumerates the various conflict item types
 *          provided by URCM in conflict items (used in legacy UI)
 */

typedef enum URCM_CONFLICT_ITEM_TYPE_
{
    URCM_CONFLICT_ITEM_TYPE_START         		 = 0, /*!< Is used as lower limit to check request validity.*/

    URCM_CONFLICT_ITEM_TYPE_INITIATING    		 = 1, /*!< Initiator item */
    URCM_CONFLICT_ITEM_TYPE_MONITORING   		 = 2, /*!< Monitoring item */
	URCM_CONFLICT_ITEM_TYPE_MONITORING_DEPENDENT = 3, /*!< Monitoring dependent item */
    URCM_CONFLICT_ITEM_TYPE_AFFECTING    		 = 4, /*!< Conflict affecting item */

    URCM_CONFLICT_ITEM_TYPE_END               		  /*!< Is used as upper limit to check request validity. */
} URCM_CONFLICT_ITEM_TYPE;


/*!
 *  @brief  This enumerates the various conflict set types
 *          provided by URCM in conflict sets
 */

typedef enum URCM_CONFLICT_SET_TYPE_
{
    URCM_CONFLICT_SET_TYPE_START         = 0, /*!< Is used as lower limit to check request validity.*/

    URCM_CONFLICT_SET_TYPE_INITIATING    = 1, /*!< Set of initiator items */
    URCM_CONFLICT_SET_TYPE_SUFFICIENT    = 2, /*!< Set of sufficient items to resolve conflict */

    URCM_CONFLICT_SET_TYPE_END                /*!< Is used as upper limit to check request validity. */
} URCM_CONFLICT_SET_TYPE;


/*! @} */


/*!
 *  @ingroup urcm_strutures
 *  @{
 */


/*!
 *  @brief  URCM booking target structure
 */

typedef struct URCM_TARGET_
{
    URCM_TARGET_TYPE 	target_type;  		   /*!< Target type */
    UBYTE 			   *target_identifier;     /*!< Target used to specify in which device the operation to be done */
	USHORT		 	    target_identifier_len; /*!< Target identifier length*/

}URCM_TARGET;

/*!
 *  @brief  URCM time based recording info structure
 */
typedef struct URCM_TBR_INFO_
{
	ULONG		  start_time;				/*!< Start time*/
	ULONG		  duration;				    /*!< Duration*/

}URCM_TBR_INFO;

/*!
 *  @brief  URCM conflict initiator structure
 */

typedef struct URCM_CONFLICT_INITIATOR_
{
	URCM_REQUEST_TYPE	request_type;		    /*!< type of the request (live change/record book)*/
	UBYTE		 	   *content_identifier;     /*!< Content identifier of initiator*/
	USHORT		  		content_identifier_len;	/*!< Content identifier length*/
	URCM_TARGET  	   *target;					/*!< Target on which booking to be done*/

	union
	{
		URCM_TBR_INFO  tbr_info;	  /*!<  TBR request info*/
		USHORT		   context_id;    /*!<  Context info*/
		ULONG		   quota_id;	  /*!<  Quota id to transfer*/
		ULONG		   exp_size;	  /*!<  Expected size of PDL item*/
	}request_info;

} URCM_CONFLICT_INITIATOR;

/*!
 *  @brief  conflict status of a target.
 */

typedef struct URCM_TARGET_CONFLICT_STATUS_
{
	URCM_TARGET  	 *target;			   /*< Target */
	URCM_STATUS		 target_status;		   /*< Status of target*/
	ULONG			 conflict_mask;		   /*< Mask of the conflicts found on target*/

}URCM_TARGET_CONFLICT_STATUS;

/*!
 *  @brief  URCM callback response structure.
 */

typedef struct URCM_RESPONSE_
{
	URCM_STATUS		 req_status;		   /*< Status of request*/
	URCM_USER_TAG    user_tag;		   	   /*< User tag to differentiate asynchronous callbacks*/

}URCM_RESPONSE;

/*!
 *  @brief  Conflicted item info which will have content identifier and type.
 */

typedef struct URCM_CONFLICTED_ITEM_
{
    UBYTE		 			*content_identifier;        /*!< Content identifier */
	USHORT					 content_identifier_len;	/*!< Content identifier length*/
	URCM_REQUEST_TYPE		 item_type;		       		/*!< type of the item(live/record)*/
	URCM_CONFLICT_ITEM_TYPE  conflicting_type;          /*!< type of conflicting (used in legacy UI)*/

}URCM_CONFLICTED_ITEM;

/*!
 *  @brief  Conflicted item list which will be having multiple conflicting items.
 */

typedef struct URCM_CONFLICTED_SET_
{
    URCM_CONFLICTED_ITEM 	 *conflict_items;      /*!< Array of conflicting items */
    USHORT 					  no_of_items;  	   /*!< Number of items */
	URCM_CONFLICT_SET_TYPE	  type;				   /*!< Type of the set*/
	URCM_TARGET  			 *target;			   /*!< Target on which suggestion  is found*/
}URCM_CONFLICTED_SET;

/*! @} */


/*!
 *  @ingroup URCM_Callbacks
 *  @{
 */

/*!
 * URCM_IMM_CONFLICT_NOTIFY_LISTENER
 * @brief  Callback function to notify the immediate conflict notifications like opened/resolved.
 *  Immediate conflict resolver has to register this function with URCM.
 *
 * @param[in] initiator - conflict initiator.
 * @param[in] conflict_mask -  conflict types (More than one conflict is not supported as of now)
 * @param[in] conflict_notification - type of conflict notification
 */
typedef URCM_STATUS (*URCM_IMM_CONFLICT_NOTIFY_LISTENER)(
													URCM_CONFLICT_INITIATOR    *initiator,
													ULONG		    			conflict_mask,
													URCM_CONFLICT_NOTIFICATION  conflict_notification );




/*!
 * URCM_CHECK_CONFLICT_CALLBACK
 * @brief Callback function to notify URCM client about conflict status on given target.
 *  Booking client which calls URCM_CheckConflict() has to pass this callback as parameter.
 *  Callback will return the conflict status of all targets if the target type in URCM_CheckConflict() request is "ANY" or "HOME_NETWORK".
 *
 * @param[in] response - URCM response of request.
 * @param[in] targets - array of targets with conflict status of them.
 * @param[in] no_of_targets - number of targets
 */
typedef URCM_STATUS (*URCM_CHECK_CONFLICT_CALLBACK)(
									                URCM_RESPONSE               *response,
													URCM_TARGET_CONFLICT_STATUS *targets,
													USHORT					     no_of_targets	   );





/*!
 * URCM_CONFLICT_SETS_CALLBACK
 * @brief  Callback function to return the sets of suggestions to resolve conflict.
 *  Conflict resolver which calls URCM_GetConflictSets() has to pass this callback as parameter.
 *
 * @param[in] response - URCM response of request.
 * @param[in] conflict_sets - set of suggestions to resolve conflict.
 * @param[in] no_of_sets - number of sets.
 */
typedef URCM_STATUS (*URCM_CONFLICT_SETS_CALLBACK)(
													URCM_RESPONSE             *response,
													URCM_CONFLICTED_SET       *conflict_sets,
													USHORT					   no_of_sets      );



/*!
 * URCM_CONFLICT_ITEMS_CALLBACK (used in legacy UI)
 * @brief  Callback function to return the conflicting items.
 *  Conflict resolver which calls URCM_GetConflictItems() has to pass this callback as parameter.
 *
 * @param[in] response - URCM response of request.
 * @param[in] conflict_items - conflicting items.
 * @param[in] no_of_items - number of items.
 */
typedef URCM_STATUS (*URCM_CONFLICT_ITEMS_CALLBACK)(
													URCM_RESPONSE             *response,
													URCM_CONFLICTED_ITEM      *conflict_items,
													USHORT					   no_of_items      );




/*!
 * URCM_RESOLVE_CONFLICT_CALLBACK
 * @brief  Callback function to notify resolver about the status of URCM_ResolveConflict().
 *  Conflict resolver which calls URCM_ResolveConflict() has to pass this callback as parameter.
 *
 * @param[in] response - URCM response of request.
 * @param[in] conflict_status - conflict status.
 */
typedef URCM_STATUS (*URCM_RESOLVE_CONFLICT_CALLBACK)(
													URCM_RESPONSE             *response,
													URCM_CONFLICT_STATUS       conflict_status  );


/*! @} */


/*!
 *  @ingroup urcm_interface
 *  @{
 */

/******************************************************************************
 *	Function Name : URCM_Init
 *****************************************************************************/
/*!
 * URCM_Init
 *
 * @brief
 * Initializes the URCM module.
 *
 *
 * @retval URCM_STATUS#URCM_STATUS_OK	  success
 * @retval URCM_STATUS#URCM_STATUS_ERROR  unknown error
 * @retval URCM_STATUS#URCM_STATUS_ALREADY_INITIALIZED URCM already initialized
 */
URCM_STATUS URCM_Init (void);


/******************************************************************************
 *	Function Name : URCM_Term
 *****************************************************************************/
/*!
 * URCM_Term
 *
 * @brief
 * Terminates the URCM module.
 *
 *
 * @retval URCM_STATUS#URCM_STATUS_OK	  success
 * @retval URCM_STATUS#URCM_STATUS_ERROR  unknown error
 * @retval URCM_STATUS#URCM_STATUS_NOT_INITIALIZED URCM not initialized
 */
URCM_STATUS URCM_Term (void);


/******************************************************************************
 *  Function Name : URCM_RegisterImmConflictListener
 *****************************************************************************/
/*!
 * URCM_RegisterImmConflictListener
 *
 * @brief
 * Registers immediate conflict notification listener with URCM.
 *
 * @param[in/out] resolver_id - id of the resolver.
 * @param[in] notify_mask - mask of interested conflict types.
 * @param[in] notification_listener - callback to notify the immediate conflict notifications like opened/resolved.
 *
 * @retval URCM_STATUS#URCM_STATUS_OK     success
 * @retval URCM_STATUS#URCM_STATUS_ERROR  unknown error
 * @retval URCM_STATUS#URCM_STATUS_INVALID_PARAMETER invalid input passed
 */
URCM_STATUS URCM_RegisterImmConflictListener(
                        URCM_RESOLVER_ID  						   *resolver_id,
                        ULONG										notify_mask,
                        URCM_IMM_CONFLICT_NOTIFY_LISTENER           notification_listener );




/******************************************************************************
 *  Function Name : URCM_CheckConflict
 *****************************************************************************/
/*!
 * URCM_CheckConflict
 *
 * @brief
 * Checks whether a conflict arises on booking of requested item on the requested target.
 * If target is any , it will return the conflict status of all targets.
 *
 * @param[in] initiator - details of the booking request that required for conflict check.
 * @param[in] callback - callback to inform status asynchronously.
 * @param[in] user_tag - user tag to differentiate asynchronous callbacks.
 *
 * @retval URCM_STATUS#URCM_STATUS_OK     success
 * @retval URCM_STATUS#URCM_STATUS_ERROR  unknown error
 * @retval URCM_STATUS#URCM_STATUS_INVALID_PARAMETER invalid input passed
 */
URCM_STATUS URCM_CheckConflict(
											URCM_CONFLICT_INITIATOR      *initiator,
											URCM_CHECK_CONFLICT_CALLBACK  callback,
											URCM_USER_TAG                 user_tag      );


/******************************************************************************
 *  Function Name : URCM_CheckConflictSynch
 *****************************************************************************/
/*!
 * URCM_CheckConflictSynch
 *
 * @brief
 * Checks whether a conflict arises on booking of requested item on the requested target but the result is returned synchronously.
 * It is supported only for target on which result can be found synchronously.
 *
 * @param[in] initiator - details of the booking request that required for conflict check.
 * @param[out] targets - array of targets with conflict status of them.
 * @param[out] no_of_targets - number of targets
 *
 * @retval URCM_STATUS#URCM_STATUS_OK     success
 * @retval URCM_STATUS#URCM_STATUS_ERROR  unknown error
 * @retval URCM_STATUS#URCM_STATUS_INVALID_PARAMETER invalid input passed
 */
URCM_STATUS URCM_CheckConflictSynch(
													URCM_CONFLICT_INITIATOR      *initiator,
													URCM_TARGET_CONFLICT_STATUS  *targets,
													USHORT						 *no_of_targets	   );



/******************************************************************************
 *  Function Name : URCM_GetConflictSets
 *****************************************************************************/
/*!
 * URCM_GetConflictSets
 *
 * @brief
 * Gets the sets of suggestions to resolve the conflict.
 *
 * @param[in] initiator - details of the initiator.
 * @param[in] conflict_mask -  mask of the conflicts (More than one conflict is not supported as of now)
 * @param[in] callback - callback to return sets asynchronously.
 * @param[in] user_tag - user tag to differentiate asynchronous callbacks.
 *
 * @retval URCM_STATUS#URCM_STATUS_OK     success
 * @retval URCM_STATUS#URCM_STATUS_ERROR  unknown error
 * @retval URCM_STATUS#URCM_STATUS_INVALID_PARAMETER invalid input passed
 */
URCM_STATUS URCM_GetConflictSets(
												URCM_CONFLICT_INITIATOR      *initiator,
												ULONG		      			  conflict_mask,
												URCM_CONFLICT_SETS_CALLBACK   callback,
												URCM_USER_TAG                 user_tag       );



/******************************************************************************
 *  Function Name : URCM_GetConflictItems
 *****************************************************************************/
/*!
 * URCM_GetConflictItems  (used in legacy UI)
 *
 * @brief
 * Gets the conflicting items.
 *
 * @param[in] initiator - details of the initiator. (More than one target is not supported)
 * @param[in] conflict_mask -  mask of the conflicts (More than one conflict is not supported as of now)
 * @param[in] callback - callback to return items asynchronously.
 * @param[in] user_tag - user tag to differentiate asynchronous callbacks.
 *
 * @retval URCM_STATUS#URCM_STATUS_OK     success
 * @retval URCM_STATUS#URCM_STATUS_ERROR  unknown error
 * @retval URCM_STATUS#URCM_STATUS_INVALID_PARAMETER invalid input passed
 */
URCM_STATUS URCM_GetConflictItems(
												URCM_CONFLICT_INITIATOR      *initiator,
												ULONG		      			  conflict_mask,
												URCM_CONFLICT_ITEMS_CALLBACK  callback,
												URCM_USER_TAG                 user_tag       );




/******************************************************************************
 *  Function Name : URCM_ResolveConflict
 *****************************************************************************/
/*!
 * URCM_ResolveConflict
 *
 * @brief
 * Checks whether conflict is already resolved. if not, tests whether canceling the selected items resolves the conflict.
 * if is_commit is TRUE, then cancels the selected items.
 *
 * @param[in] initiator - conflict initiator.
 * @param[in] conflict_mask -  mask of the conflicts (More than one conflict is not supported as of now)
 * @param[in] sel_conflict_set - selected set of conflicting items to cancel.
 * @param[in] is_commit - whether to commit or test.
 * @param[in] callback - callback to inform status asynchronously.
 * @param[in] user_tag - user tag to differentiate asynchronous callbacks.
 *
 * @retval URCM_STATUS#URCM_STATUS_OK     success
 * @retval URCM_STATUS#URCM_STATUS_ERROR  unknown error
 * @retval URCM_STATUS#URCM_STATUS_INVALID_PARAMETER invalid input passed
 */
URCM_STATUS URCM_ResolveConflict(
											URCM_CONFLICT_INITIATOR       *initiator,
											ULONG						   conflict_mask,
											URCM_CONFLICTED_SET	  	      *sel_conflict_set,
											BOOLEAN						   is_commit,
											URCM_RESOLVE_CONFLICT_CALLBACK callback,
											URCM_USER_TAG				   user_tag			  );




/******************************************************************************
 *  Function Name : URCM_GetXClientID
 *****************************************************************************/
/*!
 * URCM_GetXClientID
 *
 * @brief
 * Gets the RCM Client ID .
 *
 * @retval RCM Client ID
 */
ULONG URCM_GetXClientID(void);
/*! @} */


#ifdef __cplusplus
}
#endif

#endif /* !__URCM_H__ */

