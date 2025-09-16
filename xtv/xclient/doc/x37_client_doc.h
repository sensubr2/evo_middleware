/*****************************************************************************
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: 37 client documentation data - used for automatic creation of documentation.
\*****************************************************************************/
/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x37_client_doc.h
 	@brief Contains the documentation for the client part of XT-T037 API */
/** @file x37_client.h
  	@brief Client part of XTV Application to XTV Services Interface definitions. */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/

/*---------------------------------------------------
   xclient main page
   --------------------------------------------------*/
/** @defgroup x37_client XCLIENT
	This part of the interface is responsible for supporting multiple clients accessing XTV Services.

	@section persistent_Data Persistent Client Data
	The first time a client accesses XTV Services, it registers itself by calling XCLIENT_Add(). It uses its name as an
	identifier, and receives a persistent ID. This same ID is returned when a second call to XCLIENT_Add() is performed.@n@n

	The client can use this ID for storing persistent client-specific data, such as the default priority for bookings, notification
	masks, and client private data.@n@n

	If the system identifies that the client will no longer request services from XTV Services (e.g. an old mechanism is replaced by a new one), a call to XCLIENT_Delete() can
	remove the client from XTV Services.

	@section notification_mechanism Client Notifications
	XTV Services has a notification mechanism for issuing asynchronous messages to its clients. XTV Services uses
	these notifications to pass XTV Services information or information that it obtained from the TV Core.  Clients can also
 	use this mechanism for sending notifications from one client to another, by calling XCLIENT_SendNotification(). @n@n

	The notifications sent by XTV Services use the #XNOTIFY_PAYLOAD structure for providing the relevant information to
	its clients. The exact notification details are described in section @ref x37_notify_types. @n@n
 	A client can call XCLIENT_Open() specifying its callback function in order to receive notifications. Special system
	callback mechanisms are supplied for clients that cannot supply a native callback function (e.g. clients running on a virtual
	machine).  @n@n

	The client may set a filtering bit mask for filtering which message groups to receive notifications for. Separate bit masks
	can be set for receiving messages from the different groups according to:
 	- All notifications from the specified group.
 	- Notifications from the specified group only for the catalog programs that belong to the client.
 	- Notifications from the specified group only for the xconnections that relate to a destination that belongs to the client.
 	For example, a client that wishes to receive a notification only for playback or live viewing events that relate to its
 	Destination sets the #E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION to #F_XCLIENT_MSG_GROUP_PVR_TUNE|#F_XCLIENT_MSG_GROUP_PVR_PLAY.@n@n

	Once the client exits, it needs to call XCLIENT_Close() to free all the resources connected to the client, including
	the notification request. @n@n

	@section xclient_notifications XCLIENT Notifications
	- #E_XCLIENT_NOTIFY_CLIENT_ADDED
	- #E_XCLIENT_NOTIFY_CLIENT_DELETING
	- #E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED
	- #E_XCLIENT_NOTIFY_CLIENT_OPENED
	- #E_XCLIENT_NOTIFY_CLIENT_CLOSING

	@section client_scenarios XCLIENT Scenarios
	This section provides several scenarios that show how XTV Services interacts with the application when starting or
	terminating the application.
	- @ref startup
	- @ref termination
   */


#ifdef NOT_SKY_SPECIFIC

 /** @ingroup x37_deprecated
 	@defgroup x37_client_deprecated XCLIENT
	This section contains XCLIENT definitions and functions that are not in use any more.
  */

#endif

#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page x37_client_changes Changes In Client API From Previous Releases
		This page details the changes made from previous releases.

		@section changes_version_l Changes For Release L

		@subsection version_l_additions Additions

		@subsection version_l_modifications Modifications

		@subsection version_l_removals Removals
	*/
#endif


