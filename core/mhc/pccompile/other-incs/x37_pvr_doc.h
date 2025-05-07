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
 \Purpose: 37 pvr documentation data - used for automatic creation of documentation.
\*****************************************************************************/
/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x37_pvr_doc.h
 	@brief Contains the documentation for the PVR part of XT-T037 API */
/** @file x37_pvr.h
  	@brief PVR part of XTV Application to XTV Services Interface definitions. */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/

/*---------------------------------------------------
   pvr main page
   --------------------------------------------------*/

/** @defgroup x37_pvr XPVR

	The XPVR functions in this interface are used to control live viewing, playback, recording, review buffer functionality,
	and content import monitoring.

	@section xcon XConnection
	An xconnection represents a connection between a hardware source and a destination that allows streaming. When such a
	configuration is achieved, a unique 4-byte handle (#XULONG) is returned and is called the xconnection. The xconnection is the
	dynamic connection on which the stream flows, and represents a particular session. The xconnection is different every time a
	configuration is established. For example, an xconnection may represent a specific playback request made by the application.
	For a detailed description of xconnections, refer to the document <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT048I.pdf"> XT-T048 </a>. @n@n

	The XPVR interface contains general queries that relate to all xconnections, such as XPVR_GetXconnInfo(). @n@n

	It also enables passing middleware-specific information per such xconnection, in order to
	support different middleware implementations. General middleware data is passed as part of the information received using
 	XPVR_GetXconnInfo(). XPVR_QueryStreamComponent() supplies middleware information per stream component.

	@section recording Recording
	XTV Services initiates recording of booked events. The application receives notifications when recording starts
	and stops. The application may request to stop the recording of a currently recording program by calling XPVR_StopCurrentRecording().
	During the recording of the event, XTV Services will turn on the LED in the STB. In order not to have the LED turned on,
	the property #E_XCATALOG_PROP_IS_RECORD_LED_ON needs to be set to XFALSE for that event.

	@section playback Playback
	Playback is initiated by the application by calling XPVR_StartPlayEx() for a specific program. If successful, this function
	returns an xconnection. This xconnection should be used in all the functions that manipulate or query the playback session.
	This xconnection should also be used for filtering playback-related notifications. The application can also request filtering of
	playback notifications to receive only playback notifications that relate to its own destination, see @ref notification_mechanism
	for details. It is possible to set the playback as a "preview mode" playback. In this mode, the playback will not make changes
	to any persistent data stored by XTV Services regarding this playback, such as the "viewed" status of the event or the
	last played program.

	@subsection interruption Recording Interruption
	If an interruption occurred during the recording of the program (e.g. a bad signal occurred),
	when the playback position reaches the point of interruption during playback, an #E_XPVR_NOTIFY_REACHED_INTERRUPTION notification is sent to the application.
	The application can query the exact error reason for the interruption by calling XPVR_GetPlayInterruptionReason().

	@subsection live_transition Smooth Transition to Live
	To support smooth transition to live viewing, the application can request to configure live viewing
	immediately after requesting playback (see figure below). The live viewing remains in a "pending" state. Live viewing starts automatically as soon as
	playback ends.
	@image html play_transition.gif "Playback streaming with live pending"

	@section live_viewing Live Viewing
	In the XTV STB, tuner allocation is managed by XTV Services, therefore live viewing requests need to be done via
	XTV Services as well. In order to support the various complex requirements for the application, this interface supports
	various strategies and possible live viewing actions. The application can also request filtering of live viewing notifications
 	to receive only live viewing notifications that relate to its own destination, see @ref notification_mechanism
	for details.

	@subsection live_conflict_check Checking For Tuner Conflict
	In order to check whether there will be a tuner conflict if the live request is executed, application can call
 	XRCM_GetConflictHandle(), passing to this function the same parameters that would be used for the live viewing.

	@subsection allocate_only Allocate Only Mode
	The application may request that XTV Services perform only tuner allocations, and obtain the rest of the live viewing
	actions directly through the application - TV Core interface (see the document <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT048I.pdf"> XT-T048 </a>). In order to perform this functionality, the action flags should have only
	the #F_XPVR_LIVE_TUNER_ALLOCATE turned on. In this case a notification of type #E_XPVR_NOTIFY_CREATED_LIVE is sent
	when the tuner is allocated with the xconnection parameter set to #XCONNECTION_INVALID. A similar
	#E_XPVR_NOTIFY_DESTROYED_LIVE is sent when the tuner is deallocated. As XTV Services may need to remove
	recordings or live viewing which currently use the allocated tuner, the application may not assume that the tuner is
	allocated until a notification is received.

	@subsection config_only Configure Only Mode
	The application may request from XTV Services to configure the xconnection in addition to the tuner allocation, but not
	to actually perform the streaming. In order to perform that, the action flags should have the #F_XPVR_LIVE_TUNER_ALLOCATE
	and #F_XPVR_LIVE_TUNER_CONFIGURE flags turned on, but not the #F_XPVR_LIVE_TUNER_RUN. @n@n

	When the xconnection is successfully configured, the #E_XPVR_NOTIFY_CREATED_LIVE
	notification is sent to the application with the configured xconnection as a parameter. When the xconnection is
	destroyed, the #E_XPVR_NOTIFY_DESTROYED_LIVE notification is sent to the application
	with destroyed xconnection as a parameter.

	@subsection run_mode Run Mode
	The application may request that XTV Services perform streaming for live viewing, in addition to tuner allocation
	and configuring the xconnection. In this case, set the action flags to on for #F_XPVR_LIVE_TUNER_ALLOCATE,
	#F_XPVR_LIVE_TUNER_CONFIGURE and #F_XPVR_LIVE_TUNER_RUN. @n@n

	When the xconnection is successfully configured, the #E_XPVR_NOTIFY_CREATED_LIVE notification is sent to the application
	with the configured xconnection as a parameter. When streaming begins, the #E_XPVR_NOTIFY_START_LIVE notification is
	sent to the application with the running xconnection as a parameter. When the xconnection is stopped, the
	#E_XPVR_NOTIFY_STOP_LIVE notification is sent to the application with stopped xconnection as a parameter. When the
	xconnection is destroyed the  #E_XPVR_NOTIFY_DESTROYED_LIVE notification is sent to the application with destroyed
	xconnection as a parameter.

	@subsection fast_channel_change Fast Channel Change Support
	In order to support fast channel changing, a live viewing request overrides the existing live viewing if both actions have
	the same destination. Therefore the application is not required to close the live viewing session before starting a new one. In cases
	of very fast channel change, XTV Services may not be able to configure a new xconnection synchronously. In such cases,
	the xconnection returned is #XCONNECTION_INVALID. Once the live viewing xconnection is created, a notification is
	sent to the application. The application may call XPVR_GetLiveXconnection() for obtaining the currently active live
	viewing xconnection.

	@subsection live_stop Stop Live Viewing
	If the application would like to stop all live viewing requests made for a specific destination, it may call
 	XPVR_StopLiveOnDestination(). This function is the only possibility of stopping live viewing in case the application requested
	live viewing in an "allocate-only" mode, or in case when the @ref fast_channel_change was applied and the live connection is
	not yet available for the application.

	@subsection live_conflict	Live Viewing Conflict
	If a tuner is not available for a live viewing request, the live viewing request returns #XSTATUS_TUNER_CONFLICT. The application
	may then handle a conflict session via the @ref x37_rcm interface. If the current live viewing needs to be stopped due to
	an immediate conflict, an #E_XPVR_NOTIFY_END_LIVE instruction is sent to the application. Application is expected to stop that
	live viewing immediately upon receiving that notification.

	@section review_buffer Review Buffer
	The application initiates recording of the review buffer by calling XPVR_RB_StartReviewBuffer(). This call
	should be made after the viewer has tuned to a live channel. Similarly the application is responsible for stopping the review buffer
	recording by calling XPVR_RB_StopReviewBuffer(). This call should be made when the viewer tunes away from the live channel, before
	the request to stop the current live viewing or to start a new live viewing is made, or when the application requests to
 	stop the review buffer for other reasons (e.g. to free disk space).
	This call only stops the recording of the review buffer, but if live pause is in progress (review buffer playback), then
	playback is not affected until it is stopped explicitly by the application.

	@subsection rb_conflict	Review Buffer Conflict
	If the current review buffer recording needs to be stopped due to an immediate conflict, an #E_XPVR_NOTIFY_END_REVIEW_BUFFER
 	instruction is sent to the application. Application is expected to stop that review buffer recording immediately upon
 	receiving that notification.

	@subsection rb_programs Review Buffer Programs
	XTV Services initiates recording of the review buffer according to the given locator. It also books a new
	event whenever a new event begins recording. The property #E_XCATALOG_PROP_REVIEW_BUFFER for these events is
	set to XTRUE.

	@subsection rb_playback Review Buffer Playback
	The application may request playback of the current review buffer by calling XPVR_RB_StartPlayReviewBuffer(). The rest of the
	playback behaves the same as regular event playback. The #E_XPVR_NOTIFY_REACHED_NEW_EVENT is sent to the application
	whenever the current event in the played back file changes. The application may call XPVR_GetXconnInfo() to obtain the ID of the
	currently playing program.

	@subsection sfrb Save From Review Buffer
	The application may choose to store content from the review buffer file as a regular event by calling
	XCATALOG_AddItemFromRB(). The application may also use the regular XCATALOG_AddItem() and follow the usual booking process. The
	XTV Services has the same behavior in both cases. Such events are automatically set as foreground recordings.

	@subsection import Content Import Monitoring
	The application may request to monitor content import into XTV in order to ascertain whether the content is
	available for playback by calling XPVR_CTRANSFER_IsPlaybackPossible() or by setting a background monitor
	by calling XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(). These may be used on import events only.

	@section pvr_notifications XPVR Notifications
	- #E_XPVR_NOTIFY_CREATED_LIVE
	- #E_XPVR_NOTIFY_START_LIVE
	- #E_XPVR_NOTIFY_STOP_LIVE
	- #E_XPVR_NOTIFY_DESTROYED_LIVE
	- #E_XPVR_NOTIFY_LIVE_SNATCHED
	- #E_XPVR_NOTIFY_END_LIVE
	- #E_XPVR_NOTIFY_CREATED_RECORD
	- #E_XPVR_NOTIFY_START_RECORD
	- #E_XPVR_NOTIFY_STOP_RECORD
	- #E_XPVR_NOTIFY_DESTROYED_RECORD
	- #E_XPVR_NOTIFY_CREATED_PLAY
	- #E_XPVR_NOTIFY_START_PLAY
	- #E_XPVR_NOTIFY_STOP_PLAY
	- #E_XPVR_NOTIFY_DESTROYED_PLAY
	- #E_XPVR_NOTIFY_SPEED
	- #E_XPVR_NOTIFY_OFFSET
	- #E_XPVR_NOTIFY_REACHED_BEGIN
	- #E_XPVR_NOTIFY_REACHED_END
	- #E_XPVR_NOTIFY_REACHED_INTERRUPTION
	- #E_XPVR_NOTIFY_REACHED_NEW_EVENT
	- #E_XPVR_NOTIFY_REACHED_CONTENT_INFO
	- #E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT
	- #E_XPVR_NOTIFY_TUNING_STATE_CHANGED
	- #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD
	- #E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD
	- #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT
	- #E_XPVR_NOTIFY_END_REVIEW_BUFFER
	- #E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT
	@if NOT_SKY_SPECIFIC
	- #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_CURRENT
	- #E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD_CURRENT
	@endif
	- #E_XPVR_NOTIFY_ENABLE

	@section pvr_scenarios XPVR Scenarios
	This section provides several scenarios that show how XTV Services interacts with the application when performing
	typical XPVR operations.
	- @ref playback_Scenario
	- @ref live_Scenario
	- @ref channel_change_Scenario
	- @ref rb_Scenario
	- @ref sfrb_Scenario
*/

#ifdef NOT_SKY_SPECIFIC
 /** @ingroup x37_deprecated
 	@defgroup x37_pvr_deprecated XPVR
	This section contains XPVR definitions and functions that are not in use any more.
  */

#endif

#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page x37_pvr_changes Changes In Pvr API From Previous Releases
		This page details the changes made from previous releases.

		@section changes_version_l Changes For Release L

		@subsection version_l_additions Additions

		@subsection version_l_modifications Modifications

		@subsection version_l_removals Removals
	*/
#endif


