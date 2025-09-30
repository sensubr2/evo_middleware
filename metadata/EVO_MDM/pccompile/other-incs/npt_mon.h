/*===========================================================================*/
/** @mainpage  Npt_mon.h -- NPT Monitor API include file
 *
 * This file contains all definitions required for access to the NPT Monitor,
 * as specified in its API.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 * 
 * @author Eric Goldstein
 *
 * @date 29-04-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#ifndef _INC_NPT_MON_H
#define _INC_NPT_MON_H

#include "xtvtypes.h"


/******************** TYPE DEFINITIONS ****************************************/

/** @brief define a type for a pointer to a platform-specific time code,
  and for a pointer to platform-specific content identification.
 */

typedef void	   *NPT_TIMECODE_PTR;
typedef void	   *NPT_CONTENT_ID_PTR;

/** @brief define a type for a time in milliseconds.
 */
typedef	XI64		NPT_TIME_MSEC;

/** @brief Define an NPT Client, receiving services related to a specified contentId on a
  specified XConnection.
 */
typedef XULONG		NPT_CLIENT;

/** @brief define an NPT request handle, used when sending notification to the client in 
  case the event is NPT_EVENT_PLAY_TIMECODE. The request handle is unique per
  notification.
 */
typedef XULONG		NPT_REQ_HANDLE;

#define INVALID_REQUEST_HANDLE (0xFFFFFFFF) /* for requestHandle passed by NPT_FN_NOTIFY */

/** @brief define the events that may be reported in a call to an Event Notification
  Function (see below).
 */
typedef enum _NPT_EVENT
{
	NPT_EVENT_CLIENT_ADDED = 1,     /*!< @brief */
	NPT_EVENT_PLAY_TIMECODE,		/*!< @brief */
	NPT_EVENT_PLAY_SPEED_DIR,		/*!< @brief */
	NPT_EVENT_PLAY_TERMINATED,		/*!< @brief */
	NPT_EVENT_CONTENT_STATUS		/*!< @brief */
} NPT_EVENT;

/*===========================================================================*/
/** @brief define a NPT Event Notification Function, which is called by the NPT Monitor
 *	as a result of one of the above events.
 *	requestHandle applies only to NPT_EVENT_PLAY_TIMECODE event. {ASYNC}
 *	  
 *     
 *
 *	  @param[in] clientId
 *    @param[in] eventId
 *	  @param[in] pTimeCode   
 *    @param[in] playSpeedDirection
 *	  @param[in] contentActive
 *    @param[in] requestHandle)
 *
 */
/*===========================================================================*/
typedef void (*NPT_FN_NOTIFY)	(NPT_CLIENT				clientId,
								 NPT_EVENT				eventId,
								 NPT_TIMECODE_PTR		pTimeCode,
								 int					playSpeedDirection,
								 XBOOL					contentActive,
 								 NPT_REQ_HANDLE			requestHandle);

/** @defgroup enums Enumerations
 *
 * @{
 */

/** @brief define return values from NPT Monitor functions.
 */
enum
{
	NPT_OK = XSTATUS_OK,						/*!< @brief				 */
	NPT_FAIL,							/*!< @brief				 */
	NPT_FAIL_INTERNAL_ERROR,			/*!< @brief				 */
	NPT_FAIL_INVALID_XCONNECTION,		/*!< @brief				 */
	NPT_FAIL_INVALID_CLIENT,			/*!< @brief				 */
	NPT_FAIL_INVALID_CONTENTID,			/*!< @brief				 */
	NPT_FAIL_INVALID_TIMECODE,			/*!< @brief				 */
	NPT_FAIL_INVALID_REQ_HANDLE,		/*!< @brief				 */
	NPT_FAIL_TOOMANY_CLIENTS,			/*!< @brief				 */	
	NPT_FAIL_PASSED_TIMECODE,			/*!< @brief				 */
	NPT_FAIL_NO_REQUEST,				/*!< @brief				 */
	NPT_FAIL_REQUEST_PENDING,			/*!< @brief				 */
	NPT_FAIL_INVALID_CONTENTID_LEN,		/*!< @brief				 */
	NPT_FAIL_INVALID_TIMECODE_LEN,		/*!< @brief				 */
	NPT_FAIL_TIMECODE_OUT_OF_RANGE,		/*!< @brief				 */
	NPT_FAIL_NO_TIMECODE				/*!< @brief				 */
};

/*
  Define the different frame rates.
*/
typedef enum _NPT_FRAME_RATE
{
	NPT_FRAME_RATE_UNDEF = 1,
	NPT_FRAME_RATE_23_976,
	NPT_FRAME_RATE_24,
	NPT_FRAME_RATE_25,
	NPT_FRAME_RATE_29_97,
	NPT_FRAME_RATE_30,
	NPT_FRAME_RATE_50,
	NPT_FRAME_RATE_59_94,
	NPT_FRAME_RATE_60
}NPT_FRAME_RATE;

/** @} 
    * End of group belonging
    */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief This function adds a client for a set of content currently being played,
 *  returning an event notification.
 *  
 *	 @param[in]  connectionHandle    - Identifies the XConnection of the playback.
 *
 *	 @param[in]  pContentId          - Identifies a set of content within the playback {SIZEPARAM(contentIdLen) SIZECONST(UNDEFINED)}.
 *
 *	 @param[in]  contentIdLen        - Length, in bytes, of the content identifier.
 *
 *	 @param[in]  timeCodeLen         - Length, in bytes, of time codes for the content.
 *
 *   @param[in]  fnNptNotify         - Specifies the notification function for this client.
 *
 *   @param[out] pClientId           - Identifies the client in subsequent calls to the NPT Monitor.
 *
 *   @return NPT_FAIL_INVALID_XCONNECTION   - connectionHandle is not the
 *											XConnection of a current playback.
 *
 *   @return NPT_FAIL_INVALID_CONTENTID     - pContentId is not a valid content for
 *                                          the specified playback.
 *
 *   @return NPT_FAIL_INVALID_CONTENTID_LEN - contentIdLen is not a valid length
 *                                          for a content identifier for the
 *                                          specified playback.
 *
 *   @return NPT_FAIL_INVALID_TIMECODE_LEN  - timeCodeLen is not a valid length for
 *                                          time codes for the specified content.
 *
 *   @return NPT_FAIL_TOOMANY_CLIENTS       - The NPT Monitor already has the
 *                                          maximum number of clients that it can
 *                                          support.
 *
 *   @return Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonAddClient	(XCONNECTION			connectionHandle,
						 NPT_CONTENT_ID_PTR		pContentId,
						 unsigned int			contentIdLen,
						 unsigned int			timeCodeLen,
						 NPT_FN_NOTIFY			fnNptNotify,
						 NPT_CLIENT			   *pClientId);

/*===========================================================================*/
/** @brief This function requests that the NPT Monitor calls the client's
 *  notification function when the content reaches a specified time code.
 *  
 *	 @param[in]  clientId        - Identifies the client making the request.
 *
 *	 @param[in]  pTimeCode       - Specifies the time code at which the notification
 *								 function should be called.
 *
 *	 @param[in]  requestHandle	- unique identifier of the request.
 *
 *   @return NPT_FAIL_INVALID_CLIENT    - clientId is not a current NPT Monitor
 *                                      client.
 *
 *   @return NPT_FAIL_INVALID_TIMECODE  - pTimeCode is not a valid time code value.
 *
 *   @return NPT_FAIL_REQUEST_PENDING   - Another notification request already is
 *                                      pending.
 *
 *   @return NPT_FAIL_PASSED_TIMECODE   - Based on the current playback position
 *                                   and direction, it already has passed the
 *                                   specified time code.
 *
 *   @return Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonRequestNotification	(NPT_CLIENT				clientId,
									 NPT_TIMECODE_PTR		pTimeCode,
									 NPT_REQ_HANDLE			requestHandle);

/*===========================================================================*/
/** @brief This function cancels a previous request that the NPT Monitor
 *  call the client's notification function when the content reaches a specified
 *  time code.
 *  
 *	 @param[in]  clientId        - Identifies the client making the request.
 *
 *	 @param[in]  requestHandle   - unique identifier of the request.
 *
 *   @return NPT_FAIL_INVALID_CLIENT    - clientId is not a current NPT Monitor
 *                                      client.
 *
 *   @return NPT_FAIL_INVALID_REQ_HANDLE - requestHandle is invalid.
 *
 *   @return NPT_FAIL_NO_REQUEST         - No notification request was found for the
 *                                    specified time code.
 *
 *   @return Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonCancelNotification	(NPT_CLIENT				clientId,
									 NPT_REQ_HANDLE			requestHandle);

/*===========================================================================*/
/** @brief This function requests that playback skip to a specified point, and
 *  that the NPT Monitor call the client's notification function when it reaches
 *  there.
 *  
 *	 @param[in]  clientId    - Identifies the client making the request.
 *
 *	 @param[in]  pTimeCode   - Specifies the time code of the point to skip to.
 *
 *	 @param[in]  requestHandle	- unique identifier of the request
 *
 *   @return NPT_FAIL_INVALID_CLIENT         - clientId is not a current NPT Monitor
 *                                           client.
 *
 *   @return NPT_FAIL_INVALID_TIMECODE       - pTimeCode is not a valid time code
 *                                           value.
 *
 *   @return NPT_FAIL_TIMECODE_OUT_OF_RANGE  - pTimeCode is not a position within
 *                                           the content being played.
 *
 *   @return NPT_FAIL_REQUEST_PENDING        - Another notification request already
 *                                           is pending.
 *
 *   @return Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonSetPosition	(NPT_CLIENT				clientId,
							 NPT_TIMECODE_PTR		pTimeCode,
							 NPT_REQ_HANDLE			requestHandle);

/*===========================================================================*/
/** @brief This function requests the time code at the current point of playback.
 *  
 *	 @param[in]   clientId    - Identifies the client making the request.
 *
 *	 @param[out]  pTimeCode   - The time code at the current playback position, if XSTATUS_OK
 *                            returned.
 *
 *   @return NPT_FAIL_INVALID_CLIENT         - clientId is not a current NPT Monitor
 *                                           client.
 *
 *   @return NPT_FAIL_NO_TIMECODE        - No time code is defined at clientId's
 *                                    current position.
 *
 *   @return Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonGetPosition	(NPT_CLIENT				clientId,
							 NPT_TIMECODE_PTR		pTimeCode);

/*===========================================================================*/
/** @brief This function validates the given timecode
 *
 *   @param[in] clientId		- Identifies the client making the request.
 *   @param[in] pTimeCode		- Specifies the time code to be validated.
 *
 *   @return  XSTATUS_OK									- timecode is OK
 *   @return  NPT_FAIL_INVALID_CLIENT				- clientId is not a current NPT Monitor
 *													client.
 *   @return  NPT_FAIL_INVALID_TIMECODE				- pTimeCode is not a valid time code
 *													value.
 *   @return  NPT_FAIL_TIMECODE_OUT_OF_RANGE		- pTimeCode is not a position within
 *													the content being played.
 *   @return										META_FAIL_INVALID_TIME if the time code is not valid
 *													Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonValidateCode (NPT_CLIENT           clientId,
                            NPT_TIMECODE_PTR     pTimeCode,
							NPT_FRAME_RATE       frameRate);

/*===========================================================================*/
/** @brief This function converts the time code to a time offset within the
 *  playback.
 *  
 *	 @param[in]   clientId    - Identifies the client making the request.
 *
 *	 @param[in]   pTimeCode   - Specifies the time code to convert.
 *
 *	 @param[out]  pTimeMsec   - The time, within the playback, at the time code's
 *                            position.
 *
 *   @return NPT_FAIL_INVALID_CLIENT         - clientId is not a current NPT Monitor
 *                                           client.
 *
 *   @return NPT_FAIL_INVALID_TIMECODE       - pTimeCode is not a valid time code
 *                                           value.
 *
 *   @return NPT_FAIL_TIMECODE_OUT_OF_RANGE  - pTimeCode is not a position within
 *                                           the content being played.
 *
 *   @return Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonConvertFromCode	(NPT_CLIENT				clientId,
								 NPT_TIMECODE_PTR		pTimeCode,
								 NPT_TIME_MSEC		   *pTimeMsec);

/*===========================================================================*/
/** @brief This function converts a time offset within the playback to a time
 *  code.
 *  
 *	 @param[in]   clientId    - Identifies the client making the request.
 *
 *	 @param[in]   timeMsec    - Specifies the time to convert.
 *
 *	 @param[out]  pTimeCode   - The time code at the specified time in the playback.
 *
 *   @return NPT_FAIL_INVALID_CLIENT         - clientId is not a current NPT Monitor
 *                                           client.
 *
 *   @return NPT_FAIL_NO_TIMECODE             - No time code is defined at the specified
 *                                            position.
 *
 *   @return Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonConvertToCode	(NPT_CLIENT				clientId,
							 NPT_TIME_MSEC			timeMsec,
							 NPT_TIMECODE_PTR		pTimeCode);

/*===========================================================================*/
/** @brief This function removes a client for a set of content currently being
 *  played, canceling any outstanding requests for notification.
 *  
 *	 @param[in]   clientId    - Identifies the client being removed.
 *
 *   @return NPT_FAIL_INVALID_CLIENT         - clientId is not a current NPT Monitor
 *                                           client.
 *
 *   @return Other failure status
 *
 */
/*===========================================================================*/
XSTATUS NptMonRemoveClient	(NPT_CLIENT				clientId);


/** @} 
    * End of group belonging
    */

#endif  /* _INC_NPT_MON_H */
