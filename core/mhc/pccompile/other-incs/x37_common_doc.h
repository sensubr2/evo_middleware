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
 \Purpose: 37 common documentation data - used for automatic creation of documentation.
\*****************************************************************************/
/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x37_common_doc.h
 	@brief Contains the documentation for the common part of XT-T037 API */
/** @file x37_common.h
  	@brief Common XTV Application to XTV Services Interface definitions. */
/** @file xtvtypes.h
    @brief This file contains general definitions used by XTV Services */
/** @file pseudo_tv_core.h
  	@brief Middleware-specific definitions */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/

/*---------------------------------------------------
   xpush main page
   --------------------------------------------------*/
/** @defgroup x37_push XPUSH
	The detailed API of the XPUSH component are detailed in a separate document -
 	<a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT280C.pdf"> XT-T280 - Signup Manager API  </a>. XPUSH is using the @ref x37_client
	notification mechanism for sending notifications to its clients.

	@section xpush_notifications XPUSH Notifications
	- #E_XPUSH_NOTIFY_READY

   */

/*---------------------------------------------------
   Depracated part main page
   --------------------------------------------------*/
/**
	@if NOT_SKY_SPECIFIC
	@defgroup x37_deprecated DEPRECATED APIs
	This section contains definitions and functions which have been replaced by a newer API. Those definitions and functions are
	retained for backwards compatibility only. The definitions and functions are detailed according to the original modules they
	used to belong to.
	@endif
	*/
/*---------------------------------------------------
   notifications main page
   --------------------------------------------------*/
/** @defgroup x37_notify_types XTV Services Notifications
	This section details the notifications which are sent from XTV Services to the application, using the @ref x37_client
	mechanism. */

/*---------------------------------------------------
   General Definitions main page
   --------------------------------------------------*/
/** @ingroup xtv_general_defs
	@defgroup x37_module_numbers XTV module numbers
*/
/** @ingroup xtv_general_defs
	@defgroup x37_module_error_values Module-specific error codes section
*/

#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   conflict main page
   --------------------------------------------------*/
/** @ingroup x37_deprecated
 	@defgroup x37_conflict_deprecated XCONFLICT
	This whole API had been replaced by the @ref x37_rcm API.

	The conflict interface functions describe the conflict resolution mechanism used by the application to resolve resource
	conflicts. The data used by the conflict resolution mechanism for this purpose is stored in a conflict object.

	@section conflict_types Conflict Types

	@subsection booking_conflicts	Booking Conflicts
	A predicted lack of available resources is called a booking conflict. Such conflicts may be detected immediately upon booking
   	or as a result of other viewer actions. The application may request input from the viewer to resolve the conflict. It may also prevent the
    viewer from booking or from committing the actions if the conflict is not resolved.@n@n

	<b> Tuner booking conflicts </b>@n@n
	A tuner booking conflict is reported when the catalog contains previously booked programs that:
	- Are expected to use all the tuners available in the STB at the same time as the program being booked.
	- Comply with criteria that may be project specific, such as only programs which are not "Push" content.

	@note	It is expected that the application prevents the viewer from booking events that cause a tuner booking conflict. @n@n

	<b>Disk booking conflicts</b> @n@n
	Such conflicts are reported when the program being checked is estimated to consume more than the currently available disk space.

	@subsection imm_conflicts Immediate Conflicts
	Conflicts may also arise during the regular workflow of XTV Services when it discovers that it does not have enough
	resources to complete its actions. Such conflicts are called immediate conflicts.@n@n

	<b> Tuner immediate conflicts </b>@n@n
	A lack of available tuners for performing all the tuning requests at the current time (or within a short time) is called a
	tuner conflict. A tuner conflict may occur:
		- When the schedule of a program has changed since the booking was made, and has slipped into a time reserved for another program
		- Due to automatic bookings not initiated by the viewer, or
		- Due to a live viewing request when all tuners are required for previously booked recordings.

  	Normally, XTV Services attempts to resolve the conflict internally. The only case when a conflict notification is sent to the
  	application is when the conflict resolution requires that live viewing be stopped. When possible, such notification is sent a
  	short time in advance. The exact value of that time is set per project. @n@n

	<b> Disk Immediate Conflicts </b>@n@n
	A disk immediate conflict occurs during a recording when the STB detects a lack of disk space for storing the program.
	A warning is sent from XTV Services to the application a short time before the disk runs out of space to allow the
	application to handle such a conflict.

	@section conflict_Actions	Conflict Actions

	@subsection conflict_check Conflict Check
	The application can call XCONFLICT_Check() to check whether a program is causing or is predicted to cause a conflict at a given time.

	@subsection conflict_resolution Conflict Resolution Management
	The application may use XTV Services for managing resolution of a given conflict. In order to manage a conflict
	resolution session, the application needs to call XCONFLICT_Open() for the conflicting program. This function creates a
	special catalog that contains all of the programs that conflict with the given program. The sort rule is given as a parameter
   	to the open function. The catalog can be retrieved by calling XCONFLICT_GetCatalog(). Then the application manipulates the
	program within the given catalog, in order to resolve the conflict (e.g. delete programs). It may call XCONFLICT_IsResolved()
	for checking whether the conflict is actually resolved. When the conflict resolution process ends, the application needs to
   	call XCONFLICT_Close() to free the allocated resources.

	@subsection live_prog Live Conflict Program
	To simplify the conflict resolution mechanism, XTV Services automatically adds an event to the catalog whenever
	there is a tuner conflict that involves a live connection. This event obtains a special "live" status that should be used
	only within the conflict management sessions.

	@section conflict_notification XConflict Notifications
	The following notifications are sent to the application when XTV Services detects an immediate conflict.
	- #E_XCONFLICT_NOTIFY_OCCURRED
	- #E_XCONFLICT_NOTIFY_RESOLVED

	@section conflict_scenarios Conflict Scenarios
	The following scenarios depict basic conflict scenarios:
	- @ref tuner_booking_scenario
	- @ref tuner_imm_scenario
	- @ref disk_imm_conflict

	*/
#endif


/*---------------------------------------------------
  main page
  --------------------------------------------------*/
/** @mainpage Introduction
	@section api API
	For general definitions used in this interface, see @ref xtv_general_defs. @n
	For middleware-specific definitions used in this interface, see @ref xtv_mw_defs. @n

	The XTV Services interface defines a set of high-level functionality to simplify the task of writing an XTV application.@n
	The interface detailed in this document supports the XTV-specific application functionality. The functionality is described according to the various sub-modules of the interface:@n
   	- @ref x37_catalog for accessing programs booked in XTV Services
	- @ref x37_rcm for managing resource conflicts and conflict sessions
   	- @ref x37_setup for managing the configuration of XTV Services
   	- @ref x37_pvr for managing live viewing, recording, playback and review buffer
   	- @ref x37_client for registering clients, accessing client data, and managing notifications to clients
   	- @ref x37_quota for managing partitioning of the disk to separate quotas
   	- @ref x37_keywords for managing the application database for special keywords (e.g. actor's name)
   	- @ref x37_util for miscellaneous functionality supported by XTV Services
   	- @ref x37_push for automatic booking of content
@if NOT_SKY_SPECIFIC
	Definitions and functions that were replaced by the newer functions and are retained for backwards compatibility are listed here: @ref x37_deprecated.
@endif

	@section scope Scope
	This document describes the interface between an XTV application and XTV Services in a digital set-top box (STB) that
	supports XTV<SUP>TM</SUP>. This API is subject to changes (and not only backward compatible additions). @n
	It is intended for application developers using this interface to create an XTV application that enables viewers
	to book, record, and play back programs.@n
	Extensive scenarios are provided in this document to demonstrate typical interactions between an application and the XTV PVR
	Services. The viewer's involvement is included where relevant. Complex scenarios that involve additional XTV STB components
	are beyond the scope of this document.@n
	This document covers the XTV 5 implementation phase, in which XTV Services provides the following functionality:@n
	- Booking an event for recording
	- Booking a time period for recording
	- Setting an event reminder
	- Managing bookings and reminders
	- Recording booked events
	- Recording booked time periods
	- Handling resource conflicts
	- Managing recorded content
	- Playback of recorded content
	- Purchasing of recorded IPPV content, both before and after recording
	- Pause of live content (Live Pause)
	- Booking and recording of 2 simultaneous scheduled events
   	- Recording a "review buffer" on live television, allowing rewinding into viewed content
   	- Saving content viewed live before the request to record is made (Save From Review Buffer)
	- In the Dual Sky+ project - recording 2 simultaneous scheduled events and live viewing of 2 other channels, including
		review buffer functionality on those channels.
	- Booking an event as a foreground recording.

	@note   The EPG (UI) is one case of an XTV application that interfaces with XTV Services.

	@n@note   Some of definitions and scenarios described may not be implemented yet for all projects.

	@section version Version Number
	Version number for this XT-T037 API release is <B>A</B>.

	@section project Project Applicability
	This version of the XT-T037 API is relevant for the following projects:
	- Projects that use the new @ref x37_rcm module:
		- Sky+ pVOD (Phase 5)
 		- Dual Sky+
@if NOT_SKY_SPECIFIC
		- Foxtel Phase 2

	- Projects that use the @ref x37_deprecated :
		- DirecTV R15 Launch
		- DirecTV HR16
		- DirecTV Latin America Launch
		- DirecTV H20 (non-PVR version)
		- HOT Phase 2
		- NCU projects (SkyLA, YES, SkyLife) Phase 2.2
		- Sky+ Phase 4.5
@endif

 	Some features may not be available for some of the projects. Also, some of the projects are currently under development
 	and may have some minor additions to this API, which are not documented here.

	@section related_documents Related Documents
    - <a HREF="http://isapps.il.nds.com/ndsdocs/SY/SYT431C.pdf"> SY-T431 - Sky+ Review Buffer Design  </a>
 	- <a HREF="http://isapps.il.nds.com/ndsdocs/SY/SYT750B.pdf"> SY-T750 - Sky+ 2SR - SKEVT, EIT and "Reasons"  </a>
    - <a HREF="http://isapps.il.nds.com/ndsdocs/SY/SYT806.pdf"> SY-T806 - Sky+ DUAL TV: XTV STB Software Architecture </a>
@if NOT_SKY_SPECIFIC 	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT042.pdf"> XT-T042 - XTV File System API  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT048j.chm"> XT-T048 - XTV Services Interface to TV Core  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT049.pdf"> XT-T049 - XTV STB Software Architecture in the STB  </a> @endif
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT314.pdf"> XT-T314 - Conflict Rules for Multiple Simultaneous Recordings  </a>
@if NOT_SKY_SPECIFIC	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT381.pdf"> XT-T381 - RCM for Dual TV: STB Design  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT386.pdf"> XT-T386 - Dual TV: XTV STB Software Architecture (NDS-Internal Version)  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT456A.pdf"> XT-T456 - Dual TV: RCM Use Cases & Sequences </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT478.pdf"> XT-T478 - Dual TV: PSC Detailed Design  </a>
	- <a HREF="http://isapps.il.nds.com/ndsdocs/XT/XTT280.pdf"> XT-T280 - Signup Manager API  </a> @endif

	@section document_info Documentation Information and Copyright
	Document Information and Copyright    @n
    Document Title: Sky+ pVOD: XTV Application Interface to XTV Services   @n
	Document Number: S1-T037     @n
	Release: K  @n
	Release date:  March 21, 2006 @n
	Owner:  Sara Novogrodsky @n
 			Eitan Pe'er (@ref x37_rcm)   @n
	Writer: Beth Stolper   @n
	Classification: Confidential    @n
	Restricted to: NDS Employees Only  @n
	(c) NDS Limited 2006. All rights reserved. @n@n

	This help file and the information contained in it is confidential and the property of NDS Limited. The technologies herein may be the subject of patents pending and granted or other similar protection. This document must not be used for commercial purposes other than your own internal discussions nor copied, disclosed, reproduced, stored in a retrieval system or transmitted in any form or by any means (electronic, mechanical, photocopying, recording or otherwise) or otherwise used, whether in whole or in part except in accordance with the prior written agreement of NDS Limited. NDS Limited reserves the right to request the return of this document at any time and any copies thereto. NDS Limited standard terms and conditions apply unless specific supply terms have been mutually agreed in writing.

*/

/*---------------------------------------------------
   scenarios page
   --------------------------------------------------*/
   /** @page scenarios Scenarios
	Several scenarios are described below, illustrating typical interactions between XTV Services and the application.
	@note	All the scenarios below use the UI as a sample application.

	@section booking_scenario Booking Scenario
	The figure below describes the behavior of the application with XTV Services when adding an event to the catalog.
	@image html add_item.gif "Booking Scenario"

	@section rcm_booking_scenario_cancel_other Booking Scenario - Cancel Other
	The figure below describes the behavior of the application with XTV Services when adding an event to the catalog.
	The figure also describes the behavior of the application in case of a booking conflict.
	@image html rcm_booking_scenario_cancel_other.gif "RCM Booking Scenario - Cancel Other"

	@section rcm_booking_scenario_backup Booking Scenario - Backup
	The figure describes the behavior of the application when the user decides to cancel a new
	booking that causes a conflict.
	@image html rcm_booking_scenario_backup.gif "RCM Booking Scenario - Backup"

	@section planner_Scenario Show Planner Scenario
	The figure below describes the behavior of the application when it queries the program catalog for recorded events.
	@image html show_planner.gif "Show Planner Scenario"

	@section resume_scenario Resume Recording Scenario
	The figure below describes the behavior of the application when the viewer resumes recording of an event that failed or was partially recorded.
	@image html resuming_scenario.gif "Resume Recording Scenario"

	@section upgrade_sky_scenario Upgrading Reminder To Recording Scenario (Sky+ Project)
	The figure below describes the behavior of the application when upgrading a reminder to a recording in the Sky+ project.
	@image html upgrade_sky_scenario.gif "Upgrading Reminder To Recording Scenario (Sky+ Project)"
@if NOT_SKY_SPECIFIC
	@section upgrade_dtv_scenario Upgrading Reminder To Recording Scenario (DirecTV Project)
	The figure below describes the behavior of the application when upgrading a reminder to a recording in the DirecTV project.
	@image html upgrade_dtv_scenario.gif "Upgrading a Reminder to a Recording Scenario (DirecTV Project)"
@endif
	@section fg_to_bg_scenario Converting a Foreground Recording to a Background Recording Scenario
	The figure below describes the behavior of the application when converting a foreground recording to a background recording.
	@image html fg_to_bg_scenario.gif "Converting a Foreground Recording to a Background Recording"

	@section pfd_scenario Purchase From Disk Scenario
	The figure below describes the behavior of the application when purchasing an IPPV event, using data stored by XTV Services at
	record time. This scenario also contains the regular purchase scenario.
	@image html purchasing_scenario.gif "Purchase From Disk Scenario"

	@section ippv_deletion_scenario Deleting An IPPV Event Scenario
	The figure below describes the behavior of the application when deleting a purchased IPPV event.
	@image html delete_ippv.gif "Deleting an IPPV Event Scenario"

	@section playback_Scenario Playback Scenario
	The figure below describes the behavior of the application with XTV Services when performing playback of an event that
	was recorded.
	@image html playback_scenario.gif "Playback Scenario"

	@section live_Scenario Live Viewing Scenario
	The figure below describes the behavior of the application with XTV Services when performing live viewing.
	@image html live_scenario.gif "Live Viewing Scenario"

	@section channel_change_Scenario Channel Change Clash Scenario
	The figure below describes the behavior of the application with XTV Services when performing a channel change that creates a conflict.
	@image html channel_change_clash.gif "Channel Change Clash Scenario"

	@section rb_Scenario Review Buffer Scenario
	The figure below describes the behavior of the application with XTV Services when recording and playing back from the review buffer.
	@image html rb_scenario.gif "Review Buffer Scenario"

	@section sfrb_Scenario Save From Review Buffer Scenario
	The figure below describes the behavior of the application with XTV Services when saving review buffer content.
	@image html sfrb_scenario.gif "Save From Review Buffer Scenario"

	@section startup Startup Scenario
	The figure below describes the behavior of the application with XTV Services when starting the application.
	@image html startup_scenario.gif "Startup Scenario"

	@section termination Termination Scenario
	The figure below describes the behavior of the application with XTV Services when the application terminates.
	@image html termination_scenario.gif "Termination Scenario"

	@section managing_rcm_conflicts Managing RCM Conflicts
	The figure below describes the behavior of the application with XTV Services when managing a conflict with the user.@n
	@see @ref channel_change_Scenario
	@image html managing_conflict_with_rcm.gif "Managing an RCM Conflict Scenario"

	@section dynamic_clash_with_live Dynamic clash with live scenario
	The figure below describes the behavior of the application with XTV Services when a dynamic clash
	arises between live viewing and scheduled recordings.
	@image html dynamic_clash_with_live.gif "Dynamic clash with live scenario"

@if NOT_SKY_SPECIFIC

	@section tuner_booking_scenario Tuner Booking Conflict Scenario (Deprecated)
	The figure below describes a booking conflict scenario.
	@image html booking_conflict.gif "Tuner Booking Conflict Scenario"

	@section tuner_imm_scenario Tuner Immediate Conflict Scenario (Deprecated)
	The figure below describes an immediate tuner conflict scenario. The viewer chooses to cancel the live viewing in favor of the
	new recording.
	@image html tuner_conflict.gif "Tuner Immediate Conflict Scenario"

	@section disk_imm_conflict Disk Immediate Conflict Scenario (Deprecated)
	The figure below describes disk immediate conflict scenario.
	@image html disk_conflict.gif "Disk Immediate Conflict Scenario"
@endif
*/
#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page changes Changes From Previous Releases
		This page details the changes made from previous releases.

		@section changes_version_k Changes For Release K
		- Revised the @ref x37_rcm section and added scenarios and explanations.
		- Changed the behaviour of deletion during playback. See @ref delete.
		- Added support for XTV Services implemented on diskless STBs (@ref psclite).
		- Added support for disk check tests.
		- Added various filter and sort functions for different projects requirements.
		- Added support for @ref program_guard_time.
		- Added support for setting record LEDS per program - @ref recording.
		- Added support for different @ref expiration_policy.
		- Modified @ref x37_quota to better support PUSH requirements
		- Added "preview" option for @ref playback.
		- Added new catalog properties required by the differnet projects.
		- Other minor miscellaneous changes

		@subsection version_k_additions Additions
		- New notifications - #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_CURRENT and #E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD_CURRENT,
								relevant only for NCU projects.
		- New notifications - #E_XRCM_NOTIFY_CONFLICT_RESOLVED and #E_XRCM_NOTIFY_CONFLICT_UPDATED.
		- New notifications - #E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_START and #E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_STOP. Relevant
								for @ref psclite implementation only.
		- New notification - #E_XPUSH_NOTIFY_READY.
		- New notification - #E_XUTIL_NOTIFY_DISK_CHECK_RESULT.
		- New reason codes - #E_XREC_WARN_REASON_CONFLICT_USER_REQUEST, #E_XREC_ERR_REASON_DISK_CHECK, #E_XREC_WARN_REASON_WRONG_TIER_TABLE.
		- New constant - #XCATALOG_EXP_DATE_DEFAULT to be used as default values to the different expiration dates in the catalog.
		- New #XEVENT_STATUS values - #E_XEVENT_REMIND_STAT_FAILED, #E_XEVENT_AUTOTUNE_STAT_TO_AUTOTUNE, #E_XEVENT_AUTOTUNE_STAT_REMINDED,
									#E_XEVENT_AUTOTUNE_STAT_AUTOTUNED, #E_XEVENT_AUTOTUNE_STAT_FAILED.
		- New flags for #E_XCATALOG_PROP_PLANNER_FLAGS property - #F_XPLANNER_FLAGS_PLANNER, #F_XPLANNER_FLAGS_ON_DEMAND_PLANNER.
		- New flags for #E_XCATALOG_PROP_EXPIRATION_POLICY property - #F_XEXPIRATION_POLICY_IPPV, #F_XEXPIRATION_POLICY_PVOD.
		- New #XPLANNER_VISIBILITY value - #E_XPLANNER_VISIBILITY_IN_TIME_WINODW.
		- New #F_XBOOKING_STRATEGY flags - #F_XBOOKING_STRATEGY_BACKGROUND_REC, #F_XBOOKING_STRATEGY_AUTOTUNE.
		- New #XFILTER_FUNC_TYPE options - #E_XFILTER_NOT_CANCELLED, #E_XFILTER_ON_DEMAND_BOX_OFFICE, #E_XFILTER_ON_DEMAND,
				#E_XFILTER_TODO_SEMS, #E_XFILTER_SERIES_LINK, #E_XFILTER_BOOKED_CURR_RECORDING, #E_XFILTER_BOOKED_RECORDED,
				#E_XFILTER_AUTOTUNE, #E_XFILTER_MANUAL_AUTOTUNE, #E_XFILTER_RECORDED_ALL, #E_XFILTER_RECORDED_NON_VIEWED,
				#E_XFILTER_VIEWED_SERIES, #E_XFILTER_VIEWED_NON_SERIES, #E_XFILTER_RECORDED_NON_VIEWED_SERIES,
				#E_XFILTER_RECORDED_NON_VIEWED_NON_SERIES, #E_XFILTER_RECORDED_ALL_SERIES, #E_XFILTER_RECORDED_ALL_NON_SERIES,
				#E_XFILTER_RECORDING_BOOKED, #E_XFILTER_RECORDED_ALL_FINISHED, #E_XFILTER_ALL.
		- New #XSORT_FUNC_TYPE options - #E_XSORT_VISIBILITY_WINDOW, #E_XSORT_BOX_OFFICE_AZ, #E_XSORT_SIGNUP_HANDLE,
				#E_XSORT_TITLE_AZ, #E_XSORT_TITLE_AZ_GROUP, #E_XSORT_TITLE_ZA, #E_XSORT_TITLE_ZA_GROUP.
		- New #E_XRECORD_MAN_FREQUENCY value - #E_XRECORD_MAN_FREQUENCY_SUN_THUR.
		- New enumeration - #XCATALOG_SAVE_FROM_RB_EXTENT.
		- New #XPVR_LIVE_STRATEGY flags - #F_XPVR_LIVE_STRATEGY_MONITOR and #F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH.
		- New #XPVR_PLAY_CONFIG_TYPE enumration.
		- New #XPVR_PLAY_CONFIG structure.
		- New #XCLIENT_MSG_GROUP groups - #F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE, #F_XCLIENT_MSG_GROUP_PVR_GENERAL,
				#F_XCLIENT_MSG_GROUP_XUTIL_EVENTS, #F_XCLIENT_MSG_GROUP_XPUSH_EVENTS, #F_XCLIENT_MSG_GROUP_EPG_APP_EVENTS,
				#F_XCLIENT_MSG_GROUP_INTERACTIVE_APP_EVENTS.
		- New quota definition - #XQUOTA_ID_NETWORK.
		- Updated and modified @ref x37_rcm structures, enumerations and definitions.
		- XCATALOG_SetMultiEventPPV() function, relevant only for NCU projects.
		- XRCM_GetTuneOptions(), XRCM_IsResolved(), XRCM_ResolutionIsJobCancelled() functions.
		- XQUOTA_IsPresent() function.
		- XUTIL_DISK_ExecuteTest(), XUTIL_DISK_AbortTest(), XUTIL_WarmBoot() functions.
		- New #XCATALOG_PROP values - #E_XCATALOG_PROP_TEMP_REX, #E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE,
				#E_XCATALOG_PROP_SCHEDULED_START_OFFSET, #E_XCATALOG_PROP_SCHEDULED_END_OFFSET, #E_XCATALOG_PROP_IS_DELETED,
				#E_XCATALOG_PROP_IS_RECORD_LED_ON, #E_XCATALOG_PROP_IS_ENABLE_GT_USE, #E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE,
				#E_XCATALOG_PROP_EXPIRATION_POLICY, #E_XCATALOG_PROP_XPUSH_BITS, #E_XCATALOG_PROP_PVOD_EXPIRATION_TIME,
				#E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME, #E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW,
				#E_XCATALOG_PROP_TRAILER_DURATION, #E_XCATALOG_PROP_MATERIAL_ID, #E_XCATALOG_PROP_MATERIAL_ID_VERSION,
				#E_XCATALOG_PROP_OVERRIDE_PARENTAL_STATUS, #E_XCATALOG_PROP_STRATEGY_AUTOTUNE, #E_XCATALOG_PROP_RENTAL_DURATION,
				#E_XCATALOG_PROP_PURCHASE_TAG, #E_XCATALOG_PROP_FINAL_EXPIRATION_DATE, #E_XCATALOG_PROP_START_OF_RENTAL,
				#E_XCATALOG_PROP_PRICE_STR, #E_XCATALOG_PROP_NVOD_REF_LOCATOR, #E_XCATALOG_PROP_SERIES_EXPIRY_DATE,
				#E_XCATALOG_PROP_UCRID_EXPIRY_DATE, #E_XCATALOG_PROP_IS_IPPV_REPORTED, #E_XCATALOG_PROP_TIER_NAME,
				#E_XCATALOG_PROP_PURCHASE_TIME, #E_XCATALOG_PROP_TIER_TABLE_DATA, #E_XCATALOG_PROP_TIER_TABLE_LEN,
				#E_XCATALOG_PROP_TIER_TABLE_STATUS.
 		- New #XSTREAM_SYSTEM_TYPE values - #XSTREAM_SYSTEM_TYPE_DTV_LEGACY, #XSTREAM_SYSTEM_TYPE_DTV_A3.
		- New #XSTATUS value - #XSTATUS_OK_TUNER_DEFERRED.
		- New #MW_MAX_TIER_TABLE_LEN definition.
		- New #MW_TIER_TABLE_STATUS enumeration.

		@subsection version_k_modifications Modifications
		- #E_XPVR_NOTIFY_TUNING_STATE_CHANGED and #E_XPVR_NOTIFY_ENABLE - belong to #F_XCLIENT_MSG_GROUP_PVR_GENERAL message group.
		- Added signed_char_val and unsigned_char_val fields to the #XNOTIFY_PAYLOAD.result union.
		- #E_XEVENT_STAT_LIVE has become deprecated.
		- Corrected typo - F_XBOOKING_STRATEGY_FORGROUND_REC corrected to #F_XBOOKING_STRATEGY_FOREGROUND_REC.
		- Added enable_reason field to #XPVR_ENABLED_INFO structure.
		- Renamed XRCM_JobGetProgId() to XRCM_GetCatalogItemProgId().
		- Added client id parameter to XRCM_GetConflictHandle(), XRCM_ReleaseConflictHandle(), XRCM_BeginConflictSession(),
				XRCM_EndConflictSession().
		- Renamed the parameter in XSETUP_SetMWConfig() to pMWConfigData.
		- Renamed XPVR_StartPlay() to XPVR_StartPlayEx() and changed some of the parameters.
		- E_XCATALOG_PROP_SECTION_SAVE_FROM_RB renamed to #E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT and changed type.
		- #E_XCATALOG_PROP_SPECIAL_MSG changed size from #MW_MAX_EVENT_NAME to #MW_MAX_EVENT_SYNOPSIS.
		- #E_XFILTER_TUNER, #E_XFILTER_DISK have become deprecated.
		- #E_XSORT_TUNER_PRIORITY, #E_XSORT_DISK_PRIORITY have become deprecated.

		@subsection version_k_removals Removals
		- E_XRCM_NOTIFY_CONFLICT_CLOSED notification.
		- XRCM_IsExisting(), XRCM_SetSessionResolver(), XRCM_GetInitiatingJob().
		- MW_MAX_PIPS_DATA replaced with #MW_PURCHASE_PACKET_MAX_LEN.

		@section changes_version_j Changes For Release J
		- Used @ref x37_rcm instead of @ref x37_conflict_deprecated for managing conflicts.
		- Added management of foreground recordings to support Dual Sky+ requirements.
		- Changed review buffer functions to use a special handle for identifying the review buffer, instead of using the service
		  locator for identification.
		- Provided support for the connection between a client and a destination locator, including support for notification filtering according to
		  the destination.
		- Added more notifications and notification groups for XCLIENT, XSETUP and XRCM notifications. Also provided a specific
		  message group for review buffer notifications: #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER.
		- Added more data to PVR information regarding xconnections and the review buffer, and converged the functions to reduce the total number of functions.
		- Added support for sending notifications between different clients via the XCLIENT mechanism.
		- Used #E_XCATALOG_PROP_REMINDER_SHOWN by the application (instead of E_XEVENT_STAT_REMINDER_SHOWN) to allow more flexibility.
		- Included support for stopping of all live viewing requests on a given display.

		@subsection version_j_additions Additions
		- #XRESOURCE_TYPE_BITMASK and #F_XRESOURCE_TYPE
		- #E_XCATALOG_PROP_STRATEGY_FOREGROUND property
		- #E_XCATALOG_PROP_REMINDER_SHOWN property
		- #E_XPVR_NOTIFY_END_LIVE notification
		- #E_XPVR_NOTIFY_END_REVIEW_BUFFER notification
		- #E_XRCM_NOTIFY_CONFLICT_OPENED and E_XRCM_NOTIFY_CONFLICT_CLOSED notifications
		- #E_XSETUP_NOTIFY_VALUE_CHANGED notification
		- #E_XCLIENT_NOTIFY_CLIENT_ADDED, #E_XCLIENT_NOTIFY_CLIENT_DELETING, #E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED,
		  #E_XCLIENT_NOTIFY_CLIENT_OPENED, #E_XCLIENT_NOTIFY_CLIENT_CLOSING notifications.
		- #XCATALOG_PROP_ILLEGAL definition.
		- #XCATALOG_MAX_SAME_DEST_RECORDINGS definition.
		- #XCATALOG_REASON_TEXT_LIVE_STRING and #XCATALOG_REASON_TEXT_SEPARATOR definitions.
		- #E_XFILTER_NO_FOREGROUND, #E_XFILTER_NO_OTHER_FOREGROUND, #E_XFILTER_HIDDEN_NO_OTHER_FG, #E_XFILTER_RECORDED_NO_OTHER_FG,
		  #E_XFILTER_VIEWED_NO_OTHER_FG
		- @ref x37_rcm definitions and functions
		- #XPVR_MAX_PROGRAM_RECORDINGS, #XPVR_MAX_PROGRAM_PLAYBACKS definitions
		- #XPVR_MAX_DESTINATION_XCONNECTIONS definition
		- #XPVR_RB_HANDLE, #XPVR_RB_HANDLE_ILLEGAL definitions
		- #XPVR_XCON_TYPE, #XPVR_XCON_STATUS enumerations
		- #XPVR_PROGRAM_INFO structure
		- #XPVR_MAX_RB_RECORDINGS and #XPVR_MAX_RB_PLAYBACKS definitions
		- #XPVR_RB_INFO structure
		- #XPVR_RB_CONFIG_TYPE enumeration
		- #XPVR_RB_CONFIG structure
		- #XPVR_LIVE_CONFIG_TYPE enumeration
		- #XPVR_LIVE_CONFIG structure
		- #XPVR_MAX_DESTINATION_XCLIENTS and #XPVR_MAX_XCLIENT_DESTINATIONS definitions
		- #XCLIENT_NOTIFY_FILTER_TYPE enumeration
		- #XCLIENT_NOTIFY_FILTER_DATA structure
		- XCATALOG_FindRecordingByDest() function
		- XPVR_GetProgramInfo() function
		- XPVR_FindXconnByDest() function
		- XPVR_StopLiveOnDestination() function
		- XPVR_AddDestinationClient(), XPVR_RemoveDestinationClient(), XPVR_GetDestinationClients() and XPVR_GetClientDestinations()
		  functions.
		- XCLIENT_SendNotification() function

		@subsection version_j_modifications Modifications
		- #XCONNID - added more conn-ids to support configuration of 4 tuners and 2 displays.
		- XCA_PURCHASE_PACKET_MAX_LEN changed to #MW_PURCHASE_PACKET_MAX_LEN
		- Added F_XBOOKING_STRATEGY_FORGROUND_REC to #F_XBOOKING_STRATEGY.
		- In #XPVR_XCON_INFO structure, replaced stream field with stream_status and xcon_type fields.
		- Changed #F_XPVR_LIVE_STRATEGY_USE_T1 to #F_XPVR_LIVE_STRATEGY_USE_TUNER.
		- Added groups to #XCLIENT_MSG_GROUP - #F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED, #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS,
		  #F_XCLIENT_MSG_GROUP_XSETUP_EVENTS.
		- Added #E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION to #XCLIENT_PROP.
		- Renamed XPVR_GetXconnectionInfo() to XPVR_GetXconnInfo().
		- Renamed XPVR_ConfigLiveViewing() to XPVR_StartLive() and changed some of the parameters.
		- Renamed XPVR_StartReviewBuffer() to XPVR_RB_StartReviewBuffer() and changed some of the parameters.
		- Renamed XPVR_StopReviewBuffer() to XPVR_RB_StopReviewBuffer() and changed some of the parameters.
		- Renamed XPVR_GetReviewBufferInfo() to XPVR_RB_GetReviewBufferInfo() and changed some of the parameters.
		- Renamed XPVR_StartPlayReviewBuffer() to XPVR_RB_StartPlayReviewBuffer() and changed some of the parameters.

		@subsection version_j_removals Removals
		- E_XCATALOG_PROP_CONFLICT_MARKED_DELETE and E_XCATALOG_PROP_CONFLICT_MARKED_HIDDEN
		- XPVR_GetXconnProgramId() function
	*/
#endif

