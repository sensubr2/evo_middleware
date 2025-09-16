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
 \Purpose: 37 utils documentation data - used for automatic creation of documentation.
\*****************************************************************************/
/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x37_utils_doc.h
 	@brief Contains the documentation for the utils part of XT-T037 API */
/** @file x37_utils.h
  	@brief Utils part of XTV Application to XTV Services Interface definitions. */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/

/*---------------------------------------------------
   xkeywords main page
   --------------------------------------------------*/
/** @defgroup x37_keywords XKEYWORDS
	The XKEYWORDS feature enables a client to open a small database, containing specific keywords (e.g. actor names) and labels
 	identifying the keywords. The application can add and remove items to and from the database, retrieve stored items, sort and
	filter the items according to specific criteria, and perform searches.
@if NOT_SKY_SPECIFIC
 Currently this feature is limited to support the specific
	requirements of the DirecTV project.
@endif
 */

/*---------------------------------------------------
   xutil main page
   --------------------------------------------------*/
/** @defgroup x37_util XUTIL
	The XUTIL functions are used to supply additional functionality not included in any of the other sections. Beyond supplying miscellaneous utility functions,
	these functions are used to relay information regarding disk usage. Disk sizes are given either in Kbytes or in an
	estimated duration in seconds, based on an assumed average bit-rate for the system.   @n@n

	Another functionality supplied by XUTIL API is disk health check. This functionality enables the application to pass a request
 	for a specific test to be executed on the disk to XTV Services. The result of that request will be returned by the
 	@ref x37_client notification mechanism. The test can be aborted during its execution. Some of the tests may require a call to
 	XUTIL_XTV_Term() for terminating all disk access. The exact details of those tests are project specific and not a part of this
 	document. @n@n

	In addition to that, this interface contains other misc. utility functions.

	@section xutil_notifications XUTIL Notifications
	- #E_XUTIL_NOTIFY_DISK_CHECK_RESULT
	*/

#ifdef NOT_SKY_SPECIFIC
 /** @ingroup x37_deprecated
 	@defgroup x37_util_deprecated XUTIL
	This section contains XUTIL functions that are not in use any more.
  */
#endif

#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page x37_utils_changes Changes In Utils API From Previous Releases
		This page details the changes made from previous releases.

		@section changes_version_l Changes For Release L

		@subsection version_l_additions Additions

		@subsection version_l_modifications Modifications

		@subsection version_l_removals Removals
	*/
#endif


