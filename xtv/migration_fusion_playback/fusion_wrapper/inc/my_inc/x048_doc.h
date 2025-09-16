/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x048_doc.h
	@brief Documentation for the XT-T048 API */

/** @file xtvtypes.h
    @brief General definitions used by XTV PVR Services */

/** @file pseudo_tv_core.h
  	@brief Middleware-specific definitions */

/** @file xt_t048.h
  	@brief XTV PVR Services Interface to TV Core  */

/** @file xt_t448.h
  	@brief XTV PVR Services Interface to TV Core for 3rd parties  */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/

/*---------------------------------------------------
   XLOCATORS main group
   --------------------------------------------------*/
/** @defgroup x48_locators XLOCATORS
	This section describes the functions that involve the XLOCATOR descriptors.@n@n

	@section xlocator_descriptors XLOCATOR Descriptors
	The XLOCATOR is a generic descriptor that designates the location of a content resource. This descriptor is used to configure
 	different types of sources and destinations. The descriptors of the resources that are built in the #XLOCATOR format are
 	stored by XTV PVR Services, and interpreted by the Middleware and the application. The #XLOCATOR contains information regarding
 	any of the following values:

	- Event Reference, describing the source of the live content. This could be either a service or a specific event on a service
	- File Reference, describing the source or the destination of the recorded content
	- Decoder Reference, describing the destination (i.e., display) of the recorded or live content
	- Null Locator, indicating that no locator is specified.

	In addition to the #XLOCATOR, which is a general descriptor, each of these references has its own distinct descriptor:
	- #XLOCATOR_EVENT, for describing just the event reference
	- #XLOCATOR_FILE, for describing just the file reference
	- #XLOCATOR_DECODER, for describing just the decoder reference

	These descriptors and the general #XLOCATOR descriptor are defined by the middleware provider.

	@section processing_xlocator Processing XLOCATOR Descriptors
	Since the specific structure of the #XLOCATOR descriptor and its sub-descriptors is defined by the middleware provider, the TV
 	Core provider shall implement functions that enable creating such descriptors from relevant data, converting from
 	sub-descriptor to descriptor, comparing descriptors, and copying descriptors. Those functions are detailed below.

*/

/*---------------------------------------------------
   XCONNECTIONS main group
   --------------------------------------------------*/
/** @defgroup x48_connections XCONNECTIONS

	@section xconnection_interface XConnection Interface
	This section describes the communication between XTV PVR Services and the middleware when configuring and using xconnections for PVR
 	functionality.

	@section xconnids XCONNIDs and XConnections
	middlewares featuring XTV are required to support multiple simultaneous connections. An XTV STB contains several configurable
 	sources that can be connected at run-time to several configurable destinations. Once a source and destination are connected
 	and configured, streaming can begin.

	@subsection static_xconnid The Static XCONNID
	In this xconnection implementation, XTV PVR Services presumes the characteristics of certain connections in the STB (see
 	@ref virtual_physical_paths).@n@n

	These XCONNIDs are static connections. Some examples of such connections are:
	- #E_XCONNID_T1_RECORD - The connection from tuner1 to the disk for recording
	- #E_XCONNID_T1_LIVE1 - The connection from tuner1 to the first display for viewing
	- #E_XCONNID_PLAY2 - The connection from the disk to the second display for playback

	@note These connections are the hardware connections that are available in the interface. However, there could be additional
 	hardware connections in the system beyond these connections (e.g., hardware paths that enable interception of DVB tables
 	at all times).

	@subsection dynamic_xconnections The Dynamic XConnection
	When a configuration is achieved on a static connection, a unique 4-byte handle (#XULONG) is returned and is called the
 	#XCONNECTION. The #XCONNECTION is the dynamic connection on which the stream flows, and represents a particular session.
 	The #XCONNECTION value is different every time a configuration is established.

	@subsection virtual_physical_paths Virtual vs. Physical Hardware Paths
	XTV PVR Services relates to the #XCONNID as the physical hardware path that exists between a content source and a content
 	destination. However, the possibility exists that the middleware will have the capacity to manage these paths on a virtual level.@n@n

	Middlewares that support management of hardware paths on a virtual level can assign any physical hardware path to an #XCONNID
 	request. If XTV PVR Services wishes to enforce specific sharing of resources between two connections (e.g., use the same
 	tuner when live viewing and recording the same service), it should specify so explicitly when configuring the xconnection,
 	and not rely on the #XCONNID value.

	@subsection no_dynamic_connections Support for Platforms that Do Not Have Dynamic Connections
	The xconnection interface needs to be supported over all platforms, including platforms that do not support dynamic
 	connections. For that purpose, the middleware interface will supply functions for passing additional xconnection-related
 	information that is middleware-specific to the XTV PVR Services. The porting code for that specific middleware will supply
	the dynamic xconnection functionality and provide the information needed for the XTV PVR Services.

	@section xconnection_assumptions Assumptions
	The following assumptions have been made regarding static connections for the current phase:

	- Every XTV STB will include the following static connections: #E_XCONNID_T1_RECORD, #E_XCONNID_T1_LIVE1, and #E_XCONNID_PLAY1.
	- #E_XCONNID_T2_RECORD will exist in every STB that provides two tuners.
	- #E_XCONNID_T2_LIVE1 is optional, but recommended, for 2-tuner STBs.
	- Record #XCONNID, may stream in parallel to another record #XCONNID, to a live viewing #XCONNID or to a playback #XCONNID.
 	  For example, #E_XCONNID_T1_RECORD may stream in parallel with #E_XCONNID_T1_LIVE1, #E_XCONNID_PLAY2 and #E_XCONNID_T3_RECORD.
	- Only one live viewing or playback #XCONNID may stream at the same time for the same destination. For example,
	  #E_XCONNID_T1_LIVE1 may stream in parallel with #E_XCONNID_T2_LIVE2, but not with #E_XCONNID_PLAY1.
	- Sharing the same tuner between live viewing and recording, can be done only if both requests are for the same service.

	@section pending_connection Pending Connection

	When calling XMW_CONN_Configure(), if an immediate configuration cannot be accommodated, the connection may enter into a pending
 	state. The number of pending connections at a time is limited according to system specification. If a configuration request
 	is made for a source or destination that is already in use, this xconnection enters into pending state.@n@n

 	If the configuration function is called for more than the limited number of pending xconnections for a source or destination
 	that is in use, a failure will occur.@n@n

	For a detailed scenario, see @ref pending_connection_scenario.

	@section connection_life_cycle Connection Life Cycle
	Each connection may go through the following states:
	-# It is being configured, following a call to XMW_CONN_Configure(). Once configuration is successful, X48_CONN_Notify_Connected()
	is called by the middleware. The connection is now in connected state.
	-# XTV PVR Services requests to run the connection, calling XMW_CONN_Run(). Once the connection is successfully running,
	X48_CONN_Notify_Running() is called by the middleware. The connection is now in running state.
	-# XTV PVR Services requests the connection to stop running and calls XMW_CONN_Stop(). Once the connection has stopped
	running, X48_CONN_Notify_Stopped() is called by the middleware. The connection is now in stopped state.
	-# XTV PVR Services needs to call XMW_CONN_FreeConn() for releasing the connection. Once the connection is released,
	X48_CONN_Notify_Disconnected() is called.

	The diagram below shows the possible states and calls in a connection life-cycle. The states in yellow represent states in which
	the connection may exist. The states in blue represent function calls, and not actual states of the connection. Each function
	called can return either #XSTATUS_OK, indicating that the action was fulfilled synchronously, or #XSTATUS_ASYNCHRONOUS, indicating
	that the action will be fulfilled asynchronously, and the notification function will be called after the action is fullfilled.
	Arrows in purple indicate function calls by XTV PVR Services. Other arrows indicate notification functions called by the middleware.
	The notification functions may be called by the middleware also in case of an error when the connection is connected or running,
	unsolicited by the XTV PVR Services.

	@image html connection_life_cycle.gif "Connection life-cycle state machine"

 	@section connection_scenarios XConnection Scenarios
	The following sections show the behavior of the xconnection during background recording, when a recording is pending, and
 	during playback.

	@subsection background_recording_scenario Background Recording Scenario
	The figure below illustrates the course of events that occurs during a background recording. It assumes an asynchronous system
 	where all parts of the process work smoothly and there are no interruptions in the process.

	@image html bg_recording_scenario.gif "Background Recording Scenario"

	The background recording flow is as follows:

	-# XTV PVR Services calls XMW_CONN_Configure() with a requested source and destination. The middleware returns an
 	#XSTATUS_ASYNCHRONOUS result.
	-# The middleware calls the notification X48_CONN_Notify_Connected() with an xconnection and a #XCONN_CONNECT_RESULT_OKAY status,
 	to indicate that the returned xconnection has been configured successfully. See the @ref pending_connection_scenario  if the
 	XMW_CONN_Configure() function does not succeed, due to a pending xconnection.
	-# XTV PVR Services calls XMW_XCONN_EVENT_Monitor() for receiving information regarding the currently broascast program on the
 	record connection.
	-# The middleware calls X48_XCONN_EVENT_Notify_Status() with #XCONN_EVENT_STATUS_NEW_EVENT, as soon as information regarding
 	the currently broadcast event on the connection is acquired.@n
	Whenever information for the currently broadcast event is available, the middleware asynchronously delivers that information by
 	calling X48_XCONN_EVENT_Notify_Info(), either from the EIT Present/Following data (which is the preferred option) or by other
 	means of obtaining such information.@n
	If linked information is available, the middleware asynchronously delivers it to XTV PVR Services by calling
 	X48_XCONN_EVENT_Notify_LinkedInfo().
	-# XTV PVR Services calls the XMW_CONN_Run() to start recording the desired program on the xconnection. The middleware
 	returns an #XSTATUS_ASYNCHRONOUS result.
	-# The middleware calls the X48_CONN_Notify_Running() notification with #XCONN_RUN_RESULT_OKAY to indicate that recording has
 	actually started.
	-# Whenever the currently broadcast program changes, the middleware asynchronously calls X48_XCONN_EVENT_Notify_Status() with
 	#XCONN_EVENT_STATUS_NEW_EVENT.
	-# When the recorded event ends, XTV PVR Services calls the XMW_CONN_Stop() in order to stop the recording. The middleware
 	returns an #XSTATUS_ASYNCHRONOUS result.
	-# The middleware asynchronously calls the X48_CONN_Notify_Stopped() with #XCONN_STOP_RESULT_OKAY once the recording has actually stopped.
	-# XTV PVR Services calls the XMW_CONN_FreeConn() in order to free the system resources that have been used for recording
 	the program (i.e., to free the xconnection).

  @subsection pending_connection_scenario Pending Connection Scenario
	The figure below illustrates the course of events that occur when a connection is pending. It assumes sunny side performance.
 	The difference between the behavior of an asynchronous and a synchronous system is noted where relevant.

	@image html pending_connection_scenario.gif "Pending Connection Scenario"

	The pending connection flow is as follows:

	-# XTV PVR Services calls XMW_CONN_Configure() to request a new connection, supplying a source and destination.
	-# One or more of the resources is already occupied (i.e., it is presently configured to an active xconnection).
	-# For asynchronous systems:@n
	The middleware asynchronously calls the X48_CONN_Notify_Connected() notification with an xconnection and a
 	#XCONN_CONNECT_RESULT_WARN_PENDING status to indicate that the returned xconnection is not active and has a pending status.@n
	For synchronous systems:@n
	The middleware synchronously returns the status #XSTATUS_IN_USE to indicate that the returned xconnection is not active and has
 	a pending status.
	-# When XTV PVR Services finishes using the occupied resource, XTV PVR Services calls XMW_CONN_FreeConn() for the relevant
 	xconnection.
	-# Once the previously occupied resource is free, the pending xconnection is configured, and its status becomes active.
	-# The middleware calls the X48_CONN_Notify_Connected() notification with the xconnection and an #XCONN_CONNECT_RESULT_OKAY status,
 	to indicate that the xconnection configured successfully.

	@subsection playback_Scenario Playback Scenario
	The figure below illustrates the course of events that occur during playback of a recorded stream. It assumes a sunny side
 	playback scenario for an asynchronous system.

	@image html playback_scenario.gif "Playback Scenario"

	The playback flow is as follows:

	-# XTV PVR Services calls XMW_CONN_Configure() with a relevant source and destination. The middleware returns an
 	#XSTATUS_ASYNCHRONOUS result. In platforms that use the new XMW_CONN_ConfigConn() API, it is possible to set initial speed
	and position at this point.
	-# The middleware calls the notification X48_CONN_Notify_Connected() with the xconnection and a #XCONN_CONNECT_RESULT_OKAY
 	status, to indicate that the returned xconnection has been configured successfully. See the @ref pending_connection_scenario
 	if the XMW_CONN_Configure() function does not succeed due to a pending xconnection.
	-# XTV PVR Services calls the XMW_CONN_Run() to start playback of the desired program on the xconnection. Before the
 	XMW_CONN_Run() function call, it is possible to call XMW_CONN_SetPosition() and XMW_CONN_SetSpeed() with the desired value
 	for the xconnection.
	-# The middleware calls the X48_CONN_Notify_Running() notification to indicate that playback has actually started.
	-# When the program ends, the middleware calls X48_CONN_Notify_Eof() notification with #XEOF_POSITION_END.
	-# XTV PVR Services calls the XMW_CONN_Stop() in order to stop the playback. The middleware returns an
 	#XSTATUS_ASYNCHRONOUS result. Alternatively, to run this playback again, the application can call (via XTV PVR Services)
	the following functions for the same xconnection: XMW_CONN_SetPosition() with the position_milli parameter set to zero,
 	followed by XMW_CONN_SetSpeed() with the speed set to 1000.
	-# The middleware calls X48_CONN_Notify_Stopped() once the recording has actually stopped.
	-# XTV PVR Services calls XMW_CONN_FreeConn() in order to free the system resources that have been used for playback of
 	the program (i.e., to free the xconnection).

*/

/*---------------------------------------------------
   setup main page
   --------------------------------------------------*/
/** @defgroup x48_setup Setup Interface

	The middleware uses the following functions for global definitions of the following track selections: preferred audio, subtitle,
 	closed captions. For recording, the middleware records as many of the specified language tracks as possible. For viewing, the
 	middleware plays the first language it finds that occurs both in the language list and in the stream. @n@n

	In the DVB-SI implementation, the preferred languages are prioritized in a chain of 3-letter language codes, where the chain
 	contains up to five preferred
 	languages. Each unit in the chain is a 3-letter language code in compliance with the DVB standard. This enables the middleware
 	to take the first language. In the event that this language is not available, the next one in the chain is taken. Implementation
 	may be different on other platforms.@n@n

 	There is also support for specifying EPG-language-related information for use in systems where the EPG needs to support more
	than one EPG language. This interface supplies the MW with the relevant data that will enable it to retrieve event information
 	based on the specified data.@n@n

@if INTERNAL_DOC
	These functions are intended to support the application via
	<a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT037K.chm"> XT-T037, XTV: XTV Application Interface to XTV PVR Services  </a>.
@endif
   */

/*---------------------------------------------------
   xconn event main page
   --------------------------------------------------*/

/** @defgroup x48_conn_event XCONN EVENT

	The XCONN_EVENT interface is used for passing information between the middleware and XTV PVR Services regarding the currently
 	broadcast event on the service for which the connection is tuned. Precise timing of events is necessary for PVR functionality.
	See also @ref sems_and_xconn_event.

	@section event_acquisition_scenario  Event Acquisition Scenario
	In the current recording model, the same recording may continue over more than one event. The XCONN_EVENT mechanism notifies
 	XTV PVR Services whenever a new event begins, and supplies XTV PVR Services with information for that event.@n@n

	The XCONN_EVENT mechanism notifications work as follows:

	-# XTV PVR Services requests XCONN_EVENT monitoring by calling XMW_XCONN_EVENT_Monitor() for a recording xconnection.
	-# As soon as the middleware acquires information regarding the current event running on this xconnection, it will notify XTV
 	PVR Services, calling X48_XCONN_EVENT_Notify_Status() with the status #XCONN_EVENT_STATUS_NEW_EVENT and the locator of the
 	current event.
	-# When event schedule information is available, the middleware will notify XTV PVR Services by calling X48_XCONN_EVENT_Notify_Info()
 	and X48_XCONN_EVENT_Notify_LinkedInfo() (if relevant).
	-# Steps 2 and 3 are repeated whenever a new event begins on that xconnection.

	In systems where the most accurate event information is present/following information, and such information is available for
 	the service being recorded, the middleware sends the event change notification
 	and information according to the present/following information. @n@n

	Otherwise, the middleware will send the event change notification and information according to the schedule information (e.g.,
 	on DVB systems, the information obtained from the EIT Schedule) for that channel. @n@n

	All data that is to be received via the XCONN_EVNET interface is assumed to be available in-band or to be cached in the STB.

	If neither present/following nor schedule information is available, the middleware calls X48_XCONN_EVENT_Notify_Status() with
 	status #XCONN_EVENT_STATUS_ERROR_NO_INFO.

	@section xconn_event_usage XCONN_EVENT Usage
	XTV PVR Services can obtain the following information from the XCONN_EVENT mechanism:

	- Identification of the program currently broadcast on the service the connection is tuned to
	- Additional information pertaining to the currently broadcast program
	- Programs that are linked to the currently broadcast program
 	- Additional information pertaining to the linked programs

	XTV PVR Services can request XCONN_EVENT monitoring at any time. In a booked recording, the information is used for deciding
 	when to start and end streaming. In a Review Buffer recording, the information is used for management of the SFRB mechanism
 	and for storage. It is the responsibility of XTV PVR Services to ask for XCONN_EVENT monitoring once tuning has been performed.
*/

/*---------------------------------------------------
   SEMS main page
   --------------------------------------------------*/
/** @defgroup x48_sems Schedule Event Monitoring Services (SEMS)

	The Program Scheduler and Catalog (XTV PVR Services) tracks event timing changes to enable the subscriber to view or to
 	record programs. XTV PVR Services lists booked events in the middleware's Schedule Event Monitoring Services (SEMS). The XTV
 	PVR may request the SEMS mechanism to monitor changes to start time and duration of the events, to acquire information
 	transmitted in the broadcast stream for that event (e.g., name, genre), or for the service on which the event is transmitted,
 	or to do both. The information acquisition option is used by the XTV PVR Services for supporting automatic booking done by
 	clients other than the EPG (e.g., Series Engine). Such clients have an event locator and start time but do not have the rest
 	of the event information, such as name and genre. @n@n

	The SEMS notifies XTV PVR Services when one of the following changes occurs:
	- An event time changes.
	- An event that is not supposed to appear in the event list does appear.
	- An event that is supposed to appear in the event list fails to appear.
	- An event end time changes, i.e., a duration change.
	- Information for the event (or for the service) has been acquired.

	@section event_schedule_information Event Schedule Information
	Digital TV streams usually contain event schedule information for several subsequent days of programming. Sometimes this
 	information is sent on a particular transponder (requiring the use of a tuner) and sometimes it is sent on all transponders
 	(and is available on whatever transport the tuner happens to be tuned to). In some systems, the information is sent with a
 	high repetition rate on one transport and at a slow repetition rate (trickle) on all other transports. In some systems,
 	the weekly schedule is sent on one transport and only the next few hours are sent on all other transports. The middleware needs
	to support gathering of information when the information is available, in all such systems.

	@section changes_to_inforamtion Changes to Event Schedule Information
	EPGs that support reminders and XTV systems that support scheduled recording work better if a mechanism is in place to note
 	changes to event schedule times. For example, if two programs scheduled for the same time are booked for recording and one
 	of them is then postponed, the system should be able to recognize this and record both of them. Similarly, if a program has
 	been delayed and this delay creates a conflict, the system should be able to invoke its conflict resolution algorithm.@n@n

	Programs are more likely to be postponed than moved to an earlier time. Postponements are most often due to the overrunning
 	of live events (e.g., sports overtime) and occur close to the time of postponement. Therefore, it is most essential to be
 	able to identify changes of schedule event times for events of interest occurring in the next few hours.

	@section booked_events Booked Events
	Events that have been booked in XTV PVR Services need to be monitored for scheduling changes. XTV PVR Services registers
 	these events in the SEMS of the middleware to obtain updated scheduling information dynamically.@n@n

	After XTV PVR Services receives an SEMS notification, it invokes a looping algorithm to retrieve all the events whose schedules
 	have changed. This monitoring continues until programs whose schedules have been updated are identified. XTV PVR Services
 	uses the program information it has collected from the middleware in order to provide and use precise schedule information
 	for tuning and displaying the associated content.

	@section sems_and_xconn_event SEMS and XCONN EVENT mechanism
	There are two interfaces used by the XTV PVR Services for obtaining event information: @n
	- The @ref x48_sems interface @n
	- The @ref x48_conn_event interface @n@n
	Each has its own distinct purpose. The SEMS interface is intended primarily to monitor schedule changes for booked events that are not yet recording,
 	as well as
	to supply event information on such events. The SEMS interface doesn't expect the information to be available in-band or within
	any defined time. @n@n

	The XCONN_EVENT interface is intended for use at record time, for the XTV PVR Services to obtain information
	regarding the @b current event on a recording xconnection. This information is required for the event, regardless of whether or not it
	was already booked in the XTV PVR Services. The information is expected to be available in-band with the recording, and to be
	received within a short time from when it was requested, or from when the current event changed.

	@section sems_scenario SEMS Scenario
	The following scenario illustrates the interaction between the SEMS and XTV PVR Services:

	-# XTV PVR Services calls the XMW_SEMS_MonitorOn() function to specify an event that is to be added to the SEMS for monitoring.@n
	If XTV PVR Services requests that the event be monitored for time changes, it sets the #XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE
 	monitor type flag.@n
	If XTV PVR Services wishes to acquire information for the event, it sets the #XSEMS_MONITOR_TYPE_EVENT_INFO monitor type flag,
 	alternatively, it may set the #XSEMS_MONITOR_TYPE_SERVICE_INFO for obtaining service-related information.@n
	XTV PVR Services provides an event_ref #XLOCATOR, and a nominal schedule (start time and duration). The function returns the
 	middleware's #MW_SEMS_HANDLE tag of the event.@n
	-# Whenever the middleware detects an SEMS change on a monitored event for which such monitoring was requested, or the middleware
 	has information available for an event for which information was requested, it calls the XTV_SEMS_Notify_Changed() notification.@n
	-# XTV PVR Services calls the XMW_SEMS_GetChangedEventInfo() function in a loop in order to deal with all events that have
 	changed in the SEMS, including events for which information has become available; for such events, the change reason is
 	#XSEMS_CHANGE_EVENT_INFO_AVAILABLE or #XSEMS_CHANGE_SERVICE_INFO_AVAILABLE. This loop continues as long as the
	pMw_event_handle is not #MW_SEMS_HANDLE_INVALID. For more details, see the psuedo code for @ref get_event_changed_loop below.@n
	-# XTV PVR Services performs the following action as long as the mw_event_handle is not #MW_SEMS_HANDLE_INVALID (i.e., during
 	the loop):
		- Estimates the nature of the change
		- Updates the SEMS and XTV PVR Services' catalog accordingly.@n
	-# For events for which information was requested, once the event information has been acquired by XTV PVR Services, the middleware
	is not required to continue searching for information for that event. That event will not be returned again when calling
 	XMW_SEMS_GetChangedEventInfo(), unless its information has changed.

	Whenever XTV PVR Services needs to do so, it calls the XMW_SEMS_MonitorOff() function to specify the event whose
 	monitoring in the SEMS should be stopped and removed from the SEMS.

	@subsection get_event_changed_loop Get Changed Event Loop
	The pseudo code for the changed event loop in this process is as follows:
	@code
	do{

		MW_SEMS_GetChangedEventInfo (&handle,...);

		if (handle!= MW_SEMS_HANDLE_INVALID){
    		update SEMS and CATALOG
		}

	}while (handle!= MW_SEMS_HANDLE_INVALID);

	@endcode
   */

/*---------------------------------------------------
   time service main page
   --------------------------------------------------*/
/** @defgroup x48_time Time Services

	The middleware supplies functions for obtaining time and local time information. In addition, there is notification when the
	STB has the current time available.
 */


/*---------------------------------------------------
   alarm service main page
   --------------------------------------------------*/
/** @defgroup x48_alarm Alarm Services

	The middleware supplies alarm services for the XTV PVR Service, that enable setting an alarm for a specific time.@n@n

 	Time may not be consistent between different transponders in most systems. It is the responsibility of the middleware
 	to manage time conflicts, and to ensure that both the alarm and the XMW_TIME_GetCurrent() function operate as
 	expected. For example, time can only increase; it cannot regress.
 */

/*---------------------------------------------------
   led main page
   --------------------------------------------------*/
/** @defgroup x48_led LEDs

	In the XTV environment, LED management is the responsibility of both XTV PVR Services and the middleware. The XTV PVR Services
	may request LED functionality from the middleware. Additional LEDs and LED modes are optional and may be customized per
 	manufacturer to accommodate specific LED designs.

	*/

/*---------------------------------------------------
   program main page
   --------------------------------------------------*/
/** @defgroup x48_program Program

	The program interface provides several methods for accessing data from the disk and for manipulating it, including the
 	ability to cut part of a file or to cut part of the file and store it as a new file.

	@section time_offsets_file Time Offsets within the File
	For a file that has been cut, the file duration and playback position are measured in the same manner as in the original
 	file (i.e., as if the file had not been cut). Once a part of the file is stored as a new file, the duration and position
 	values of the new file are reset and the 0 position is set to the beginning of the new file. However, the file size in bytes
 	is always reported as the actual size of the file.

	@subsection time_offsets_examples Examples
	If a file has been recording for 2 hours, and the first 1.5 hours of the file has been cut (and either stored as a new file
 	or completely removed), the duration of the file is reported as 2 hours and not as 0.5 hours.@n@n

	During playback, if the current offset is 15 minutes from the end, the playback position is reported as 1 hour 45 minutes
 	and not as 15 minutes.
	*/

/*---------------------------------------------------
   CA functionality main page
   --------------------------------------------------*/
/** @defgroup x48_ca CA Related Functionality

	This section details CA related functionality which is supplied by the middleware. This functionality can be divided into:

	- Passing notifications from the CA system to the XTV PVR Services
	- Performing some specific CA actions or queries; those actions or queries may be performed either by the middleware or directly
	from the XTV PVR Services to the CA system, depending on the specific system.
  */

/*---------------------------------------------------
   Running Stages main page
   --------------------------------------------------*/
/** @defgroup x48_init Running Stages

 This section details the MW functionality for notifying XTV PVR Services on system startup stages.
 */

/*---------------------------------------------------
   Miscellaneous main page
   --------------------------------------------------*/
/** @defgroup x48_misc Miscellaneous

	This section details miscellaneous functionality which is supplied by the middleware, such as:

    - Instructing XTV PVR Services to perform ordered shutdown to avoid losing data when the STB needs to be restarted
	- Notifying XTV PVR Services when application starts or terminates running
	- Supplying information about platform capabilities
	- "Warm" restart of the STB
	- Services for debug information printout
  */
/*---------------------------------------------------
   Deprecated main page
   --------------------------------------------------*/
/** @defgroup x48_deprecated Deprecated APIs

	This section contains definitions and functions which have been replaced by a newer API. Those definitions and functions are
	retained for backwards compatibility only. The definitions and functions are detailed according to the original modules they
	used to belong to.
*/

/** @ingroup x48_deprecated
    @defgroup x48_init_deprecated Running Stages

	This section contains running stages functions that were replaced by a more general function.
 */


/*---------------------------------------------------
  main page
  --------------------------------------------------*/
/** @mainpage Introduction

	@image html XTV.gif

	@section introduction Introduction to the Interface

	This API describes the interface between the following software components:@n
	- XTV PVR Services
	- Middleware

	For general definitions used in this interface see @ref xtv_general_defs. @n
	For middleware-specific definitions used in this interface see @ref xtv_mw_defs. @n

	The interface is divided into the following submodules:@n
   	- @ref x48_locators for manipulating the #XLOCATOR descriptor
	- @ref x48_connections for managing xconnections
   	- @ref x48_setup for managing configuration of the middleware
   	- @ref x48_conn_event for retrieving information regarding the current event on a recording xconnection
   	- @ref x48_sems for monitoring event schedule changes and obtaining information for such events
   	- @ref x48_time for providing basic time services
   	- @ref x48_alarm for providing timer functionality
   	- @ref x48_led for providing LEDs functionality
   	- @ref x48_program for manipulating data recorded on the disk
   	- @ref x48_ca for supplying CA-related functionality
   	- @ref x48_init for managing running stages of the XTV PVR Services functionality
   	- @ref x48_misc functionality supported by the middleware

@if INTERNAL_DOC
	Refer to Figure 1 in document no. <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT049.pdf"> XT-T049 </a> for an overall view
 	of the XTV software components in the STB and the interfaces between them.@n
@endif

	The interface includes two mechanisms, implemented as service functions and notification functions. XTV PVR Services calls
 	service functions (referred to as functions) that are implemented by the middleware. All function names begin with "XMW_". @n

	The middleware calls notification functions (referred to as notifications) to inform XTV PVR Services of statuses and changes
 	occurring in the middleware. All notification names begin with "X48_".@n

	The communication is handled in this manner to accommodate the differences in coding forms and software storage between
 	these two components.@n


	@section scope Scope
	This API describes the interface between XTV PVR Services and the middleware (television core) in a digital broadcasting
 	system. It describes the communication and interaction between these components to provide core XTV functionality in the STB.
 	The XTV PVR Services module uses this interface for the following purposes:
	-#	To retrieve from the middleware:
		- Basic and extended program information
		- XTV File System functionality
		- Event monitoring (time-change) and other event information
		- Notifications and information regarding the currently broadcast event during a recording
		- Information related to CA functionality
		- Alarm functionality @n@n
	-#  To provide requests to the middleware for stopping and starting the following:
		- Recordings
		- Playback
		- Live viewing

	This API is intended for developers implementing the core functions for XTV.@n

	@section project Project

	This version of the API is relevant for the following projects:
	- Sky+ Phase 4.5
	- Sky+ pVOD (Phase 5)
	- Dual Sky+ @if NOT_SKY_SPECIFIC
	- Foxtel Phase 2
	- DIRECTV R15 Launch
	- DIRECTV HR16
	- DIRECTV Latin America Launch
	- DIRECTV H20 (non-PVR version)
	- HOT Phase 2
	- NCU projects (SkyLA, YES, SkyLife) Phase 2.2
@endif

    Some features may not be available for some of the projects. Also, some of the projects are currently under development
 	and may have some minor additions to this API, which are not documented here.

@if INTERNAL_DOC
	@section related_documents Related Documents
	- <a HREF="http://isapps.il.nds.com/ndsdocs/DI/DIT039.pdf"> DI-T039, XTV for DIRECTV: XTV CA Scenarios and Sequences  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/n3/n3t008.pdf"> N3-T008, Jupiter Verifier: Verifier-IRD Interface: Extended Functionality  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/SY/SYT431C.pdf"> SY-T431, Sky+ Review Buffer Design  </a>
    - <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT037K.chm"> XT-T037, XTV: XTV Application Interface to XTV PVR Services  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT042.pdf"> XT-T042, XTV File System API  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT049.pdf"> XT-T049, XTV Software Architecture in the STB  </a>
@endif

	@image html ndslogo.gif

	@section document_info Documentation Information and Copyright
	Document Information and Copyright    @n
	Document Title: XTV: XTV Services (Program Scheduler & Catalog) Interface to TV Core   @n
	Document Number: XT-T048     @n
    Release: K  @n
	Release Date: September 10, 2006  @n
	Owner: Sara Novogrodsky  @n
	Writer: Mordechai Brown   @n
	Classification: Confidential    @n
	Restricted to: NDS Employees Only  @n
	(c) NDS Limited 2006. All rights reserved. @n@n

	This help file and the information contained in it is confidential and the property of NDS Limited. The technologies herein may be the subject of patents pending and granted or other similar protection. This document must not be used for commercial purposes other than your own internal discussions nor copied, disclosed, reproduced, stored in a retrieval system or transmitted in any form or by any means (electronic, mechanical, photocopying, recording or otherwise) or otherwise used, whether in whole or in part except in accordance with the prior written agreement of NDS Limited. NDS Limited reserves the right to request the return of this document at any time and any copies thereto. NDS Limited standard terms and conditions apply unless specific supply terms have been mutually agreed in writing.

*/

#ifdef INTERNAL_DOC

/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page changes Changes from the Previous Release
		This page details the changes made since the previous release of this interface.
        @section changes_version_k Changes For Version K
        Added support for:
		- Supplying more parameters to the MW at connection configuration time
        - Explicit requests to notify of disappeared events when they reappear
        - Ordered shutdown of XTV PVR Services initiated by the MW
        - Supplying information on whether a program exists on the disk

        @subsection version_k_additions Additions
        - #XCONN_CONFIG_TYPE enumeration
        - #XCONN_CONFIG_INFO structure
        - #XSEMS_MONITOR_TYPE_EVENT_REAPPEARED definition
        - XMW_PROGRAM_IsExist() function
        - XMW_CONN_ConfigConn() function
        - X48_XTVServicesMWShutdown() and XMW_XTVServicesMWShutdownComplete() functions

        @subsection version_k_modifications Modifications
        - None.

        @subsection version_k_removals Removals
		- None.
	*/

#endif



