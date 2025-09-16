/*******************************************************************************
 *
 * Npt_mon.h -- NPT Monitor API include file
 *
 * This file contains all definitions required for access to the NPT Monitor,
 * as specified in its API.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 29-04-04 13:53 $
 *					 $Revision: 13 $
 *
 ******************************************************************************/

#ifndef _INC_NPT_MON_H
#define _INC_NPT_MON_H

#include "xtvtypes.h"


/******************** TYPE DEFINITIONS ****************************************/

/*
  Define a type for a pointer to a platform-specific time code,
  and for a pointer to platform-specific content identification.
 */
typedef void	   *NPT_TIMECODE_PTR;
typedef void	   *NPT_CONTENT_ID_PTR;

/*
  Define a type for a time in milliseconds.
 */
typedef	XI64		NPT_TIME_MSEC;

/*
  Define an NPT Client, receiving services related to a specified contentId on a
  specified XConnection.
 */
typedef XULONG		NPT_CLIENT;

/*
  Define an NPT request handle, used when sending notification to the client in 
  case the event is NPT_EVENT_PLAY_TIMECODE. The request handle is unique per
  notification.
 */
typedef XULONG		NPT_REQ_HANDLE;

#define INVALID_REQUEST_HANDLE (0xFFFFFFFF) /* for requestHandle passed by NPT_FN_NOTIFY */

/*
  Define the events that may be reported in a call to an Event Notification
  Function (see below).
 */
typedef enum
{
	NPT_EVENT_CLIENT_ADDED = 1,
	NPT_EVENT_PLAY_TIMECODE,
	NPT_EVENT_PLAY_SPEED_DIR,
	NPT_EVENT_PLAY_TERMINATED,
	NPT_EVENT_CONTENT_STATUS
} NPT_EVENT;

/*
  Define a NPT Event Notification Function, which is called by the NPT Monitor
  as a result of one of the above events.
  requestHandle applies only to NPT_EVENT_PLAY_TIMECODE event.
 */
typedef void (*NPT_FN_NOTIFY)	(NPT_CLIENT				clientId,
								 NPT_EVENT				eventId,
								 NPT_TIMECODE_PTR		pTimeCode,
								 int					playSpeedDirection,
								 XBOOL					contentActive,
 								 NPT_REQ_HANDLE			requestHandle);

/*
  Define return values from NPT Monitor functions.
 */
enum
{
	NPT_OK = X_OK,
	NPT_FAIL,
	NPT_FAIL_INTERNAL_ERROR,
	NPT_FAIL_INVALID_XCONNECTION,
	NPT_FAIL_INVALID_CLIENT,
	NPT_FAIL_INVALID_CONTENTID,
	NPT_FAIL_INVALID_TIMECODE,
	NPT_FAIL_INVALID_REQ_HANDLE,
	NPT_FAIL_TOOMANY_CLIENTS,
	NPT_FAIL_PASSED_TIMECODE,
	NPT_FAIL_NO_REQUEST,
	NPT_FAIL_REQUEST_PENDING,
	NPT_FAIL_INVALID_CONTENTID_LEN,
	NPT_FAIL_INVALID_TIMECODE_LEN,
	NPT_FAIL_TIMECODE_OUT_OF_RANGE,
	NPT_FAIL_NO_TIMECODE
};

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

XSTATUS NptMonAddClient	(XCONNECTION			connectionHandle,
						 NPT_CONTENT_ID_PTR		pContentId,
						 unsigned int			contentIdLen,
						 unsigned int			timeCodeLen,
						 NPT_FN_NOTIFY			fnNptNotify,
						 NPT_CLIENT			   *pClientId);

XSTATUS NptMonRequestNotification	(NPT_CLIENT				clientId,
									 NPT_TIMECODE_PTR		pTimeCode,
									 NPT_REQ_HANDLE			requestHandle);

XSTATUS NptMonCancelNotification	(NPT_CLIENT				clientId,
									 NPT_REQ_HANDLE			requestHandle);

XSTATUS NptMonSetPosition	(NPT_CLIENT				clientId,
							 NPT_TIMECODE_PTR		pTimeCode,
							 NPT_REQ_HANDLE			requestHandle);

XSTATUS NptMonGetPosition	(NPT_CLIENT				clientId,
							 NPT_TIMECODE_PTR		pTimeCode);

XSTATUS NptMonConvertFromCode	(NPT_CLIENT				clientId,
								 NPT_TIMECODE_PTR		pTimeCode,
								 NPT_TIME_MSEC		   *pTimeMsec);

XSTATUS NptMonConvertToCode	(NPT_CLIENT				clientId,
							 NPT_TIME_MSEC			timeMsec,
							 NPT_TIMECODE_PTR		pTimeCode);

XSTATUS NptMonRemoveClient	(NPT_CLIENT				clientId);

#endif  /* _INC_NPT_MON_H */
