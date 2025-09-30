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
 \Purpose: 37 catalog part documentation data - used for automatic creation of documentation.
\*****************************************************************************/
/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x37_ctlg_doc.h
 	@brief Contains the documentation for the catalog part of the XT-T037 API */
/** @file x37_ctlg.h
  	@brief Catalog part of XTV Application to XTV Services Interface definitions. */
/** @cond XTVSER_CONFIG_PROJECT_SKY_PLUS
 	@file /sky/x37_ctlg_proj.h
  	@brief Catalog part of XTV Application to XTV Services Interface Sky+ specific part
	@endcond */
#undef _X37_PROJ_H_
/** @cond XTVSER_CONFIG_PROJECT_DIRECTV
 	@file /directv/x37_ctlg_proj.h
  	@brief Catalog part of XTV Application to XTV Services Interface Sky+ specific part
	@endcond */
#undef _X37_PROJ_H_
/** @cond XTVSER_CONFIG_PROJECT_FOXTEL
 	@file /foxtel/x37_ctlg_proj.h
  	@brief Catalog part of XTV Application to XTV Services Interface Sky+ specific part
	@endcond */
#undef _X37_PROJ_H_
/** @cond XTVSER_CONFIG_PROJECT_MOR
 	@file /mor/x37_ctlg_proj.h
  	@brief Catalog part of XTV Application to XTV Services Interface Sky+ specific part
	@endcond */
#undef _X37_PROJ_H_
/** @cond XTVSER_CONFIG_PROJECT_HOT
 	@file /hot/x37_ctlg_proj.h
  	@brief Catalog part of XTV Application to XTV Services Interface Sky+ specific part
	@endcond */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/


/*---------------------------------------------------
   catalog main group
   --------------------------------------------------*/
/** @defgroup x37_catalog XCATALOG
  	This section describes the various functions that the application calls in order to book programs into XTV Services,
  	and to manage these bookings. A catalog is used to access the bookings, and consists of a list of programs filtered and sorted
  	according to a given criteria.@n@n

  	This section also includes the enumerations used by the XCatalog functions. The scenarios included illustrate how the catalog
   functions may be used by the application to book a program, to query the program database, and to modify the database.@n

	@if NOT_SKY_SPECIFIC
	@section psclite  PSCLite
 	This PSCLite is part of the EPG Services component (EPGS) used in DirecTV A3 H20 STB (a non-DVR STB). Conceptually the
 	component implements XTV specification for diskless STB. The concept of recording is replaced in this component with autotune
 	and all irrelevant functionality (such us pushing events to the disk) is not supported by the component. The PSClite
 	subcomponent provides Catalog functionality and responsible also for the conflicts, schedule changes and timer notifications
 	to the EPG. Notifications are sent for reminders and for begin and end of autotune events. The PSCLite component does not
	perform the actual tuning for the autotune events. The actual tuning is the responsibility of the application.
	@endif

	@section catalog_notifications XCATALOG Notifications
	- #E_XCATALOG_NOTIFY_PROGRAM_DELETED
	- #E_XCATALOG_NOTIFY_PROGRAM_ADDED
	- #E_XCATALOG_NOTIFY_PROGRAM_UPDATED
	- #E_XCATALOG_NOTIFY_PROGRAM_RECORD_START
	- #E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP
	- #E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL
	- #E_XCATALOG_NOTIFY_PROGRAM_REMINDER
@if NOT_SKY_SPECIFIC	- #E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_START
	- #E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_STOP @endif

 	@section catalog_scenarios Catalog Scenarios
	The following scenarios illustrate the basic interactions between the application and XTV Services regarding catalog functionality.
	- @ref booking_scenario
	- @ref planner_Scenario
	- @ref resume_scenario
	- @ref upgrade_sky_scenario
@if NOT_SKY_SPECIFIC	- @ref upgrade_dtv_scenario @endif
	- @ref pfd_scenario
	- @ref ippv_deletion_scenario
	- @ref fg_to_bg_scenario

*/

/*---------------------------------------------------
   catalog operations group
   --------------------------------------------------*/

/** @ingroup x37_catalog
	@defgroup x37_catalog_operations Catalog Operations
	This section details operations that may be performed on the entire catalog. @n
	In order to optimize the use of resources within the STB and to improve performance, the catalog list is linked (rather than
	copied) directly to the program database. Changes to programs performed on one particular catalog are directly propagated
	to all open catalogs. We recommend that the application open the catalogs it needs during initialization.@n@n

	@section catman Managing a Catalog
	A catalog is opened by calling XCATALOG_Open(), which creates a new catalog containing all the programs in the program database
	sorted according to start time. It returns a handle to the newly opened catalog. When the application wishes to release
	the catalog resource, it should call XCATALOG_Close(). @n@n

	A catalog can then be filtered or sorted using XCATALOG_FilterSortType(). This function filters and sorts the
	catalog according to the given requests. The filter and sort options are given int the section @ref x37_catalog_filter_sort,
 	which contain a predefined list of possible filtering and sorting rules. The exact implementation of
	these rules may be project dependent. As explained above, the catalog is updated automatically whenever there is a
	change to the program database, so there is no need to refresh the catalog. @n@n

	A catalog may be connected to a specific client by calling XCATALOG_SetClient(). When the catalog is connected to a client,
	all the operations performed using the catalog handle are assumed to be performed by the connected client.@n@n

	Functions for locking and unlocking the catalog are supplied. For example, the application may use locks when updating several
	interdependent fields, or when iterating the catalog. However, since these functions lock the entire catalog,
	we recommend that applications minimize use of the locking mechanism.@n@n
*/


/** @ingroup x37_catalog_operations
	@defgroup x37_catalog_filter_sort Catalog Filters and Sorts
	This section lists possible filtering and sorting options for the catalog. Note that some of the options are only available per
	specific project.
 */
/*---------------------------------------------------
   catalog search operations main page
   --------------------------------------------------*/

/** @ingroup x37_catalog
	@defgroup x37_catalog_search_operations Search Operations on a Catalog
	Searches for a given program may be performed using one of the following criteria: @n@n

	- The index of the program within the catalog.
	- The ID of the program.
	- The locator of the program from the schedule, which is a combination of both an event locator and the estimated broadcast
		time of the program. It is assumed that the locator is unique within a given catalog. If this is not the case, then XCATALOG_FindByRefAll()
		should be used.
	- Previous or next items from a given item in the catalog.
	- First and next items according to a given sort criteria.
	- First and next items according to a given string property criteria.
	- Recordings that belong to a specific destination (i.e. foreground recordings that were booked by an application that is associated with the given
	  destination).
*/

/*---------------------------------------------------
   catalog program operations main page
   --------------------------------------------------*/
/** @ingroup x37_catalog
	@defgroup x37_catalog_prog_operations Program Operations
	This section describes the program operations on a specific program in a catalog. When a program is booked into the
	catalog, it is given a persistent ID that is unique per item (i.e. it is never used again). Instead of using the
	ID, access to programs is achieved using a program handle in order to provide quick access to the catalog.
	This program handle is obtained either at booking time or via @ref x37_catalog_search_operations.

	@section booking Booking a Program
	A client may add a program in one of the following ways:@n@n

	- By booking a program from the TV schedule, using the event locator and the program start time - XCATALOG_AddItem().
		The application should specify whether the event is booked for recording, for a reminder, or for neither (not both). It
		is also possible to specify whether the event is a foreground recording.
	- By booking a time slot for recording (aka "manual recording"), using the service and the slot start time and duration -
		XCATALOG_AddManualItem(). The application may set a recurrence value for such a program.
	- By booking a program from an existing review buffer entry, and setting the review buffer content to be saved via XCATALOG_AddItemFromRB().
		The program is automatically set as a foreground recording.
	In addition, a program may be added automatically by XTV Services, e.g. review buffer items. @n@n

	See @ref booking_scenario

	@section change_process Change Process for a Program
	In some cases the application may prefer to enable a "temporary change" to a program. For example, it may need to check if a
	newly booked program is causing any conflicts, and only commit the new program when there are no conflicts.
	In order to allow this conditional behavior, the application can call XCATALOG_StartProcess() before making such a change.
	In the case of a new booking, this function is called automatically, therefore the application does not need to call it. @n@n

	The application can then perform the changes, and any other operations (e.g. conflict check). After the process ends, the
	application should call XCATALOG_FinishProcess() to either commit the changes or rollback. If a change has been applied to
	many programs, the application can call XCATALOG_FinishProcessAll() in order to commit or rollback all the changes for any
	program/s that have an "open" status within the catalog.

	@note The rollback mechanism for properties is currently supported only for the following changes:
	@par
	- Upgrading a reminder for recording
	- "Downgrading" a future recording for a reminder or a "ghost event"
	- Resuming a partially recorded event
	- Changing recording extensions
	- Changing a foreground recording to become a background recording.

	@section delete Program Deletion
	The application should call XCATALOG_CommitDeleteItem() to delete a program. This function deletes the
	program from the catalog, and the file associated with that program. If the program is currently recording, this function
 	stops the recording. If playback is in progress, the function only sets the event for deletion. Actual deletion of the
 	program will take place only after it is no	longer playing or recording. In such cases, the function returns
 	#XSTATUS_ASYNCHRONOUS and the property #E_XCATALOG_PROP_IS_DELETED will be turned on.@n@n

	The actual removal of the program from the catalog is done in a different context (task) than that of the caller. So,
	depending on the specific filter used by the catalog and on real-time race condition, the program may still be present
 	in the catalog even after the call to XCATALOG_CommitDeleteItem(). @n@n

	When a program is deleted, two notifications of type #E_XCATALOG_NOTIFY_PROGRAM_DELETED are sent to the client.
	The first one is sent before the program is actually
	removed from the catalog, so that the client may access any data regarding the program. The second one is sent after
	the program had already been removed. At this point the content and its data can no longer be accessed.

	@section manrec Manual Record
	XTV Services supports manual recording of events, in which time slots are booked for recording. XTV Services also
	allows the viewer to set a frequency for the time slots, and is responsible for booking the next time slot automatically.
	For example, if the viewer books a manual record event for Sunday from 7:00 - 8:00 on channel 101 with a weekly frequency,
	the first event will be booked by the viewer. On Sunday at 7:00 when the first event begins recording, XTV Services
	automatically books a new manual record event for next Sunday from 7:00 - 8:00. XTV Services applies
	all the "schedule" data (e.g. parental rating) from the previous event in the "chain" to the newly booked event.

	@section reminder Reminders
	The application may book a scheduled event for a reminder. If an event is booked as a reminder, the application is
	notified [x] minutes before its start time (the exact value depends on application settings using XSETUP_SetTimeBeforeReminder()).
	The program for which the reminder is set is automatically deleted from the program database after it ends.

	@section reminder_upgrade Upgrading / Downgrading Reminders to Recordings
	An event booked as a reminder may be upgraded to a recording, and an event booked as a recording may be downgraded to a
	reminder. Both actions can be performed only on condition that the recording has not yet begun. There are currently two methods for performing such a change:

	- Changing the strategy flags of the event - by setting #E_XCATALOG_PROP_STRATEGY_REMIND to XFALSE and #E_XCATALOG_PROP_STRATEGY_RECORD
	to XTRUE to upgrade (and vice versa to downgrade). This process may normally work. However, if the program being upgraded
	is already a part of the review buffer, then the result of changing #E_XCATALOG_PROP_STRATEGY_RECORD to XTRUE is that the
	reminder program is deleted and the review buffer program becomes a regular program. This means that to ensure proper upgrading,
	the application needs to call XCATALOG_FindByRef() and "research" for the program. See @ref upgrade_sky_scenario.

	- Booking a new event for recording (or reminder, when "downgrading"), and setting #E_XCATALOG_PROP_TEMP to XTRUE for the reminder
	program. Copy the properties of the original program to the second one, calling XCATALOG_CopyProperties().
 	Check conflicts for the new event, and according to viewer selection, call XCATALOG_FinishProcess() for both programs - once
	with do_commit set to  XTRUE for a program the viewer wishes to keep, and with do_commit set to XFALSE for the other program. @if NOT_SKY_SPECIFIC
	This method currently works only in the DirecTV project. See @ref upgrade_dtv_scenario.@endif

	@section ghost "Ghost Events"
	The application may book or set a program as a "placeholder" - not a reminder or a recording. Such an event is
	automatically deleted from the catalog after it ends.
@if NOT_SKY_SPECIFIC
	@section cancel Flagging a Recording as Cancelled
	XTV Services supports marking of a recording as cancelled, indicating that it should be used only for "History" purposes. Such
 	entries are not set for recording or reminder, and have the #E_XCATALOG_PROP_CANCELLED set to XTRUE. It is the
    application's responsibility to remove such events to prevent them from filling the entire catalog.
@endif

@if NOT_SKY_SPECIFIC
 The process for setting (or unsetting) an event
	as "cancelled", is similar to the upgrade/downgrade process in the DirecTV project. For example, to set an event as
	"cancelled", book a new event with strategy set to 0, set the #E_XCATALOG_PROP_CANCELLED to XTRUE, copy the properties, and
 	call XCATALOG_FinishProcess() for both events. See @ref upgrade_dtv_scenario.
@endif

	@section resume Resuming a Recording
	In order to resume recording of a program that had not yet finished broadcasting, the application may set the Boolean property
	#E_XCATALOG_PROP_STRATEGY_RESUME to XTRUE. After setting this property, the application should call XCATALOG_FinishProcess()
	to resume the recording. See @ref resume_scenario.

	@section fg_to_bg Converting A Foreground Recording To A Background
	In order to convert a foreground recording to a background recording, application should call XCATALOG_StartProcess(). It should
 	then set the property #E_XCATALOG_PROP_STRATEGY_FOREGROUND to XFALSE. At this point, application may check if this change will
	cause a conflict. In order to finalize the conversion, application needs to call XCATALOG_FinishProcess(). If there is a live or
	a review buffer request that is sharing the tuner with the recording, then the application should stop those requests prior to making the
	call to XCATALOG_FinishProcess(). See @ref fg_to_bg_scenario.

	@section ppv PPV Events
	XTV Services is responsible for managing the expiration time of PPV events in the program database, and for reporting
	to the application whether the event was charged (viewed) or not. XTV Services supports managing more than one event
	per CA Service ID. This enables features such as: upgrading an IPPV from reminder to record, Formula1 events, and multiple
	bookings of the same NVOD movie. The application may query how many events are booked with the same CA Service ID by calling
	XCATALOG_GetNumSamePPVItems(). For example, when deleting a PPV program that had been purchased but not yet viewed, the
	application may cancel the purchase to prevent the viewer from being charged inadvertently. However, if there are other
	programs booked for the same CA Service ID, then the application should avoid canceling the purchase. For detailed scenario,
 	see @ref ippv_deletion_scenario.

	@section purchase_from_disk Purchase From Disk
	XTV Services supports storage of purchase packets (i.e. FECMs) at record time, to enable purchasing the content after
	it was recorded, using the data stored in XTV Services. The purchase packets are stored in the #E_XCATALOG_PROP_PURCHASE_PACKETS
	property. The #E_XCATALOG_PROP_PURCHASE_PACKET_VALID is used for determining whether there are purchase packets available or not.
	The application may use the data at any point, during or after playback, as long as #E_XCATALOG_PROP_PURCHASE_PACKET_VALID is
	set to XTRUE. For detailed scenario, see @ref pfd_scenario.

	@section expiration_policy Expiration Policy
	XTV Services supports setting a policy to be used when calculating expiration time. Expiration policy may be set by
 	setting flags in the #E_XCATALOG_PROP_EXPIRATION_POLICY which is a bitmask of the possible policies. Currently two policies
 	are supported - #F_XEXPIRATION_POLICY_IPPV for deciding expiration according to IPPV rules and #F_XEXPIRATION_POLICY_PVOD for
	deciding expiration according to pVOD rules. If both flags are turned on then the expiration time is set according to the
	minimal expiration time according to the different policies. Expiration time may be accessed by retrieving the
	#E_XCATALOG_PROP_EXPIRATION_TIME property.

	@section info_acquisition Support for Schedule Information Acquisition
	In order to simplify automatic bookings, XTV Services acquires event schedule information for future events. The
	XTV Services has a special flag that indicates whether information has already been acquired. If the booking client
	does not want XTV Services to acquire such information, it may turn on the #E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE
	property during the booking process prior to calling XCATALOG_FinishProcess() for that event. If this flag was not turned on
	by the booking client, XTV Services turns it on after acquiring the schedule information. @n@n
	Obtaining the information by XTV Services from the middleware may take some time. Therefore when the EPG client
	already has the schedule information, it should set it immediately instead of waiting for XTV Services to do so.
 	@note Until the #E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE flag or the #E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE flag is turned
 	on, the event will not be included in booking conflicts. The #E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE flag may be turned on by
	clients that supply only basic information that is required for display in booking conflict screens.

	@section program_guard_time Override Guard Time Settings
  	The application may set a "guard time" to be added to the program at the start or the end of the program in attempt to
	ensure the entire program is recorded. The value is set for all the recordings, see @ref guard_time, but it is possible
	to override those settings per specific program. Setting the property #E_XCATALOG_PROP_IS_ENABLE_GT_USE to XFALSE will
	cause the program not to have any guard time added to it, regardless of the general settings. When the property
	#E_XCATALOG_PROP_IS_ENABLE_GT_USE is set to XFALSE, it is possible to set the #E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE to
	XTRUE to ensure that guard time "automatic" mode is applied for that program, regardless of the general settings.
@if NOT_SKY_SPECIFIC
	@section recording_extensions Recording Extensions
	The application may set an individual "extension" for a program to be added to the start or the end of the program in attempt
	to ensure the entire program is recorded. For setting the extension the application will set the properties -
	#E_XCATALOG_PROP_START_TIME_EXTENSION and #E_XCATALOG_PROP_END_TIME_EXTENSION. If the application needs to check for conflicts
	before finalyzing the change of the recording extensions, it needs to do the following: Call XCATALOG_StartProcess(), set the
	property #E_XCATALOG_PROP_TEMP_REX to XTRUE, make the changes, check conflict, etc. and then call XCATALOG_FinishProcess().
	During the time when the #E_XCATALOG_PROP_TEMP_REX is set to XTRUE, the program will not start recording.
@endif

 	@section multi_lang_epg Support for Multi-language EPG
	XTV Services has added support for multi-language EPG, where the event name, channel name, and synopsis can be in different languages.
	The EPG needs to set middleware configuration data by calling XSETUP_SetMWConfig(), using the middleware proprietary configuration format.
	This data contains information for the middleware, including how to supply the different language sets.
	@if NOT_SKY_SPECIFIC
	For example, for the event name, the
	property #E_XCATALOG_PROP_EVENT_NAME contains the event name in the primary language, and the property #E_XCATALOG_PROP_EVENT_NAME_EXTENDED
	contains the event name in the other languages. The exact format is middleware specific.
 This feature is implemented today only in the HOT and Viasat projects. @endif

*/

/*---------------------------------------------------
   catalog accessing program data main page
   --------------------------------------------------*/
/** @ingroup x37_catalog
	@defgroup x37_catalog_data_operations Accessing Program Data
	The XCATALOG interface supplies functions for accessing the various properties of a program, such as name and status. All the
	properties are provided in one enumeration: #XCATALOG_PROP. The exact values of this enumeration are project specific.
	Access to these properties is obtained by calling functions according to the type of the property requested (i.e. numeric,
	string, data, Boolean).
  */

/** @ingroup x37_catalog_data_operations
	@defgroup x37_catalog_props Catalog Properties
	This section lists all program properties. Generic properties are flagged as @generic. Per-project properties are flagged
	with the relevant project name.
 */

/*---------------------------------------------------
   skip points main page
   --------------------------------------------------*/

/** @ingroup x37_catalog
	@defgroup x37_skip_points Skip Points
	This interface provides the viewer with the ability to create and use skip points. A skip point is a point in a program that
	the viewer has chosen for future reference or has a special emphasis. Skip points are measured in terms of duration from
	the beginning of the file. For example, the viewer may want to specify a scene for quick access without requiring the use
	of rewind or forward functionality. Skip points are sorted in order of their duration. @n@n
 	XTV Services also stores the position in the
	file where the playback was last stopped on any destination by using the catalog property #E_XCATALOG_PROP_LAST_POSITION.
  */

#ifdef NOT_SKY_SPECIFIC
 /** @ingroup x37_deprecated
 	@defgroup x37_catalog_deprecated XCATALOG
	This section contains XCATALOG definitions which are not in use any more.
  */
#endif

#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page x37_ctlg_changes Changes In Catalog API From Previous Releases
		This page details the changes made from previous releases.

		@section changes_version_l Changes For Release L

		@subsection version_l_additions Additions

		@subsection version_l_modifications Modifications

		@subsection version_l_removals Removals
	*/
#endif

