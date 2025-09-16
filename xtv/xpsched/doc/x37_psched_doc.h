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
 \Purpose: 37 psched documentation data - used for automatic creation of documentation.
\*****************************************************************************/
/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x37_psched_doc.h
 	@brief Contains the documentation for the psched part of XT-T037 API */
/** @file x37_psched.h
  	@brief Psched part of XTV Application to XTV Services Interface definitions. */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/

/*---------------------------------------------------
   psched main page
   --------------------------------------------------*/
/** @defgroup x37_psched PSCHED

*/

/*---------------------------------------------------
   xquota main page
   --------------------------------------------------*/
/** @defgroup x37_quota XQUOTA
	The XQUOTA feature enables the broadcaster to separate the disk into different logical partitions, each containing different
	recordings. Each program in the catalog has a property #E_XCATALOG_PROP_DISK_QUOTA_ID, which should be set to the appropriate value
	for the quota. Currently there are three hard-coded quotas: #XQUOTA_ID_DEFAULT, #XQUOTA_ID_USER and #XQUOTA_ID_NETWORK. In
 	the future, quota settings may change to be more dynamic. The user quota is used for bookings that the viewer requested.
 	In Sky+ project #XQUOTA_ID_NETWORK is used for XPush content. @if NOT_SKY_SPECIFIC	In the DirecTV project, the default
 	quota is used for XPush content. @endif @n@n
 	It is possible to filter all
	programs belonging to a specific quota by using the #E_XFILTER_RECORDED_BY_QUOTA filter. The functions in this section enable
	querying the size of a specific quota, and determining how much of this size is available for recordings.
	It is also possible for a quota not to be available in a certain configuration of the STB. The function XQUOTA_IsPresent() can
	be used to determine if that quota is available in the STB or not.
 */

#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page x37_psched_changes Changes In Psched API From Previous Releases
		This page details the changes made from previous releases.

		@section changes_version_l Changes For Release L

		@subsection version_l_additions Additions

		@subsection version_l_modifications Modifications

		@subsection version_l_removals Removals
	*/
#endif


