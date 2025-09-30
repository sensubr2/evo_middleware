
#ifndef _CTM_LISTENER_H_
#define _CTM_LISTENER_H_


/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose:

	Terms:

	STREAM : A stream file, as encapsulated in an NFF file, that can be
	imported to the XTV system.

	TRANSFER : The process of importing stream into the XTV.
	Notifications regarding the transfer progress are provided through a listener
	mechanism. Such notifications are referred to in this file as 'progress reports'.

	This file defines an interface for registering CTM state and progress listeners,
	the data which listeners are required to provide when registering

\*****************************************************************************/


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"
#include "xi64api.h"
#include "ctm_common.h"
#include "ip_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/** @brief Handle that identifies a notification parameter bag */
typedef XULONG CTM_LISTENER_NOTIFY_PARAMS_HANDLE;
/** @brief Illegal notification parameter bag handle */
#define CTM_LISTENER_NOTIFY_PARAMS_HANDLE_ILLEGAL	(0xFFFFFFFF)

/** @brief Handle to a listener configuration parameters bag */
typedef XULONG CTM_LISTENER_REQUEST_PARAMS_HANDLE;
/** @brief Illegal listener configuration parameters bag handle */
#define CTM_LISTENER_REQUEST_PARAMS_HANDLE_ILLEGAL			(0xFFFFFFFF)

/** @brief Handle to a listener */
typedef XULONG CTM_LISTENER_HANDLE;
/** @brief Illegal handle to a listener */
#define CTM_LISTENER_HANDLE_ILLEGAL			(0xFFFFFFFF)

/* Shrink type name for labrat. */
#define CTM_LISTENER_PROGRESS_NOTIFY_EVENT CTM_PROGRESS_EVENT

/** @brief Stream transfer progress notification events.
Progress notifications are sent according to user defined time granularity
or user defined granularity of amount of stream transferred.
@see #CTM_LISTENER_PROGRESS_NOTIFY */
typedef enum _CTM_PROGRESS_EVENT {
	E_CTM_LISTENER_PROGRESS_NOTIFY_EV_UNDEF = 0,

	/** @brief A progress report notification */
	E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT,

	/** @brief Transfer had stopped and no further reports are expected.
	Progress data within CTM_LISTENER_NOTIFY_PARAMS_HANDLE is not available in this notification.*/
	E_CTM_LISTENER_PROGRESS_NOTIFY_EV_STOPPED,

	E_CTM_LISTENER_PROGRESS_NOTIFY_EV_LAST
} CTM_PROGRESS_EVENT;

/** @brief CTM Progress Listener provides transfer progress reports, issued by user defined
data and time granularity, see also CTM_LISTENER_AttachListener().
The progress listener is given a unique progress notification handle which
can be used for querying information regarding the report. Any information should
be queried within the context of the callback. The hanlde will not be valid once the
callback exits. {ASYNC}

@param[in] transfer The transfer handle which the notification is about.
@param[in] event The type of notification.
@param[in] handle Progress notification handle for querying extra information regarding the report.
*/
typedef void(*CTM_LISTENER_PROGRESS_NOTIFY)(CTM_TRANSFER_HANDLE transfer, CTM_PROGRESS_EVENT event,
											CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle);


/** @brief Asynchronous CTM errors.
Detailed CTM error statuses, returned when CTM notifies its listener
with a E_CTM_TRANSFER_EV_ERROR notification.
Exact values will be defined in the future. */
typedef XSTATUS CTM_TRANSFER_ERROR;


/*! @brief  Possible extended info types for a notification. */
typedef enum _CTM_NFY_EXT_INFO_TYPE 
{
	E_CTM_LISTENER_NFY_INFO_UNDEF = 0,	/*!< @brief undef value */

	E_CTM_LISTENER_NFY_URL_REDIRECTION,	/*!< @brief URL for redirection */
	
	E_CTM_LISTENER_NFY_INFO_LAST		/*!< @brief Last value (don't use it) */
} CTM_NFY_EXT_INFO_TYPE;

/*! @brief  Possible values for the different extended info types. 
See also #CTM_NFY_EXT_INFO_TYPE. */
typedef union _CTM_NFY_EXT_INFO_VAL
{
	char	pUrlRedirection[IP_DEFS_MAX_HTTP_URL_LEN];	/*!< @brief URL for redirection, as a null terminated string */
} CTM_NFY_EXT_INFO_VAL;

/** @brief Content transfer notification events (stream and metadata).
Events describe changes in the transfer state, e.g. transfer has completed.
@see #CTM_TRANSFER_LISTENER_NOTIFY */
typedef enum _CTM_TRANSFER_EVENT {
	E_CTM_TRANSFER_EV_UNDEF = 0,

	/** @brief Notification informing the user that a requested transfer has started. */
	E_CTM_TRANSFER_EV_STARTED,

	/** @brief Notification informing the user that previous call
	to stop the content transfer has completed, and that the transfer
	has stopped, see also CTM_SessionTransferStop() */
	E_CTM_TRANSFER_EV_STOPPED,

	/** @brief Content transfer has completed successfully */
	E_CTM_TRANSFER_EV_COMPLETE,

	/** @brief An error occurred during the content transfer */
	E_CTM_TRANSFER_EV_ERROR,

	E_CTM_TRANSFER_EV_LAST
} CTM_TRANSFER_EVENT;

/**
@brief CTM Transfer Listener is an interface to be realized by CTM clients that want to receive
notifications on changes on the state of data transfer.
The CTM_LISTENER_STATE_NOTIFY is a callback provides information on the transfer status.
Transfer notifications are sent for metadata and content transfers.
The state listener is given a unique notification handle which
can be used for querying information regarding the notification. Any information should
be queried within the context of the callback. The hanlde will not be valid once the
callback exits.{ASYNC}

@param[in]	session			Session for which there was a change.
@param[in]	transfer		Handle to the content transfer context for which the
			notification is sent, to identify parallel transfers.
@param[in]	tranfer_type	Type of transfer
@param[in]	event			Code of the transfer event that triggered current notification
@param[in]	params	Additional information.
*/
typedef void(*CTM_LISTENER_STATE_NOTIFY)(CTM_SESSION_HANDLE session,
										CTM_TRANSFER_HANDLE transfer, CTM_CONTENT_TYPE tranfer_type, CTM_TRANSFER_EVENT event,
										CTM_LISTENER_NOTIFY_PARAMS_HANDLE params);

/** @brief invalid value for #CTM_LISTENER_STATE_NOTIFY */
#define CTM_LISTENER_STATE_NOTIFY_NULL ((CTM_LISTENER_STATE_NOTIFY)0)

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**
	@brief Register a progress listener.

	Progress listeners can only be registered for content transfers.

	@param[in] transfer Handle for the tranfer for which progress reports are requeste.
	@param[in] progress_listener Progress listener to add.
	@param[in] bag Parameter bag for configuring the listener
	@param[out] pListener_handle Unique handle to identify the listener.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_CANT_ALLOCATE Listener could not be added
	@return Other XSTATUS values if an error occurred.

	@pre Caller has set required values in the parameter bag.

	Optional parameters:
		CTM_LISTENER_RequestParamsSetByteThreshold()
		CTM_LISTENER_RequestParamsSetMaxDuration()
		CTM_LISTENER_RequestParamsSetMinDuration()
		CTM_LISTENER_RequestParamsSetUserData()

		At least one of CTM_LISTENER_RequestParamsSetByteThreshold(), CTM_LISTENER_RequestParamsSetMaxDuration() must
		be set.
*/

XSTATUS CTM_LISTENER_AttachProgressListener(CTM_TRANSFER_HANDLE transfer,
											CTM_LISTENER_PROGRESS_NOTIFY progress_listener,
											CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											CTM_LISTENER_HANDLE *pListener_handle);
										

/*===========================================================================*/
/*===========================================================================*/
/**
	@brief Register a state listener.

	@param[in] session Session for which the state listener is requested.
	@param[in] state_listener State listener to add.
	@param[in] bag Parameter bag for configuring the listener
	@param[out] pListener_handle Unique handle to identify the listener.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_CANT_ALLOCATE Listener could not be added
	@return Other XSTATUS values if an error occurred.

	@pre Caller has set required values in the parameter bag.
	Optional parameters:
		CTM_LISTENER_RequestParamsSetUserData()
*/
XSTATUS CTM_LISTENER_AttachStateListener(CTM_SESSION_HANDLE session,
											CTM_LISTENER_STATE_NOTIFY state_listener,
											CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											CTM_LISTENER_HANDLE *pListener_handle);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Detach a listener.
	Detached listeners will stop getting progress notifications.

	@param[in] listenerHandle Handle to the listener to detach.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the listener handle is invalid
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_Detach(CTM_LISTENER_HANDLE listenerHandle);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Creates a parameter bag for registering listeners.

	The caller of this function must release the parameter bag with
	CTM_LISTENER_RequestParamsDestroy() when it is no longer required.

	@param[out] pBag Unique handle to the newly created parameter bag
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_CANT_ALLOCATE In case that CTM_LISTENER_MAX_SESSION_PARAMS
	objects have already been created and not released.
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_RequestParamsCreate(CTM_LISTENER_REQUEST_PARAMS_HANDLE *pBag);
/*===========================================================================*/


/*===========================================================================*/
/**
	@brief Destroys a previously created parameter bag.

	@param[in] bag Handle of parameter bag to destroy
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag handle is invalid
	@return Other XSTATUS values if an error occurred.
	@post Handle becomes invalid.
*/
XSTATUS CTM_LISTENER_RequestParamsDestroy(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Set the progress granularity in bytes.
	This value ensures that a progress report will be issued once the number
	of bytes transferred is more than byte_threshold. However, there
	are other time constraints, see CTM_LISTENER_RequestParamsSetMaxDuration() and
	CTM_LISTENER_RequestParamsSetMinDuration().
	See also CTM_LISTENER_PROGRESS_NOTIFY.

	Setting this option is optional. The default value is no threshold.
	This option is relevant only for progress-listener and not for a state-listener.

	@param[in] bag Handle of parameter bag in which byte threshold is set
	@param[in] byte_threshold Progress notification granularity in bytes
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag handle is invalid
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_RequestParamsSetByteThreshold(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											  XULONG byte_threshold);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Set the duration between consecutive progress notifications.
	This value ensures that the duration between two consecutive reports will be
	at most max_duration milliseconds, so that progress reports will be issued even
	if the number of bytes transferred is less than the threshold set in
	CTM_LISTENER_RequestParamsSetByteThreshold().

	Setting this option is optional. The default value is no limit.
	This option is relevant only for progress-listener and not for a state-listener.

	@param[in] bag Handle of parameter bag in which byte granularity is set
	@param[in] max_duration Max duration in milliseconds between notifications,
							so that notifications are sent even when there is no progress
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag handle is invalid
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_RequestParamsSetMaxDuration(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
												XDURATION max_duration);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Set the minimum duration in msecs that must pass between consecutive progress notifications.
	This value ensures that minimal duration between two consecutive reports will be
	at least min_duration milliseconds, so that listeners will not be overloaded with
	progress reports. This condition holds even if the number of bytes transferred is
	more than the threshold set in CTM_LISTENER_RequestParamsSetByteThreshold().

	Setting this option is optional. The default value is no limit.
	This option is relevant only for progress-listener and not for a state-listener.

	@param[in] bag Handle of parameter bag in which time limit is set
	@param[in] min_duration Min time in milliseconds between progress notifications,
				to avoid overloading system
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag handle is invalid
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_RequestParamsSetMinDuration(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
												XDURATION min_duration);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Set user data that is returned to it when calling the listener callback.

	Setting this option is optional. The default value is XNULL.

	@param[in] bag Handle of parameter bag in which byte granularity is set
	@param[in] user_data Pointer to user data.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the parameter bag handle is invalid
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_RequestParamsSetUserData(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
										 XULONG user_data);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Returns total byte count transferred since transfer started.

	A successful completion is only when the notification is E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT.
	On other notifications - the function returns CTM_ERR_INVALID_PARAMS.

	@param[in] handle Handle to the notification.
	@param[out] pCurr_byte_count Total byte count transferred since stream transfer started.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the notification handle is invalid
	@return CTM_ERR_INVALID_PARAMS In case the notification is not a progress report notification
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_GetCurrByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pCurr_byte_count);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Returns byte count of the previous progress report.

	A successful completion is only when the notification is E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT.
	On other notifications - the function returns CTM_ERR_INVALID_PARAMS.

	@param[in] handle Handle to the notification.
	@param[out] pPrev_byte_count Total byte count sent in the previous report.
						   	Zero if there are no previous notifications.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the notification handle is invalid
	@return CTM_ERR_INVALID_PARAMS In case the notification is not a progress report notification
	@return Other XSTATUS values if an error occurred.
	@see CTM_LISTENER_GetCurrByteCount
*/
XSTATUS CTM_LISTENER_GetPrevByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pPrev_byte_count);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Returns duration in msecs since transfer started until the current
 			byte count was retrieved.

	A successful completion is only when the notification is E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT.
	On other notifications - the function returns CTM_ERR_INVALID_PARAMS.

	@param[in] handle Handle to the notification.
	@param[out] pCurr_time_stamp Number of milliseconds since stream transfer started within the session.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the notification handle is invalid
	@return CTM_ERR_INVALID_PARAMS In case the notification is not a progress report notification
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_GetCurrTimeStamp(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XDURATION *pCurr_time_stamp);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Returns duration in msecs since transfer started until the previous
 				byte count was retrieved.

	A successful completion is only when the notification is E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT.
	On other notifications - the function returns CTM_ERR_INVALID_PARAMS.

	@param[in] handle Handle to the notification.
	@param[out] pPrev_time_stamp Number of milliseconds since stream transfer started, sent in the previous report.
						   	Zero if there are no previous notifications.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the notification handle is invalid
	@return CTM_ERR_INVALID_PARAMS In case the notification is not a progress report notification
	@return Other XSTATUS values if an error occurred.
	@see CTM_LISTENER_GetCurrTimeStamp
*/
XSTATUS CTM_LISTENER_GetPrevTimeStamp(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XDURATION *pPrev_time_stamp);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Returns total byte count of stream transferred from beginning of file.
			This includes also content transferred in previous sessions.

	A successful completion is only when the notification is E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT.
	On other notifications - the function returns CTM_ERR_INVALID_PARAMS.

	@param[in] handle Handle to the notification.
	@param[out] pFile_byte_count Total byte count of stream transferred from beginning of file.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the notification handle is invalid
	@return CTM_ERR_INVALID_PARAMS In case the notification is not a progress report notification
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_GetFileByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pFile_byte_count);
/*===========================================================================*/


/*===========================================================================*/
/**
	@brief Returns the listener's user data.

	@param[in] handle Handle to the notification.
	@param[out] pUser_data Listener's user data.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_ERR_INVALID_HANDLE In case the notification handle is invalid
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_GetUserData(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 XULONG *pUser_data);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Returns the listener's error code, in case the event was E_CTM_EV_TRANSFER_ERROR.

	@param[in] handle Handle to the notification.
	@param[out] pError_code Error code of the event.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_LISTENER_ERR_INVALID_HANDLE In case the notification handle is invalid
	@return CTM_ERR_INVALID_PARAMS In case the notification is not an error notification
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_GetErrorCode(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 CTM_TRANSFER_ERROR *pError_code);
/*===========================================================================*/

/*===========================================================================*/
/**
@brief Returns extended info on the notification.

@param[in] handle Handle to the notification.
@param[in] infoType Requested type of info.
@param[out] pExtendedInfo pointer to the info-value. the union member corresponds the requested info-type.
@return XSTATUS_OK Upon successful completion.
@return CTM_LISTENER_ERR_INVALID_HANDLE In case the notification handle is invalid.
@return CTM_ERR_INVALID_PARAMS In case that no info exists for the required type.
@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_GetExtendedInfo(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									 CTM_NFY_EXT_INFO_TYPE	infoType,
									 CTM_NFY_EXT_INFO_VAL	*pExtendedInfo);
/*===========================================================================*/

/*===========================================================================*/
/**
	@brief Returns the listener's session

	@param[in] handle Handle to the notification.
	@param[out] pSession Session to which the transfer belongs.
	@return XSTATUS_OK Upon successful completion.
	@return CTM_LISTENER_ERR_INVALID_HANDLE In case the notification handle is invalid
	@return Other XSTATUS values if an error occurred.
*/
XSTATUS CTM_LISTENER_GetSession(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 CTM_SESSION_HANDLE *pSession);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* _CTM_LISTENER_H_ */

