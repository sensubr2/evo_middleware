/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Session Module									  *
*  File Name           :  Session.h                                           *
*  Author              :  Jharana Vasavada									  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  IP Session Mgmt for PDL,CDL,VOD Media Sessions	  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.4  $$Author:   satisha  $$Date:   Oct 18 2006 19:02:14  $  *
*                                                                             *
******************************************************************************/

#ifndef _SESSION_H_
#define _SESSION_H_

/* Invalid session handle */
#define INVALID_SESSION_HANDLE  (0)
#define INVALID_VIEW_HANDLE     (0)

/* enumeration of different PDL asset playback modes. */
typedef enum
{
    MODE_MANUAL = 0,
    MODE_AUTO,
    MODE_READY_TO_PLAY
}PDL_PLAYBACK_SETTINGS;

/* enumeration of different session operations. */
typedef enum _SESSION_OPERATION
{
	SESSION_OPERATION_START,
	SESSION_OPERATION_PAUSE,
	SESSION_OPERATION_STOP
} SESSION_OPERATION;

/* The settings related to all the sessions */
typedef struct _SESSION_SETTINGS
{
    ULONG       max_retries;
    ULONG       max_sesions_allowed;
    MSP_MODE    mode;
    ULONG       notification_frequency_size;
    ULONG       min_notification_frequency_time;
    ULONG       max_notification_frequency_time;
    ULONG       commit_mask;
    ULONG       retry_delay_after_max_retries;
    ULONG       max_active_transcode_session;
    ULONG       max_active_transfer_session;
    UBYTE       retry_failed_flag;
    UBYTE       list_position_on_start;
}SESSION_SETTINGS;

/* Structure with data realted to disabling of download sessions */
typedef struct _DOWNLOAD_DISABLE_PROPERTY
	{
		BOOLEAN 			enabled;
		MSP_DISABLE_REASON 	disable_reason;

	}DOWNLOAD_DISABLE_PROPERTY;

/* PDL session config parameteres */
typedef struct _PDL_SESSION_CONFIG
{
    XPROGRAM_ID xprogram_id;
    ULONG start_type;
    ULONG queue_option;
    ULONG config_info;
}PDL_SESSION_CONFIG;

/* Transcode session config parameteres */
typedef struct _TRANSCODE_SESSION_CONFIG
{
    XPROGRAM_ID src_prog_id; /* prog_id of source content */
    XPROGRAM_ID dest_prog_id; /* prog_id of booked transcode item*/
    ULONG profile_id; /* profile of booked transcode item */
    ULONG start_type;
    ULONG queue_option;
}TRANSCODE_SESSION_CONFIG;

/* Transfer session config parameteres */
typedef struct _TRANSFER_SESSION_CONFIG
{
    CONTEXT_ID  context_id;
    UBYTE       content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    ULONG       offset;
}TRANSFER_SESSION_CONFIG;

/* Session config, used for session creation */
typedef struct _SESSION_CONFIG
{
    MEDIA_SESSION_TYPE session_type;

    union SESSION_CONFIG_UNION
    {
        PDL_SESSION_CONFIG pdl;
        TRANSCODE_SESSION_CONFIG transcode;
        TRANSFER_SESSION_CONFIG transfer;
    }type;
}SESSION_CONFIG;

/*
	This structure is the collection of session properties that remain unchanged
	during the lifetime of the session.
*/
typedef struct _SESSION_INFO
	{

		MEDIA_SESSION_HANDLE	session_id;
		XPROGRAM_ID				xprogram_id;
		ULONG					session_type;

	}SESSION_INFO;


/* Session filter */
typedef struct _SESSION_LIST_FILTER
    {
        SESSION_FILTER  filter_type;
        SESSION_SORT_ORDER  sort_order;
        ULONG session_type;
    }SESSION_LIST_FILTER;


/* Session List */
typedef struct _SESSION_LIST
	{

		USHORT					size;
		MEDIA_SESSION_HANDLE*	handle_list;

	}SESSION_LIST;

/* Payload format of MSP Notification */
typedef struct _MSP_REASON_PAYLOAD {

    MSP_NOTIFY_REASON    reason; /* MSP Event */
    union
    {
        MSP_SESSION_PROGRESS_PAYLOAD progress_info; /* PDL payload info  */
        MSP_SESSION_ACTIVE_SUMMARY session_summary_info; /* Session Summary info*/
        MSP_REORDER_PAYLOAD reorder_info; /* Reorder transcode info*/
        ULONG status_info; /* Default info for all other events*/
    }info;

}MSP_REASON_PAYLOAD;

/* Payload for session status event */
typedef struct _PL_SESSION_STATUS
{
    ULONG   xtv_program_id;
    ULONG   session_type;
    MEDIA_SESSION_HANDLE identifier;    /* Session handle */
    MSP_REASON_PAYLOAD reason_payload;  /* Reason payload */
}PL_SESSION_STATUS;

/* Session status handler */
typedef void
    (*SessionStatusHandler)(ULONG session_id, ULONG reason, ULONG xtv_program_id, ULONG data_param1, ULONG data_param2,
                            ULONG data_param3, ULONG data_param4);
/* Session status calback */
typedef void (*SessionStatusCB)(void);


/**************************************************************************************
 *	 Function: ENGAPISessionGetSettings
 *
 *	 Description: Get the Settings for the sessions.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *		SESSION_SETTINGS: OUT the settings for all sessions.
 ***************************************************************************************/
STATUS
	ENGAPISessionGetSettings(_out_ SESSION_SETTINGS* pdl_settings);


/**************************************************************************************
 *	 Function: ENGAPISessionSetSettings
 *
 *	 Description: Set the Settings for the sessions.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *		SESSION_SETTINGS: IN the settings for all sessions.
 ***************************************************************************************/
STATUS
	ENGAPISessionSetSettings(_in_ SESSION_SETTINGS* pdl_settings);


/**************************************************************************************
 *	 Function: ENGAPISessionCreateSession
 *
 *	 Description: Create a session with the given session config data.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *		SESSION_CONFIG*		: IN The config data to be used for session creation
 *	MEDIA_SESSION_HANDLE*	: OUT The handle to the session created.
 ***************************************************************************************/
STATUS
	ENGAPISessionCreateSession(_in_ SESSION_CONFIG*			session_config,
							   _out_ MEDIA_SESSION_HANDLE*	session_handle);


/**************************************************************************************
 *	 Function: ENGAPISessionPerformSessionOperation
 *
 *	 Description: Perform the session operation for the specified session.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *	MEDIA_SESSION_HANDLE	: IN The handle to session for which the operation is
 *								  to be performed.
 *	SESSION_OPERATION		: IN The operation to be performed.
 *  ULONG					: IN The operation option, used only for START operation.
 ***************************************************************************************/
STATUS
	ENGAPISessionPerformSessionOperation(_in_ MEDIA_SESSION_HANDLE	session_handle,
										 _in_ SESSION_OPERATION		session_operation,
										 _in_ ULONG					operation_option);


/**************************************************************************************
 *	 Function: ENGAPISessionGetSessionProperty
 *
 *	 Description: Get the session property for the specified session.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *	MEDIA_SESSION_HANDLE	: IN The handle to session for which the property is
 *								  to be retreived.
 *	SESSION_PROPERTY		: IN The property to be got.
 *  ULONG*					: OUT The value retreived.
 ***************************************************************************************/
STATUS
	ENGAPISessionGetSessionProperty(_in_ MEDIA_SESSION_HANDLE	session_handle,
									_in_ SESSION_PROPERTY		property,
									_out_ ULONG*				property_value);


/**************************************************************************************
 *	 Function: ENGAPISessionGetSessionInfo
 *
 *	 Description: Get the session info for a session.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *	SESSION_INFO*	: IN_OUT The session information structure.
 ***************************************************************************************/
STATUS
	ENGAPISessionGetSessionInfo(_in_out_ SESSION_INFO* session_info);


/**************************************************************************************
 *	 Function: ENGAPISessionGetSessionList
 *
 *	 Description: Get the list of sessions based on the filter given.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *		SESSION_LIST_FILTER	: IN Filter data structure for filtering session list.
 *		List*				: OUT the filtered list of sessions
 ***************************************************************************************/
STATUS
	ENGAPISessionGetSessionList(_in_ SESSION_LIST_FILTER*	list_filter,
								 _out_ List*				list);


/**************************************************************************************
 *	 Function: ENGAPISessionDestroySessionList
 *
 *	 Description: Destroy the session list for the given list filter.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *		SESSION_LIST_FILTER	: IN Filter data structure for session list is to be deleted.
 *
 ***************************************************************************************/
STATUS
	ENGAPISessionDestroySessionList(_in_ SESSION_LIST_FILTER* list_filter);


/**************************************************************************************
 *	 Function: ENGAPISessionRegisterSessionStatusHandler
 *
 *	 Description: Register the session status handler with AppEngine.
 *
 *	 Returns:
 *	   void.                      .
 *
 *	 Parameters:
 *	SessionStatusHandler	: IN Pointer to status handler function.
 *
 ***************************************************************************************/
void
	ENGAPISessionRegisterSessionStatusHandler(_in_ SessionStatusHandler handler);


/**************************************************************************************
 *	 Function: ENGAPISessionGetSessionID
 *
 *	 Description: Find the session handle for session corresponding to given xtv locator.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *		LOCATOR*	: IN Locator of Disk Event for which the session is to be searched.
 *	MEDIA_SESSION_HANDLE*	: OUT The searched the session's handle.
 *
 ***************************************************************************************/
STATUS
	ENGAPISessionGetSessionID(_in_  LOCATOR* 				xtv_event_locator,
							  _out_ MEDIA_SESSION_HANDLE*	session_handle,
							  _in_  MEDIA_SESSION_QUERY_TYPE session_query_type);


/**************************************************************************************
 *	 Function: ENGAPISessionGetDownloadDisableProperty
 *
 *	 Description: Get the data related to disabling of downloads.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *		DOWNLOAD_DISABLE_PROPERTY*	: OUT The disable property data structure.
 *
 ***************************************************************************************/
STATUS
	ENGAPISessionGetDownloadDisableProperty(_out_ DOWNLOAD_DISABLE_PROPERTY* disable_prop);

/**************************************************************************************
 *	 Function: ENGAPISessionGetMspBusyState
 *
 *	 Description: GET current state(busy or free)of MSP. Reads "2.	E_MSP_PROP_IS_PDL_BUSY" property.
 *
 *	 Parameters:
 *		BOOLEAN *	: OUT MSP's current state, if busy TRUE else False
 *
 *	 Returns:
 *	   STATUS - OK
 *            - ERROR.                      .
 ***************************************************************************************/
STATUS ENGAPISessionGetMspBusyState(_out_ BOOLEAN *is_busy);

/**************************************************************************************
 *   Function: ENGAPISessionEnableDownloadSessions
 *
 *   Description: Enables / disables download sessions by setting
 *                E_MSP_PROP_DOWNLOAD_SESSIONS_ALLOWED to TRUE / FALSE respectively.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.
 *
 *   Parameters:
 *      BOOLEAN  : TRUE to enable all download sessions.
 *                 FALSE to disable all download sessions.
 *
 ***************************************************************************************/
STATUS ENGAPISessionEnableDownloadSessions(_in_ BOOLEAN enable);

/**************************************************************************************
 *   Function: ENGAPISessionGetPDLPlaybackSettings
 *
 *   Description: Gets the PDL playback mode which may be one of the below,
 *                          MODE_MANUAL = 0,
 *                          MODE_AUTO,
 *                          MODE_READY_TO_PLAY
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.
 *
 *   Parameters:
 *      _out_ PDL_PLAYBACK_SETTINGS *pdl_playback_settings
 *
 ***************************************************************************************/
STATUS ENGAPISessionGetPDLPlaybackSettings(_out_ PDL_PLAYBACK_SETTINGS *pdl_playback_settings);

/**************************************************************************************
 *   Function: ENGAPISessionSetPDLPlaybackSettings
 *
 *   Description: Sets the PDL playback mode which may be one of the below,
 *                          MODE_MANUAL = 0,
 *                          MODE_AUTO,
 *                          MODE_READY_TO_PLAY
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.
 *
 *   Parameters:
 *      _in_ PDL_PLAYBACK_SETTINGS playback_mode
 *
 ***************************************************************************************/
STATUS ENGAPISessionSetPDLPlaybackSettings(_in_ PDL_PLAYBACK_SETTINGS playback_mode);

/**************************************************************************************
 *   Function: ENGAPIIsRegisteredToMsp
 *
 *   Description: .Checks the status of MSP_RegNotifyFunc
 *
 *   Returns:
 *     STATUS - TRUE if sucessful, FALSE otherwise.
 *
 *   Parameters:
 *      void.
 ***************************************************************************************/

BOOLEAN ENGAPISessionIsRegisteredToMsp(void);

/**************************************************************************************
 *	 Function: SESSION_Initialize
 *
 *	 Description: Initialization function for Session module.
 *
 *	 Returns:
 *	   void.                      .
 *
 *	 Parameters:
 *		void.
 *
 ***************************************************************************************/
void
	SESSION_Initialize(void);

/**************************************************************************************
 *	 Function: SESSION_UnInitialize
 *
 *	 Description: Un Initialization function for Session module.
 *
 *	 Returns:
 *	   void.                      .
 *
 *	 Parameters:
 *		void.
 *
 ***************************************************************************************/
void
	SESSION_UnInitialize(void);

/**************************************************************************************
 *	 Function: SESSION_Handler
 *
 *	 Description: Handler function for the session related events.
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *	 Parameters:
 *		ULONG*	: IN The event handled.
 *		void*	: IN Payload of the event.
 *
 ***************************************************************************************/
STATUS
  	SESSION_Handler(_in_ ULONG event, _in_ void* payload);

/******************************************************************************
* Function    :   SESSION_SetStatusCallback
*
* Description :   Set the callback with session to notify PMM whenever session gets completed.
*
* Returns     : void
******************************************************************************/
void SESSION_SetStatusCallback(_in_ SessionStatusCB callback);

/**************************************************************************************
 *	 Function: SESSION_GetSessionHandleFromXProgId
 *
 *	 Description: Gets the session handle using the catalog program id. It will give
 *                INVALID_HANDLE_VALUE, if the method failed to get the session handle.
 *
 *	 Returns: void
 *
 *
 *	 Parameters: _in_ xprog_id - program id of the event for which the session handle is requested.
 *               _out _ media_session_handle - session handle for the given xprog_id.
 ***************************************************************************************/
void SESSION_GetSessionHandleFromXProgId(_in_ XPROGRAM_ID xprog_id,
                              _out_ MEDIA_SESSION_HANDLE *media_session_handle);

/**************************************************************************************
 *	 Function: SESSION_ClearCachedMonitorID
 *
 *	 Description: This function clears the cached monitor Id of a session when
 *                it reaches the enough content to play. This monitor id would
 *                have been cached at the time of session started notification.
 *
 *
 *	 Returns: void
 *
 *
 *	 Parameters: void
 *
 ***************************************************************************************/
void SESSION_ClearCachedMonitorID(void);

/**************************************************************************************
 *	 Function: SESSION_GetCachedMonitorID
 *
 *	 Description: This function returns the cached monitor Id. This monitor id
 *                would have been cached at the time of session started
 *                notification.
 *
 *
 *	 Returns: ULONG - Cached monitor Id
 *
 *
 *	 Parameters: void
 *
 ***************************************************************************************/
ULONG SESSION_GetCachedMonitorID(void);

#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
/**************************************************************************************
 *   Function: SESSION_SetSessionPosition
 *
 *   Description: It sets the given session in the perticular position in transcode
 *                queue list(ie: Reordering the MSP transcode queue list)
 *
 *   Returns:
 *   STATUS - MSP_STATUS_ASYNC if sucessful, ERROR otherwise.
 *
 *   Parameters: _in_ MEDIA_SESSION_HANDLE media_session_handle
 *              _in_ ULONG new_position
 *
 ***************************************************************************************/
STATUS SESSION_SetSessionPosition(_in_ MEDIA_SESSION_HANDLE media_session_handle,
    _in_ ULONG new_position,_in_ ULONG user_data);

/**************************************************************************************
 *	 Function: SESSION_Handler
 *
 *	 Description: Handler function for the events from the CORE. Currently it
 is handling only content transfer request
 *
 *	 Returns:
 *	   STATUS - OK if sucessful, ERROR otherwise.
 *
 *	 Parameters:
 *		ULONG*	: IN The event handled.
 *		void*	: IN Payload of the event.
 *
 ***************************************************************************************/
STATUS SESSION_CoreEventHandler(_in_ ULONG event, _in_ void* payload);

/**************************************************************************************
 *	 Function: SESSION_DestroyAllSession
 *
 *	 Description: This function will stop all the sessions of a particular
 *                session type
 *
 *	 Returns:
 *	   NONE
 *
 *	 Parameters:
 *		session_type
 *		suspend_reason
 *
 ***************************************************************************************/
void SESSION_DestroyAllSession(_in_ MEDIA_SESSION_TYPE session_type,
    _in_ MEDIA_SESSION_DESTROY_OPTION destroy_option);

#endif /* (FEATURE_SYNC_AND_GO && !defined FEATURE_UNIFIED_PLANNER_SUPPORT) */

#endif  /* _SESSION_H_ */

