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
 \Purpose: 37 deviceman documentation data - used for automatic creation of documentation.
\*****************************************************************************/
/*---------------------------------------------------
  Description of files in the project
  --------------------------------------------------*/

/** @file x37_deviceman_doc.h
 	@brief Contains the documentation for the deviceman part of XT-T037 API */
/** @file x37_deviceman.h
  	@brief Deviceman part of XTV Application to XTV Services Interface definitions. */

/*---------------------------------------------------
  Description of groups in the project
  --------------------------------------------------*/

/*---------------------------------------------------
   xdeviceman main page
   --------------------------------------------------*/
/** @defgroup x37_deviceman XDEVICEMAN
	The XDEVICEMAN functions are used for controlling device power states. Currently the only device being controlled is the
 	hard disk. Application can request to turn power on or off. Note that a device will be turned off only if all its clients
 	will request to turn it off and will be turned on if at least one client requests that the device is on.  @n@n


	@section xdeviceman_notifications XDEVICEMAN Notifications
	- #E_XDEVICE_MANAGER_NOTIFY
	*/

#ifdef NOT_SKY_SPECIFIC
/*---------------------------------------------------
   changes page
   --------------------------------------------------*/
   /** @page x37_deviceman_changes Changes In Deviceman API From Previous Releases
		This page details the changes made from previous releases.

		@section changes_version_l Changes For Release L

		@subsection version_l_additions Additions

		@subsection version_l_modifications Modifications

		@subsection version_l_removals Removals
	*/
#endif


