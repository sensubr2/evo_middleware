/*****************************************************************************\
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
\Implementation details: This module implements the support for changing the 
						 platform emulation
\*****************************************************************************/
/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvfs_test_support.h"
#include "WindowsPosixImplementation.h"
#include "xtvfs_driver.h"
#include "xtvfs_xdebug.h"
#include "multiple_storage_device.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PlatformEmulation.c",XFS)

/*****************************************************************************\
\Constants
\*****************************************************************************/
/*****************************************************************************\
\Variables
\*****************************************************************************/
/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/


XTVFSSTATUS XTVFS_SetPlatformEmulation(XTVFS_PLATFORM_EMULATION platform) 
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_SetPlatformEmulation); 
	XDEBUG_LOW_REPORT_1(0u,"Enter: platform=%d",platform); 
	/**
		set the relevant device connection and disconnection functions
		to be called upon a call to the driver to connect/disconnect a device.
	*/
	if (XTVFS_PLATFORM_EMULATION_LEGACY == platform) {
		XtvfsDrivers_SetDeviceConnectionFunctions(XtvfsDrivers_ConnectDevice_legacy,XtvfsDrivers_DisconnectDevice_legacy); 
	} else if (XTVFS_PLATFORM_EMULATION_MOR == platform) {
		XtvfsDrivers_SetDeviceConnectionFunctions(XtvfsDrivers_ConnectDeviceDefault,XtvfsDrivers_DisconnectDeviceDefault); 
	} else {
		XERR_RAISE(status,XTVFS_ERROR); 
	}

	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit: status=0x%x",status); 
	return status; 
}


