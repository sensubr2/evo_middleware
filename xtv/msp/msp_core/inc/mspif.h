/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Media Session Provider (MSP)
*  File Name			:	mspif.h
*  Author				:	R.Vijay
*  Originated			:	14/05/2007
*
*  Description			:	I/F to MSP Component.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007		1.00		vijayr			Initial version
*
******************************************************************************/

#ifndef MSPIF_H
#define MSPIF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "msptypes.h"

/* Media Session Context API's */
/* Used for grouping of media sessions */
/* Persistence of the grouping not supported yet. */

/*===========================================================================*/

MSP_STATUS MSP_CreateSessionContextHandle (IN UCHAR *session_context_name,
										   OUT SESSION_CONTEXT_HANDLE *session_context_handle);

/*!<
  \Description Creates a session context. Context's are distinguished by name.
  \Parameters
	  \in	session_context_name		A unique name for the context (grouping).
	  \out	session_context_handle		Handle to identify the context.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/


MSP_STATUS MSP_GetContextSessions (IN SESSION_CONTEXT_HANDLE session_context_handle,
								   OUT List session_handle_list);

/*!<
  \Description Gets the list of sessions belonging to a context.
  \Parameters
	  \in	session_context_handle		Handle to identify the context.
	  \out	session_handle_list			Linked list of session_handles belonging
										to the context.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/

MSP_STATUS MSP_DestroyContext (IN SESSION_CONTEXT_HANDLE session_context_handle);

/*!<
  \Description Destroys a session context and all the sessions that belong to the context.
  \Parameters
	  \in	session_context_handle		Handle to identify the context.

  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/


/* Media Session Provider API's */
/*===========================================================================*/

MSP_STATUS MSP_CreateSession (IN const SESSION_INIT_INFO  *session_init_info,
							  IN SESSION_CONTEXT_HANDLE session_context_handle,
							  OUT MEDIA_SESSION_HANDLE *session_handle);
/*!<
  \Description Create a session
  \Parameters
	  \in	session_create_info		Check Init Info params for CDL
	  \in	session_context_handle	Used for grouping, Can pass NULL here
									if no grouping is intended.
	  \out	session_handle			Media session handle to be used for remaining
									communication.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/

MSP_STATUS MSP_StartSession (IN MEDIA_SESSION_HANDLE session_handle,
							 IN MEDIA_SESSION_START_OPTION start_option);
/*!<
  \Description Start Session with particular options for starting.
  \Parameters
	  \in	session_handle	Handle identifying session to be started
	  \in	start_option	Start session immediately / queue it.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/

MSP_STATUS MSP_StopSession (IN MEDIA_SESSION_HANDLE session_handle);
/*!<
  \Description Stop a session with a particular reason.
  \Parameters
	  \in	session_handle	Handle identifying session to be stopped
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/

MSP_STATUS MSP_StopSessionEx (IN MEDIA_SESSION_HANDLE session_handle,
	IN MEDIA_SESSION_SUSPEND_REASON suspend_reason);
/*!<
  \Description Stop a session with a particular reason.
  \Parameters
  	\in	session_handle	Handle identifying session to be stopped
  	\in	MEDIA_SESSION_SUSPEND_REASON	Suspend reason of sessions to be suspended.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/

MSP_STATUS MSP_StartSuspendedSessions (IN MSP_CLIENT_ID client_id,
					IN MEDIA_SESSION_SUSPEND_REASON suspend_reason);
/*!<
  \Description This API is used to enable the suspended sessions on application request..
  \Parameters
  	IN	MSP_CLIENT_ID	Client ID of client requesting for the operation.
	  \in	MEDIA_SESSION_SUSPEND_REASON	Suspended reason of sessions to enable.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/

/*===========================================================================*/

MSP_STATUS MSP_DestroySession (IN MEDIA_SESSION_HANDLE session_handle,
							   IN MEDIA_SESSION_DESTROY_OPTION destroy_option);
/*!<
  \Description Destroy a particular session.
  \Parameters
	  \in	session_handle	Handle identifying session to be destroyed
	  \in	destroy_option  Options to destroy, (Normal / Remove catalog entry etc.)
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS MSP_GetMediaSessionProperty (IN MEDIA_SESSION_HANDLE session_handle,
										IN SESSION_PROPERTY sess_prop,
										OUT PVOID value);
/*!<
  \Description Gets a specific media session property
  \Parameters
	  \in	session_handle	Handle identifying session
	  \in	sess_prop		Property to be obtained
	  \in	value			Pointer to structure whose value is to be obtained.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS MSP_SetMediaSessionProperty (IN MEDIA_SESSION_HANDLE session_handle,
										IN SESSION_PROPERTY sess_prop,
										IN PVOID value);
/*!<
  \Description Sets a specific media session property
  \Parameters
      \in	session_handle	Handle identifying session
	  \in	sess_prop		Property to be set
	  \in	value			Pointer to structure whose value is to be set.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS MSP_GetProperty (IN MSP_PROPERTY msp_prop,
							OUT PVOID value);
/*!<
  \Description Gets a specific MSP property
  \Parameters
	  \in	msp_prop		Property to be obtained
	  \in	value			Pointer to structure whose value is to be obtained.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS MSP_SetProperty (IN MSP_PROPERTY msp_prop,
							IN PVOID value);
/*!<
  \Description Sets a specific MSP property (may affect all / group of sessions)
  \Parameters
	  \in	msp_prop		Property to be set
	  \in	value			Pointer to structure whose value is to be set.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS MSP_RegNotifyFunc (IN MSP_CLIENT_ID client_id,
							  IN List sess_type_list,
							  IN List sess_handle_list,
							  IN MSP_NOTIFY_FUNC notify_func);
/*!<
  \Description To register with MSP for notifications
  \Parameters
	  \in	client_id			Pass the client id used for booking
	  \in	sess_type_list		Pass linked list of session types for
	  							which notification is reqd. (NULL for all)
	  \in	sess_handle_list    Pass linked list of session_handles for
	  							which notification is reqd. (NULL for all)
	  \in	notify_func			Function pointer of notification function.
								Pass NULL to turn off notifications.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS MSP_CreateSessionViewHandle (IN MSP_VIEW_CREATE_PARAMS view_params,
										OUT MSP_VIEW_HANDLE *view_handle,
										OUT BOOL *is_reordering_allowed);
/*!<
  \Description To create a view of MSP sessions.
  \Parameters
	  \in	view_params		Parameters for creating a view of limited sessions
	  \out  view_handle		Handle to the view that was created.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS	MSP_DestroySessionViewHandle (IN MSP_VIEW_HANDLE view_handle);
/*!<
  \Description To destroy the session view created.
  \Parameters
	  \in  view_handle		Handle to the view to be destroyed.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS	MSP_GetSessionList (IN MSP_VIEW_HANDLE view_handle,
								OUT List sessions_list);
/*!<
  \Description To get the sessions present in the view
  \Parameters
	  \in  view_handle		Handle to the view for which the session list is got.
	  \out sessions_list	Linked list containing session handles of the view.
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS MSP_PromoteSession (IN MSP_VIEW_HANDLE view_handle,
							   IN MEDIA_SESSION_HANDLE session_handle,
							   IN ULONG num_steps);
/*!<
  \Description To destroy the session view created.
  \Parameters
	  \in	view_handle		Handle to the view in which promote is to take place.
	  \in	session_handle  Handle of session to be promoted
	  \in	num_steps		Number of steps to promote
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/
MSP_STATUS MSP_DemoteSession (IN MSP_VIEW_HANDLE view_handle,
							  IN MEDIA_SESSION_HANDLE session_handle,
							  IN ULONG num_steps);
/*!<
  \Description To destroy the session view created.
  \Parameters
	  \in	view_handle		Handle to the view in which promote is to take place.
	  \in	session_handle	Handle of session to be demoted.
	  \in	num_steps		Number of steps to demote
  \Returns
	  - #MSP_STATUS_OK				Upon successful completion.
	  - Other #MSP_STATUS value if an error occurred.
*/
/*===========================================================================*/
/*===========================================================================*/

void MSP_FindSession (IN MEDIA_SESSION_QUERY_INFO query_info,
					  OUT MEDIA_SESSION_HANDLE *session_handle);
/*!<
  \Description Finds a session matching query info parameters
  \Parameters
	  \in	query_info		Contains identifier such as prog id / prog handle
	  \out	session_handle  Valid session handle if session matching query params
							is found. INVALID_HANDLE_VALUE is passed otherwise.
  \Returns
	  - None
*/
/*===========================================================================*/

MSP_STATUS MSP_SetSessionPosition (IN MSP_VIEW_HANDLE view_handle,
								   IN MEDIA_SESSION_HANDLE session_handle,
								   ULONG new_posn,
								   ULONG user_data);
/*!<
  \Description Reorders session given by session_handle to new_posn if valid
  \Parameters
      \in   view_handle     Handle to the view in which reordering is to take place.
      \in   session_handle  Handle of session to be reordered
      \in   new_posn        new_posn to which session is to be promoted/demoted to
      \in   user_data       data to be returned to client in reordering status
                            notification
  \Returns
      - None
*/
/*===========================================================================*/

typedef void (*MSP_GROUP_DELETION_CONFIRMATION_CALLBACK) (void *trans_ids, ULONG num_of_ids, void *handle);

/*!<
  \Description Callback function pointer used when removal of all sessions are done
  \Parameters
      \in   trans_ids     List of transcode ids for which MSP sessions has been removed
      \in   num_of_ids   Number of transcode ids available in the handle
      \in   handle       Handle that denotes list of transcode ids passed by the caller of MSP_DestoryAllSessions()
  \Returns
      - None
*/
/*===========================================================================*/

MSP_STATUS MSP_DestoryAllSessions(ULONG *handle,
                                    ULONG *no_of_trans_ids,
                                    MEDIA_SESSION_DESTROY_OPTION destroy_option,
                                    MSP_GROUP_DELETION_CONFIRMATION_CALLBACK callback_fun_ptr);
/*!<
  \Description Removes all the sessions associated with the transcode_ids_list passed.
  \Parameters
      \in   handle                 Handle that denotes list of transcode ids for which MSP sessions are to be removed
      \in   no_of_trans_ids        Number of transcode ids available in the handle
      \in   destroy_option         Specify whether to remove all MSP sessions / booked MSP sessions
      \in   callback_fun_ptr       callback function that has to be called once all session removal is done
  \Returns
      - None
*/
/*===========================================================================*/
#ifdef __cplusplus
}
#endif

#endif
