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
 \Purpose: 37 setup part documentation data - used for automatic creation of documentation.
\*****************************************************************************/
/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x37_setup_doc.h
 	@brief Contains the documentation for the setup part of XT-T037 API */
/** @file x37_setup.h
  	@brief Setup part of XTV Application to XTV Services Interface definitions. */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/

/*---------------------------------------------------
   setup main page
   --------------------------------------------------*/
/** @defgroup x37_setup XSETUP
	The setup interface enables the application to configure behavior of XTV Services. Some of these settings affect
   	only the behavior of XTV Services; others affect the behavior of other STB components such as the TV Core. @n@n

 	All the settings are stored by XTV Services on the disk.

 	@section lang_settings Language Settings
 	The favorite language settings are passed to the TV Core. The TV Core uses these configurations to track selections, such
   	as the preferred audio, subtitle, and closed caption languages. For recording, the TV Core records as many of the specified
   	language tracks as possible. For viewing, the TV Core plays the first language it finds that occurs both in the language list
   	and in the stream.@n@n

 	The preferred languages are prioritized in a chain of language codes, where the chain contains up to [five] preferred
   	languages. This enables the TV Core to take the first language. In the case that the language is not available, the next
   	one in the chain is taken. The exact implementation details are middleware-specific.

 	@section last_viewed Last Viewed Program
 	XTV Services stores the ID of the last viewed program, which may be retrieved by calling the function
   	XSETUP_GetLastPlayedProg().

 	@section guard_time Guard Time Settings
 	The application may set a "guard time" to be added to the program at the start or the end of the program in attempt to
	ensure the entire program is recorded. The value may be either a given offset in milliseconds, or -1, which indicates
   	"automatic" guard time working mode. In this mode, XTV Services refers to the "maximum" between EIT signaling
   	and scheduled program time, including guard time of two minutes in attempt to ensure the recording of the entire program.
	Those settings may be overriden per specific program, see @ref program_guard_time.

	@section setup_notifications XSETUP Notifications
	- #E_XSETUP_NOTIFY_VALUE_CHANGED

   */

#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page x37_setup_changes Changes In Setup API From Previous Releases
		This page details the changes made from previous releases.

		@section changes_version_l Changes For Release L

		@subsection version_l_additions Additions

		@subsection version_l_modifications Modifications

		@subsection version_l_removals Removals
	*/
#endif


